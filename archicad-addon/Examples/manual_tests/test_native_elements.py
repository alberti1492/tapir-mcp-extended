"""Live regression tests. Requires the custom build and a separate saved test PLN.

Example: python3 test_native_elements.py --port 19724 \
    --project /absolute/path/TapirNativeTest.pln --report /tmp/native-live-report.json

The script refuses Teamwork projects, a mismatching project path and a populated
project. It creates only its own fixtures, leaves them for visual inspection, and
never opens/closes/saves a project or deletes pre-existing model elements.
"""
import argparse
import json
import math
import pathlib
import urllib.request


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--port', type=int, required=True)
    parser.add_argument('--project', type=pathlib.Path, required=True)
    parser.add_argument('--report', type=pathlib.Path, required=True)
    parser.add_argument('--resume-report', type=pathlib.Path, help='Reuse only the three fixture IDs from a previous report in the same project.')
    args = parser.parse_args()
    checks = []
    created = []

    def api(command, parameters):
        req = urllib.request.Request('http://127.0.0.1:' + str(args.port),
            json.dumps({'command': command, 'parameters': parameters}).encode(),
            {'Content-Type': 'application/json'})
        with urllib.request.urlopen(req, timeout=120) as response:
            result = json.load(response)
        if not result.get('succeeded'):
            raise RuntimeError(result)
        return result['result']

    def tapir(command, parameters=None):
        result = api('API.ExecuteAddOnCommand', {'addOnCommandId': {
            'commandNamespace': 'TapirCommand', 'commandName': command},
            'addOnCommandParameters': parameters or {}})['addOnCommandResponse']
        if 'error' in result:
            raise RuntimeError(result)
        return result

    def check(label, condition, actual=None):
        checks.append({'label': label, 'passed': bool(condition), 'actual': actual})
        if not condition:
            raise AssertionError(label + ': ' + repr(actual))

    def read(eid):
        result = tapir('GetDetailsOfElements', {'elements': [{'elementId': eid}],
                                               'fields': ['type', 'floorIndex', 'details']})['detailsOfElements'][0]
        if 'error' in result:
            raise RuntimeError(result)
        return result['details']['nativeSettings']

    def modify(command, eid, kind, parameters=None, **extra):
        native = dict(elementType=kind, parameters=parameters or {}, **extra)
        result = tapir(command, {'elementsWithSettings': [{'elementId': eid, 'nativeSettings': native}]})['executionResults'][0]
        check(command + ' accepted', result.get('success'), result)
        return read(eid)

    info = tapir('GetProjectInfo')
    if info.get('isTeamwork') or info.get('isTeamworkProject'):
        raise RuntimeError('Refusing a Teamwork project.')
    actual = info.get('projectPath') or info.get('projectLocation')
    if not actual or pathlib.Path(actual).resolve() != args.project.resolve():
        raise RuntimeError('The active project does not match --project: ' + repr(info))
    if args.project.suffix.lower() != '.pln' or 'tapir' not in args.project.stem.lower():
        raise RuntimeError('Use a separate saved PLN with Tapir in its filename.')
    # Read-only availability check before any model mutation.
    for name in ['CreateRailings', 'ModifyRailings', 'ModifyStairs', 'ModifyCurtainWalls']:
        available = api('API.IsAddOnCommandAvailable', {'addOnCommandId': {
            'commandNamespace': 'TapirCommand', 'commandName': name}})
        if not available.get('available'):
            raise RuntimeError('Required custom command unavailable: ' + name)
    # The user may use a template with stories/attributes, but no model objects.
    all_elements = api('API.GetAllElements', {})
    resume_ids = []
    if args.resume_report:
        previous = json.loads(args.resume_report.read_text())
        if previous['archicad'].get('projectPath') != actual:
            raise RuntimeError('Resume report belongs to another project.')
        resume_ids = previous['createdElements']
        existing = {e['elementId']['guid'] for e in all_elements.get('elements', [])}
        if len(resume_ids) != 3 or existing != {e['guid'] for e in resume_ids}:
            raise RuntimeError('Resume requires exactly the three original fixtures and no other elements.')
    elif all_elements.get('elements'):
        raise RuntimeError('Use an empty test project; existing elements were found.')

    completed = False
    try:
        fixtures = [
            ('Stair', 'CreateStairs', 'stairsData', {'baseLinePoints': [{'x': 0, 'y': 0}, {'x': 0, 'y': 4.8}], 'zCoordinate': 0,
                'totalHeight': 3, 'flightWidth': 1.2, 'stepNum': 18, 'riserHeight': 3 / 18, 'finishVisible': True}),
            ('Railing', 'CreateRailings', 'railingsData', {'coordinates': [{'x': 10, 'y': 0}, {'x': 15, 'y': 0}],
                'zCoordinate': 0, 'height': 1.1, 'vertexHeights': [0, 0.5]}),
            ('CurtainWall', 'CreateCurtainWalls', 'curtainWallsData', {'coordinates': [{'x': 20, 'y': 0}, {'x': 26, 'y': 0}],
                'zCoordinate': 0, 'height': 3, 'primaryPattern': {'sizes': [1.2]}, 'secondaryPattern': {'sizes': [3.0]}}),
        ]
        ids = {}
        for index, (kind, command, array, data) in enumerate(fixtures):
            result = {'elementId': resume_ids[index]} if resume_ids else tapir(command, {array: [data]})['elements'][0]
            check(command + ' created an element', 'elementId' in result, result)
            eid = result['elementId']; created.append(eid); ids[kind] = eid
            native = read(eid)
            check(kind + ' type read back', native['elementType'] == kind)
            check(kind + ' baseline has two points', len(native['geometry']['coordinates']) == 2, native['geometry'])
            components = tapir('GetSubelementsOfHierarchicalElements', {'elements': [{'elementId': eid}]})['subelements'][0]
            check(kind + ' has generated members', any(components.values()), components)
            boxes = tapir('Get3DBoundingBoxes', {'elements': [{'elementId': eid}]})['boundingBoxes3D'][0]
            check(kind + ' bounds available', 'boundingBox3D' in boxes, boxes)
            box = boxes['boundingBox3D']
            check(kind + ' has a real vertical extent', box['zMax'] - box['zMin'] > 0.5, box)

        before = read(ids['Stair'])
        after = modify('ModifyStairs', ids['Stair'], 'Stair', {'flightWidth': 1.5, 'tread': {'0': {'thickness': 0.04}}})
        check('stair width changed', math.isclose(after['parameters']['flightWidth'], 1.5, abs_tol=1e-6), after)
        check('stair total height preserved', math.isclose(before['parameters']['totalHeight'], after['parameters']['totalHeight'], abs_tol=1e-6))
        before = read(ids['Railing'])
        after = modify('ModifyRailings', ids['Railing'], 'Railing', {'defSegment': {'height': 1.2}})
        check('railing height changed', math.isclose(after['parameters']['defSegment']['height'], 1.2, abs_tol=1e-6), after)
        check('railing reference unchanged', before['geometry'] == after['geometry'])
        after = modify('ModifyCurtainWalls', ids['CurtainWall'], 'CurtainWall', {'pen': 5})
        check('curtain wall pen changed', after['parameters']['pen'] == 5, after)
        # Exercise the existing generic write endpoint through the same bindings.
        result = tapir('SetDetailsOfElements', {'elementsWithDetails': [{'elementId': ids['Railing'],
            'details': {'typeSpecificDetails': {'nativeSettings': {'elementType': 'Railing', 'parameters': {'defSegment': {'height': 1.25}}}}}}]})
        check('generic SetDetails succeeds', result['executionResults'][0]['success'], result)
        check('generic SetDetails applied height', math.isclose(read(ids['Railing'])['parameters']['defSegment']['height'], 1.25, abs_tol=1e-6))
        # Check roundtrip behavior, including settings that Archicad may recompute.
        for kind, eid in ids.items():
            before = read(eid)
            command = {'Stair': 'ModifyStairs', 'Railing': 'ModifyRailings', 'CurtainWall': 'ModifyCurtainWalls'}[kind]
            result = tapir(command, {'elementsWithSettings': [{'elementId': eid, 'nativeSettings': before}]})
            check(kind + ' writable settings roundtrip accepted', result['executionResults'][0]['success'], result)
            after = read(eid)
            check(kind + ' roundtrip critical values unchanged', before['parameters'] == after['parameters'], after)
        before = read(ids['CurtainWall'])
        result = tapir('ModifyCurtainWalls', {'elementsWithSettings': [{'elementId': ids['CurtainWall'], 'nativeSettings': {
            'elementType': 'CurtainWall', 'parameters': {'height': 3.5}}}]})
        check('unsupported curtain wall height change rejected', not result['executionResults'][0]['success'], result)
        check('rejected height change preserves facade', before == read(ids['CurtainWall']))
        # Existing topology is protected against accidental vertex-count replacement.
        before = read(ids['Stair'])
        result = tapir('ModifyStairs', {'elementsWithSettings': [{'elementId': ids['Stair'], 'nativeSettings': {
            'elementType': 'Stair', 'geometry': {'coordinates': [{'x': 0, 'y': 0}, {'x': 0, 'y': 2}, {'x': 1, 'y': 2}]}}}]})
        check('topology replacement rejected', not result['executionResults'][0]['success'], result)
        check('rejected topology left the stair unchanged', before == read(ids['Stair']))
        completed = True
    finally:
        args.report.write_text(json.dumps({'archicad': info, 'createdElements': created,
            'checks': checks, 'completed': completed, 'passed': completed and bool(checks) and all(c['passed'] for c in checks)}, indent=2, ensure_ascii=False) + '\n')
    print(str(len(checks)) + ' live checks passed. Fixtures remain in the test project for visual inspection.')


if __name__ == '__main__':
    main()
