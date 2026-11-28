from pathlib import Path
import subprocess,tempfile,json,plistlib,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parent;out=root/'distribution';pkg=out/'Office_MCP_Setup_99.0.8.pkg'
with tempfile.TemporaryDirectory(dir=out,prefix='verify-') as t:
 expanded=Path(t)/'expanded';subprocess.run(['pkgutil','--expand-full',str(pkg),str(expanded)],check=True)
 dist=ET.parse(expanded/'Distribution');assert dist.find("choice[@id='tapir']") is not None
 payloads=list(expanded.glob('*/Payload'));assert len(payloads)==2
 base=next(p for p in payloads if (p/'Applications/Office MCP Setup.app').exists())
 app=base/'Applications/Office MCP Setup.app';subprocess.run(['codesign','--verify','--deep','--strict',str(app)],check=True)
 info=plistlib.loads((app/'Contents/Info.plist').read_bytes());assert info['CFBundleShortVersionString']=='99.0.8'
 for cpu in ['arm64','x86_64']:
  subprocess.run(['arch','-'+cpu,str(app/'Contents/MacOS/OfficeMCP'),'--self-test'],check=True)
  shared=base/'Library/Application Support/Office MCP/99.0.8'
  subprocess.run(['arch','-'+cpu,str(shared/'node'),'--version'],check=True)
  runtime=base/'Library/Application Support/Tapir Office/99.0.7'
  result=subprocess.check_output(['arch','-'+cpu,str(runtime/cpu/'python/bin/python3'),'-I',str(runtime/'plugins/tapir-archicad-office/serve.py'),str(runtime/cpu/'site-packages'),'--check'],text=True)
  catalog=json.loads(result);assert catalog['extendedVersion']=='99.0.7' and catalog['tapirCommands']==848
 print('Installer choices, app signature, both app/Node/Python architectures and matched Tapir catalog verified.')
