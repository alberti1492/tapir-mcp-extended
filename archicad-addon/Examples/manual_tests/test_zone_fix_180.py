"""Regression on the existing Tapir180 fixtures; never launches Archicad.

Requires exact build ID before any writes. Writes only identified Tapir test
fixtures and adds one height-test zone plus a saved view. A timeout is fatal;
inspect the report/project before retrying to prevent duplicate creation.
"""
import argparse
import json
import math
import pathlib
import urllib.request
from archicad_mcp.tapir.zone_verification import verify_zone_quantities

BUILD = '1.8.0-zone-fix-20261017.2'
MANUAL = 'BCED1CB1-8E57-F945-8E9C-5A302F17D38B'
AUTO = '83AB45D6-35B5-C14F-8DC2-CFF9510BD0EC'
TABLE = '876C1529-B8B2-3D40-B354-0EC40CF6F127'
VIEW = '8D2EB826-672D-4E43-9F58-755E111EEE89'


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--port', type=int, required=True)
    p.add_argument('--report', type=pathlib.Path, required=True)
    args = p.parse_args()
    report = {'expectedBuild': BUILD, 'commands': [], 'status': 'running'}

    def save():
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n')

    def call(name, parameters=None):
        data = {'command': 'API.ExecuteAddOnCommand', 'parameters': {
            'addOnCommandId': {'commandNamespace': 'TapirCommand', 'commandName': name},
            'addOnCommandParameters': parameters or {}}}
        request = urllib.request.Request('http://127.0.0.1:' + str(args.port),
            json.dumps(data).encode(), {'Content-Type': 'application/json'})
        with urllib.request.urlopen(request, timeout=30) as response:
            raw = json.load(response)
        if not raw.get('succeeded'):
            raise RuntimeError(raw)
        result = raw['result']['addOnCommandResponse']
        report['commands'].append({'name': name, 'parameters': parameters or {}, 'result': result})
        save()
        if 'error' in result:
            raise RuntimeError(result)
        if name == 'SetZoneSettings':
            result = verify_zone_quantities(parameters, result, call)
            report['commands'].append({'name':'MCP deferred verification','result':result})
            save()
        return result

    def elem(guid):
        return {'elementId': {'guid': guid}}

    def success(result):
        if result.get('success') is False or 'error' in result:
            raise AssertionError(result)
        for item in result.get('results', result.get('executionResults', [])):
            if item.get('success') is False or 'error' in item:
                raise AssertionError(item)

    def close(actual, expected):
        assert math.isclose(actual, expected, abs_tol=1e-6), (actual, expected)

    try:
        version = call('GetAddOnVersion')
        assert version.get('buildId') == BUILD, 'Corrected binary is not loaded; no model writes performed.'
        report['project'] = call('GetProjectInfo')
        initial = call('GetAllElements')['elements']
        initial_ids = {e['elementId']['guid'] for e in initial}
        before_bounds = call('Get3DBoundingBoxes', {'elements': initial})['boundingBoxes3D']
        zones = call('GetZoneSettings', {'elements': [elem(MANUAL), elem(AUTO)]})['results']
        assert all(z.get('success') and z['settings']['name'].startswith('Tapir180') for z in zones)
        assert zones[0]['manual'] and not zones[1]['manual']
        baseline = zones[0]['settings']['polygon']
        # Same existing topology, one hole; 14 then 17 m2. Read quantities
        # immediately, without zooming, changing windows or restarting Archicad.
        for right, area, perimeter in [(45, 14, 20), (46, 17, 22)]:
            coordinates = [{'x':40,'y':6},{'x':right,'y':6},{'x':right,'y':9},{'x':40,'y':9},{'x':40,'y':6},
                           {'x':41,'y':7},{'x':41,'y':8},{'x':42,'y':8},{'x':42,'y':7},{'x':41,'y':7}]
            changed = call('SetZoneSettings', {'zonesWithSettings': [{**elem(MANUAL),
                'settings': {'polygon': {'coordinates': coordinates}, 'parameters': {'reducePercent': 10}}}]})
            success(changed)
            assert changed['results'][0]['verified'] and changed['results'][0]['quantitiesVerified']
            q = call('GetQuantitiesOfElements', {'elements': [elem(MANUAL), elem(AUTO)]})['quantitiesOfElements']
            close(q[0]['quantities']['area'], area)
            close(q[0]['quantities']['calculatedArea'], area * .9)
            close(q[0]['quantities']['perimeter'], perimeter)
            close(q[1]['quantities']['area'], 9.36)
        # Same footprint, changed percentage: a geometric-only check would
        # wrongly accept the previously calculated area from the native cache.
        for reduction, calculated in [(20, 13.6), (10, 15.3)]:
            success(call('SetZoneSettings', {'zonesWithSettings': [{**elem(MANUAL), 'settings': {'parameters': {'reducePercent': reduction}}}]}))
            q = call('GetQuantitiesOfElements', {'elements':[elem(MANUAL)]})['quantitiesOfElements'][0]['quantities']
            close(q['area'],17)
            close(q['calculatedArea'],calculated)
        success(call('SetZoneSettings', {'zonesWithSettings': [{**elem(MANUAL), 'settings': {'polygon': baseline}}]}))
        success(call('SetGDLParametersOfElements', {'elementsWithGDLParameters': [{**elem(TABLE), 'gdlParameters': [{'name':'zzyzx','value':.76}]}]}))
        close(call('GetDetailsOfElements', {'elements':[elem(TABLE)],'fields':['details']})['detailsOfElements'][0]['details']['dimensions']['z'], .76)
        success(call('SetGDLParametersOfElements', {'elementsWithGDLParameters': [{**elem(TABLE), 'gdlParameters': [{'name':'zzyzx','value':.75}]}]}))
        height_name = 'Tapir180 Fix feste Hoehe'
        existing_zones = call('GetElementsByType', {'elementType':'Zone'})['elements']
        existing_names = call('GetZoneSettings', {'elements':existing_zones})['results']
        existing_height = next((z for z in existing_names if z.get('settings',{}).get('name') == height_name), None)
        labeling = call('GetZoneLabelingSettings')['results'][0]['enabled']
        success(call('SetZoneLabelingSettings', {'enabled':False}))
        try:
            created = {'success':True, 'reusedFixture':existing_height['elementId']} if existing_height else call('CreateZones', {'zonesData':[{'name':height_name,'numberStr':'T180-FIX-H','floorIndex':0,
                'categoryAttributeId':{'guid':'FC2EB25D-5136-42F4-90E3-BAB674D37825'},
                'nativeParameters':{'roomHeight':2.95,'roomFlThick':0,'roomLSize':3.5},
                'geometry':{'polygonCoordinates':[{'x':60,'y':6},{'x':64,'y':6},{'x':64,'y':9},{'x':60,'y':9}]}}]})
        finally:
            success(call('SetZoneLabelingSettings', {'enabled':labeling}))
        success(created)
        report['heightFixtureCreation'] = created
        height_zone = next(z for z in call('GetZoneSettings', {'elements':call('GetElementsByType',{'elementType':'Zone'})['elements']})['results'] if z.get('settings',{}).get('name') == height_name)
        close(height_zone['settings']['parameters']['roomHeight'], 2.95)
        assert height_zone['settings']['parameters']['relativeTopStory'] == 0
        clone = call('CreateViewsInViewMap', {'viewsData':[{'navigatorItemId':{'guid':VIEW},'name':'Tapir180 Fix Ansichtskopie',
            'parentNavigatorItemId':{'guid':'3DBD382F-9A47-BD45-AFF8-6B7DE85DD4AD'}}]})
        assert all('error' not in n and 'navigatorItemId' in n for n in clone['navigatorItems']), clone
        success(call('OpenNavigatorView', {'navigatorItemId':{'guid':'D966CA3A-F4CC-7E40-B526-8F3F2C4F6D30'}}))
        window = call('GetCurrentWindowType')
        assert window['currentWindowType'] in ['Interactive Schedule','Unknown'], window
        success(call('OpenNavigatorView', {'navigatorItemId':{'guid':VIEW}}))
        final = call('GetAllElements')['elements']
        final_ids = {e['elementId']['guid'] for e in final}
        assert initial_ids <= final_ids, 'An initial element is missing.'
        after_bounds = call('Get3DBoundingBoxes', {'elements':initial})['boundingBoxes3D']
        assert before_bounds == after_bounds, 'Initial element bounds differ after restoration.'
        report.update(status='passed', initialCount=len(initial_ids), finalCount=len(final_ids), initialIdsPreserved=True)
    except Exception as error:
        report.update(status='failed', error=str(error))
        save()
        raise
    save()
    print('Live regression passed. Report:', args.report)


if __name__ == '__main__':
    main()
