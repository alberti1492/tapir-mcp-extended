"""Additional live checks on the exact three fixtures of test_native_elements.py.
Never opens or closes Archicad. Restores each tested setting after observation.
"""
import argparse
import json
import pathlib
import urllib.request


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--port', type=int, required=True)
    parser.add_argument('--fixtures', type=pathlib.Path, required=True)
    parser.add_argument('--report', type=pathlib.Path, required=True)
    args = parser.parse_args()
    original = json.loads(args.fixtures.read_text())
    checks = []

    def api(command, parameters):
        req = urllib.request.Request('http://127.0.0.1:' + str(args.port), json.dumps(dict(command=command, parameters=parameters)).encode(), {'Content-Type': 'application/json'})
        with urllib.request.urlopen(req, timeout=60) as response:
            result = json.load(response)
        if not result.get('succeeded'):
            raise RuntimeError(result)
        return result['result']

    def tapir(command, parameters=None):
        return api('API.ExecuteAddOnCommand', dict(addOnCommandId=dict(commandNamespace='TapirCommand', commandName=command), addOnCommandParameters=parameters or {}))['addOnCommandResponse']

    def read(eid):
        return tapir('GetDetailsOfElements', dict(elements=[dict(elementId=eid)], fields=['type', 'details']))['detailsOfElements'][0]['details']['nativeSettings']

    def write(command, eid, native):
        return tapir(command, dict(elementsWithSettings=[dict(elementId=eid, nativeSettings=native)]))['executionResults'][0]

    def check(label, condition, actual=None):
        checks.append(dict(label=label, passed=bool(condition), actual=actual))

    info = tapir('GetProjectInfo')
    assert not info.get('isTeamwork') and info.get('projectPath') == original['archicad']['projectPath'], info
    ids = original['createdElements']
    assert len(ids) == 3
    assert {e['elementId']['guid'] for e in api('API.GetAllElements', {})['elements']} == {e['guid'] for e in ids}, 'Project contains other elements.'
    try:
        for eid, group, command, field, value in [
            (ids[0], 'stairTreads', 'ModifyStairs', 'thickness', 0.055),
            (ids[1], 'railingToprails', 'ModifyRailings', 'visible', False),
            (ids[2], 'cWallPanels', 'ModifyCurtainWalls', 'thickness', 0.035),
        ]:
            groups = tapir('GetSubelementsOfHierarchicalElements', dict(elements=[dict(elementId=eid)]))['subelements'][0]
            member = groups[group][0]['elementId']
            before = read(member)
            old = before['parameters'][field]
            native = dict(elementType=before['elementType'], parameters={field: value})
            try:
                result = write(command, member, native)
                check(group + ' edit accepted', result.get('success'), result)
                actual = read(member)['parameters'][field]
                check(group + ' edit applied', actual == value, actual)
                # Parent still exists under the same ID; inspect regeneration.
                check(group + ' owner retained', read(eid)['elementType'] in ['Stair', 'Railing', 'CurtainWall'])
            finally:
                native['parameters'][field] = old
                restored = write(command, member, native)
                check(group + ' original setting restored', restored.get('success') and read(member)['parameters'][field] == old, restored)

        before = read(ids[2])
        pattern = before['curtainWall']['primaryPattern']['sizes']
        try:
            result = write('ModifyCurtainWalls', ids[2], dict(elementType='CurtainWall', curtainWall=dict(primaryPattern=dict(sizes=[1.5]))))
            check('curtain wall pattern edit accepted', result.get('success'), result)
            check('curtain wall pattern read back', read(ids[2])['curtainWall']['primaryPattern']['sizes'] == [1.5])
        finally:
            result = write('ModifyCurtainWalls', ids[2], dict(elementType='CurtainWall', curtainWall=dict(primaryPattern=dict(sizes=pattern))))
            check('curtain wall pattern restored', result.get('success') and read(ids[2])['curtainWall']['primaryPattern']['sizes'] == pattern, result)
    finally:
        args.report.write_text(json.dumps(dict(archicad=info, checks=checks, passed=bool(checks) and all(c['passed'] for c in checks)), indent=2) + '\n')
    print(json.dumps(dict(passed=sum(c['passed'] for c in checks), total=len(checks), failures=[c for c in checks if not c['passed']])))


if __name__ == '__main__':
    main()
