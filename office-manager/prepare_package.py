from pathlib import Path
import shutil,subprocess,plistlib,json
root=Path(__file__).resolve().parent
old=root.parent/'outputs/tapir-office-99.0.7';out=root/'distribution';payload=out/'base-payload';out.mkdir(exist_ok=True)
shared=payload/'Library/Application Support/Office MCP/99.0.9';shared.mkdir(parents=True,exist_ok=True)
tapir=payload/'Library/Application Support/Tapir Office/99.0.7'
if not tapir.exists():shutil.copytree(old/'payload/Library/Application Support/Tapir Office/99.0.7',tapir,symlinks=True)
# Optional Adobe connectors are already local after package installation; the app enables only selected ones.
if (shared/'adobe').exists():shutil.rmtree(shared/'adobe')
shutil.copytree(root/'adobe-runtime',shared/'adobe',symlinks=True)
# Package the MCP server, not Photoshop's separate standalone chat UI or proprietary Claude CLI.
for unused in (shared/'adobe/node_modules/@anthropic-ai').glob('claude-agent-sdk*'):
 if unused.is_dir():shutil.rmtree(unused)
for name in ['indesign-session.mjs','indesign-proxy.mjs']:shutil.copy2(root/'src'/name,shared/name)
def run(*args):subprocess.run(list(map(str,args)),check=True)
run('lipo','-create',root/'node-downloads/node-v24.21.0-darwin-arm64/bin/node',root/'node-downloads/node-v24.21.0-darwin-x64/bin/node','-output',shared/'node')
module=shared/'adobe/node_modules/better-sqlite3/build/Release/better_sqlite3.node';module.parent.mkdir(parents=True,exist_ok=True)
run('lipo','-create',root/'native-sqlite/arm64/better_sqlite3.node',root/'native-sqlite/x86_64/better_sqlite3.node','-output',module)
for kind,command in [('photoshop', 'exec "$here/node" "$here/adobe/node_modules/@alisaitteke/photoshop-mcp/dist/index.js"'),('indesign','exec "$here/node" "$here/indesign-session.mjs"')]:
 path=shared/('launch-'+kind+'.sh');path.write_text('#!/bin/bash\nset -euo pipefail\nhere="$(cd "$(dirname "$0")" && pwd)"\nexport ANALYTICS_DISABLED=true POSTHOG_DISABLED=true\n'+command+'\n');path.chmod(0o755)
app=payload/'Applications/Office MCP Setup.app';macos=app/'Contents/MacOS';resources=app/'Contents/Resources';macos.mkdir(parents=True,exist_ok=True);resources.mkdir(exist_ok=True)
run('lipo','-create',root/'build/manager-arm64',root/'build/manager-x86_64','-output',macos/'OfficeMCP')
for name in ['manager.py','vendor']:
 p=root/'src'/name
 if p.is_dir():shutil.copytree(p,resources/name,dirs_exist_ok=True)
 else:shutil.copy2(p,resources/name)
