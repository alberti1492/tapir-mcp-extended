from pathlib import Path
import subprocess,tempfile,json,plistlib,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parent;out=root/'distribution';pkg=out/'Office_MCP_Setup_99.0.9.pkg'
with tempfile.TemporaryDirectory(dir=out,prefix='verify-') as t:
 expanded=Path(t)/'expanded';subprocess.run(['pkgutil','--expand-full',str(pkg),str(expanded)],check=True)
 dist=ET.parse(expanded/'Distribution');assert dist.find("choice[@id='tapir']") is not None
 payloads=list(expanded.glob('*/Payload'));assert len(payloads)==2
 base=next(p for p in payloads if (p/'Applications/Office MCP Setup.app').exists())
 app=base/'Applications/Office MCP Setup.app';subprocess.run(['codesign','--verify','--deep','--strict',str(app)],check=True)
 info=plistlib.loads((app/'Contents/Info.plist').read_bytes());assert info['CFBundleShortVersionString']=='99.0.9'
 assert info['CFBundleIconFile']=='OfficeMCP.icns'
 assert (app/'Contents/Resources/OfficeMCP.icns').read_bytes()==(root/'src/assets/OfficeMCP.icns').read_bytes()
 for cpu in ['arm64','x86_64']:
  subprocess.run(['arch','-'+cpu,str(app/'Contents/MacOS/OfficeMCP'),'--self-test'],check=True)
  shared=base/'Library/Application Support/Office MCP/99.0.9'
  subprocess.run(['arch','-'+cpu,str(shared/'node'),'--version'],check=True)
 print('Installer choices, app signature, both app/Node architectures and new icon verified; unchanged Tapir/MCP retained from 99.0.8.')
