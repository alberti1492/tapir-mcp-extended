from pathlib import Path
import subprocess,plistlib
root=Path(__file__).resolve().parent;out=root/'distribution';payload=out/'base-payload';shared=payload/'Library/Application Support/Office MCP/99.0.9';app=payload/'Applications/Office MCP Setup.app'
identity='Developer ID Application: Matthias Peterseim (85NFHB6JMH)';installer='Developer ID Installer: Matthias Peterseim (85NFHB6JMH)'
def run(*args):subprocess.run(list(map(str,args)),check=True)
magic={b'\xcf\xfa\xed\xfe',b'\xce\xfa\xed\xfe',b'\xca\xfe\xba\xbe',b'\xca\xfe\xba\xbf'}
for p in shared.rglob('*'):
 if not p.is_file() or p.is_symlink():continue
 with p.open('rb') as f:head=f.read(4)
 if head not in magic:continue
 args=['codesign','--force','--timestamp','--options','runtime','--sign',identity]
 if p.name=='node':args+=['--entitlements',root/'src/node-entitlements.plist']
 run(*args,p);run('codesign','--verify','--strict',p)
for p in sorted(shared.rglob('*.app'),key=lambda p:len(p.parts),reverse=True):run('codesign','--force','--timestamp','--options','runtime','--sign',identity,p)
run('codesign','--force','--timestamp','--options','runtime','--sign',identity,app)
run('codesign','--verify','--deep','--strict',app)
for name,source,scripts,identifier in [('base',payload,out/'base-scripts','ch.tapir.office.manager'),('tapir',out/'tapir-payload',out/'tapir-scripts','ch.tapir.office.archicad29')]:
 plist=out/(name+'-components.plist');run('pkgbuild','--analyze','--root',source,plist)
 components=plistlib.loads(plist.read_bytes())
 for c in components:c['BundleIsRelocatable']=False
 plist.write_bytes(plistlib.dumps(components))
 run('pkgbuild','--root',source,'--install-location','/','--identifier',identifier,'--version','99.0.9','--component-plist',plist,'--ownership','recommended','--scripts',scripts,out/(name+'.pkg'))
run('productbuild','--distribution',out/'Distribution.xml','--resources',out/'resources','--package-path',out,'--sign',installer,'--timestamp',out/'Office_MCP_Setup_99.0.9.pkg')
run('pkgutil','--check-signature',out/'Office_MCP_Setup_99.0.9.pkg')