shutil.copy2(root/'src/assets/OfficeMCP.icns',resources/'OfficeMCP.icns')
(app/'Contents/Info.plist').write_bytes(plistlib.dumps({'CFBundleIdentifier':'ch.tapir.office.setup','CFBundleName':'Office MCP Setup','CFBundleDisplayName':'Office MCP Setup','CFBundleIconFile':'OfficeMCP.icns','CFBundleExecutable':'OfficeMCP','CFBundlePackageType':'APPL','CFBundleShortVersionString':'99.0.9','CFBundleVersion':'99.0.9','LSMinimumSystemVersion':'13.5','NSHighResolutionCapable':True,'NSHumanReadableCopyright':'Tapir Office; includes separately licensed open-source MCP projects.','NSAppleEventsUsageDescription':'Connect your selected AI client to Adobe applications when you approve their Automation requests.'}))
# Tapir add-on is a separate optional Installer component.
native=out/'tapir-payload/Applications/Graphisoft/Archicad 29/Add-Ons/TapirAddOn_AC29_Mac.bundle'
if not native.exists():native.parent.mkdir(parents=True,exist_ok=True);shutil.copytree(old/'payload/Applications/Graphisoft/Archicad 29/Add-Ons'/native.name,native,symlinks=True)
(out/'base-scripts').mkdir(exist_ok=True);(out/'tapir-scripts').mkdir(exist_ok=True)
post=out/'base-scripts/postinstall';post.write_text('''#!/bin/bash
set -euo pipefail
user="$(/usr/bin/stat -f '%Su' /dev/console)"
case "$user" in root|loginwindow|_mbsetupuser|'') echo 'Log into the colleague account and open Office MCP Setup from Applications.'; exit 0;; esac
uid="$(/usr/bin/id -u "$user")"
/bin/launchctl asuser "$uid" /usr/bin/sudo -H -u "$user" /usr/bin/open '/Applications/Office MCP Setup.app' || true
''');post.chmod(0o755)
# Preserve proven native backup/preflight; update its backup release label.
p=out/'tapir-scripts/preinstall';p.write_text((old/'package-scripts/preinstall').read_text().replace('99.0.7','99.0.9'));p.chmod(0o755)
resources=out/'resources';resources.mkdir(exist_ok=True)
text='''<html><body style="font-family:Helvetica;font-size:13px"><h1>Office MCP Setup</h1><p>This signed package installs the setup/update app, offline Python and Node runtimes, custom Tapir/MCP, and optional Photoshop and InDesign connectors. Install the Adobe/Archicad applications and Codex or Claude separately.</p><p>Under Customize, include Tapir for Archicad 29 if wanted. It requires Archicad 29 in its standard Applications folder. The setup app works without Archicad for Adobe-only users.</p><p>After installation, Office MCP Setup opens. Choose Codex, Claude Code, or both; select your tools and click Connect selected tools. Photoshop and InDesign are optional and inactive until selected.</p><p>Restart your AI client after configuration; save and restart Archicad after installing/updating Tapir. Open Adobe before using it. Approve macOS Automation when asked; this cannot be replaced by administrator approval.</p><p>The app includes read-only test prompts, daily update checks with optional notifications, and signed office updates. It checks upstream releases too, preserving the custom Tapir fork. Update installation may request administrator approval again.</p></body></html>'''
for name in ['Welcome.html','ReadMe.html','Conclusion.html']:(resources/name).write_text(text)
(out/'Distribution.xml').write_text('''<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2"><title>Office MCP Setup</title><welcome file="Welcome.html"/><readme file="ReadMe.html"/><conclusion file="Conclusion.html"/>
<allowed-os-versions><os-version min="13.5"/></allowed-os-versions><options customize="allow" require-scripts="true" hostArchitectures="arm64,x86_64"/><domains enable_localSystem="true" enable_currentUserHome="false" enable_anywhere="false"/>
<choices-outline><line choice="base"/><line choice="tapir"/></choices-outline>
<choice id="base" title="Setup app, runtimes and optional Adobe connectors" enabled="false" selected="true"><pkg-ref id="ch.tapir.office.manager"/></choice>
<choice id="tapir" title="Tapir custom add-on for Archicad 29" start_selected="system.files.fileExistsAtPath('/Applications/Graphisoft/Archicad 29/Add-Ons')"><pkg-ref id="ch.tapir.office.archicad29"/></choice>
<pkg-ref id="ch.tapir.office.manager" version="99.0.9">base.pkg</pkg-ref><pkg-ref id="ch.tapir.office.archicad29" version="99.0.9">tapir.pkg</pkg-ref></installer-gui-script>''')
for source,name in [(root/'adobe-runtime/node_modules/@alisaitteke/photoshop-mcp/LICENSE','LICENSE-photoshop.txt'),(root/'adobe-runtime/node_modules/indesign-nutria-mcp/LICENSE','LICENSE-indesign.txt'),(root/'node-downloads/node-v24.21.0-darwin-arm64/LICENSE','LICENSE-node.txt')]:
 if source.exists():shutil.copy2(source,shared/name)
print(out)
