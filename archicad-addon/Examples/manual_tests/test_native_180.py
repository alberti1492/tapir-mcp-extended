"""Read-only preflight for a loaded 1.8.0 build; does not open/close Archicad.

Usage: python3 test_native_180.py --port 19723 --elements GUID GUID ... --report report.json
Use owner IDs for Stairs/Railings/Columns/Beams and segment IDs for Curtain Walls.
This script is deliberately read-only: runtime editing requires explicit fixtures.
"""
import argparse,json,pathlib,urllib.request


def main():
    p=argparse.ArgumentParser()
    p.add_argument('--port',type=int,required=True)
    p.add_argument('--elements',nargs='*',default=[])
    p.add_argument('--profiles',nargs='*',default=[])
    p.add_argument('--report',type=pathlib.Path,required=True)
    args=p.parse_args()
    def api(command,parameters):
        req=urllib.request.Request('http://127.0.0.1:'+str(args.port),json.dumps(dict(command=command,parameters=parameters)).encode(),{'Content-Type':'application/json'})
        with urllib.request.urlopen(req,timeout=30) as r: result=json.load(r)
        if not result.get('succeeded'): raise RuntimeError(result)
        return result['result']
    def tapir(name,parameters):
        result=api('API.ExecuteAddOnCommand',dict(addOnCommandId=dict(commandNamespace='TapirCommand',commandName=name),addOnCommandParameters=parameters))['addOnCommandResponse']
        if 'error' in result: raise RuntimeError(result)
        return result
    names=['GetNativeToolDefaults','SetNativeToolDefaults','GetElementGeometry','SetElementGeometry','GetAssemblySegmentSettings','SetAssemblySegmentSettings','GetProfileSettings','SetProfileSettings','SplitAssemblySegments','GetViewDesignOptions','SetViewDesignOptions','OpenNavigatorView','CreateGDLObjects','GetLibraryPartDefinition','UpdateGDLScripts','GetZoneSettings','SetZoneSettings','GetZoneLabelingSettings','SetZoneLabelingSettings']
    for name in names:
        available=api('API.IsAddOnCommandAvailable',dict(addOnCommandId=dict(commandNamespace='TapirCommand',commandName=name)))
        if not available.get('available'): raise RuntimeError('Required 1.8.0 command unavailable: '+name)
    result={'project':tapir('GetProjectInfo',{}),'version':tapir('GetAddOnVersion',{}),'commandsAvailable':names,
        'defaults':tapir('GetNativeToolDefaults',dict(elementTypes=['Stair','Railing','CurtainWall'])),'modelWrites':0,'zoneLabeling':tapir('GetZoneLabelingSettings',{})}
    if args.elements:
        elements=[dict(elementId=dict(guid=g)) for g in args.elements]
        result['geometry']=tapir('GetElementGeometry',dict(elements=elements))
        result['assembly']=tapir('GetAssemblySegmentSettings',dict(elements=elements))
        # Unsupported families return per-element errors, preserving array order.
    if args.profiles:
        result['profiles']=tapir('GetProfileSettings',dict(attributeIds=[dict(attributeId=dict(guid=g)) for g in args.profiles]))
    args.report.write_text(json.dumps(result,indent=2)+'\n')
    print('Read-only 1.8.0 preflight completed; inspect per-element results in '+str(args.report))


if __name__=='__main__': main()
