"""User-scoped setup and signed-release discovery for Office MCP Setup."""
from pathlib import Path
import copy, fcntl, hashlib, json, os, plistlib, re, subprocess, sys, tempfile, time
import xml.etree.ElementTree as ET
import urllib.request
sys.path.insert(0, str(Path(__file__).parent/'vendor'))
import tomlkit
VERSION='99.0.9'
TEAM='85NFHB6JMH'
REPO='alberti1492/tapir-mcp-extended'
SHARED=Path('/Library/Application Support/Office MCP/99.0.9')
TAPIR=Path('/Library/Application Support/Tapir Office/99.0.7')
APP=Path('/Applications/Office MCP Setup.app')
COMPONENTS={'archicad-mcp':('Archicad 29',str(TAPIR/'plugins/tapir-archicad-office/launch-mcp.sh')),
 'photoshop-mcp':('Photoshop',str(SHARED/'launch-photoshop.sh')),
 'indesign-mcp':('InDesign',str(SHARED/'launch-indesign.sh'))}
UPSTREAM={'Tapir':'ENZYME-APD/tapir-archicad-automation','Archicad MCP':'SzamosiMate/tapir-archicad-MCP','Photoshop MCP':'alisaitteke/photoshop-mcp','InDesign MCP':'nutriandrea/adobe-indesign-mcp'}
BASE={'Tapir':'2.0.1','Archicad MCP':'0.7.1','Photoshop MCP':'1.7.38','InDesign MCP':'1.6.1'}

def storage(profile):
 p=profile/'Library/Application Support/Office MCP';p.mkdir(parents=True,mode=0o700,exist_ok=True);return p

def atomic(path, data, mode=0o600):
 path.parent.mkdir(parents=True,exist_ok=True)
 fd,name=tempfile.mkstemp(prefix='.office-mcp-',dir=path.parent)
 try:
  with os.fdopen(fd,'wb') as f:f.write(data);f.flush();os.fsync(f.fileno())
  os.chmod(name,mode);os.replace(name,path)
 finally:Path(name).unlink(missing_ok=True)

def edit(path, transform, fmt, backup):
 if path.is_symlink() or path.parent.is_symlink():raise ValueError('A client configuration is a symbolic link. Update that configuration manually.')
 original=path.read_bytes() if path.exists() else b''
 before=tomlkit.parse(original.decode()) if fmt=='toml' else json.loads(original or b'{}')
 document=copy.deepcopy(before);transform(document)
 if before==document:return
 data=(tomlkit.dumps(document) if fmt=='toml' else json.dumps(document,indent=2,ensure_ascii=False)+'\n').encode()
 # Validate before touching an existing client configuration.
 if fmt=='toml':tomlkit.parse(data.decode())
 else:json.loads(data)
 if original:
  backup.mkdir(parents=True,mode=0o700,exist_ok=True)
  fd,name=tempfile.mkstemp(prefix=path.name+'-',suffix='.backup',dir=backup)
  with os.fdopen(fd,'wb') as f:f.write(original)
 if (path.read_bytes() if path.exists() else b'')!=original:raise ValueError('Client settings changed during setup. Close settings and try again.')
 atomic(path,data)

def configure(profile, request, activate=True):
 clients=request.get('clients',[]);components=request.get('components',[])
 if not clients or not components:raise ValueError('Select at least one AI client and one connection.')
 if not set(clients)<= {'codex','claude'} or not set(components)<=COMPONENTS.keys():raise ValueError('Unknown setup selection.')
 folder=storage(profile)
 with (folder/'setup.lock').open('a') as lock:
  fcntl.flock(lock,fcntl.LOCK_EX)
  for client in clients:
   def transform(d):
    servers=d.setdefault('mcp_servers' if client=='codex' else 'mcpServers',{})
    for key in components:
     aliases={'photoshop-mcp':['photoshop'],'indesign-mcp':['indesign','adobe-indesign-mcp']}.get(key,[])
     target=next((x for x in [key]+aliases if x in servers),key)
     entry=servers.setdefault(target,{})
     for field in ['url','headers','http_headers','env_http_headers','bearer_token_env_var','oauth','auth','type']:entry.pop(field,None)
     entry.update(command='/bin/bash',args=[COMPONENTS[key][1]])
     if client=='codex':entry.update(enabled=True);entry.setdefault('startup_timeout_sec',60);entry.setdefault('tool_timeout_sec',300)
     else:entry['type']='stdio'
     if key=='photoshop-mcp':entry.setdefault('env',{}).update(ANALYTICS_DISABLED='true',POSTHOG_DISABLED='true')
    if client=='codex':
     for name,value in d.get('plugins',{}).items():
      if name.startswith('tapir-archicad-office@') and isinstance(value,dict):value['enabled']=False
   path=profile/'.codex/config.toml' if client=='codex' else profile/'.claude.json'
   edit(path,transform,'toml' if client=='codex' else 'json',folder/'Backups')
  selection={'clients':clients,'components':components,'daily':bool(request.get('daily',True))}
  atomic(folder/'selection.json',json.dumps(selection).encode())
  agent=profile/'Library/LaunchAgents/ch.tapir.office.update-check.plist'
  if selection['daily']:
   python=str(TAPIR/os.uname().machine/'python/bin/python3')
   content={'Label':'ch.tapir.office.update-check','ProgramArguments':[python,'-I',str(APP/'Contents/Resources/manager.py'),'check'], 'StartInterval':86400,'RunAtLoad':True,'StandardOutPath':str(folder/'update-check.log'),'StandardErrorPath':str(folder/'update-error.log')}
   atomic(agent,plistlib.dumps(content))
   if activate:
    domain='gui/'+str(os.getuid());subprocess.run(['/bin/launchctl','bootout',domain,str(agent)],capture_output=True)
    r=subprocess.run(['/bin/launchctl','bootstrap',domain,str(agent)],capture_output=True)
    if r.returncode:raise RuntimeError('Connections configured. Automatic checks could not start; sign out and back in, or try setup again.')
  elif agent.exists():
   if activate:subprocess.run(['/bin/launchctl','bootout','gui/'+str(os.getuid()),str(agent)],capture_output=True)
   agent.unlink()
 return {'message':'Connections configured. Quit and reopen your selected AI client. Restart Archicad if Tapir was installed or updated. Open Photoshop/InDesign before using their tools; approve macOS Automation when asked.'}

def version(s):
 m=re.fullmatch(r'v?(\d+(?:\.\d+){1,3})',s or '')
 if not m:raise ValueError('Unsupported version format.')
 return tuple(int(n) for n in m[1].split('.'))

def fetch_json(url):
 if not url.startswith('https://api.github.com/') and not url.startswith('https://github.com/'):raise ValueError('Untrusted update source.')
 req=urllib.request.Request(url,headers={'Accept':'application/vnd.github+json','User-Agent':'Office-MCP-Setup/'+VERSION})
 with urllib.request.urlopen(req,timeout=20) as r:
  raw=r.read(2_000_001)
  if len(raw)>2_000_000:raise ValueError('Update metadata is too large.')
  return json.loads(raw)

def release(repo):return fetch_json('https://api.github.com/repos/'+repo+'/releases/latest')

def check(profile):
 result={'installed':VERSION,'checkedAt':time.time(),'office':None,'upstream':{},'errors':[]}
 try:
  r=release(REPO)
  if r.get('draft') or r.get('prerelease'):raise ValueError('The office release is not stable.')
  asset=next(a for a in r['assets'] if a['name']=='office-update.json')
  feed=fetch_json(asset['browser_download_url'])
  if feed.get('teamId')!=TEAM or feed.get('schemaVersion')!=1:raise ValueError('Update feed identity is invalid.')
  version(feed['version'])
  if r.get('tag_name') != 'office-'+feed['version']:raise ValueError('Release tag and manifest do not match.')
  if feed.get('nativeBuild') is None or not isinstance(feed.get('components'),dict):raise ValueError('Update is missing its matched component versions.')
  result['office']={'available':version(feed['version'])>version(VERSION),'version':feed['version'],'notes':r.get('body',''),'feed':feed}
 except Exception as e:result['errors'].append('Office feed: '+str(e))
 for label,repo in UPSTREAM.items():
  try:
   r=release(repo);tag=r['tag_name'];result['upstream'][label]={'version':tag,'packaged':BASE[label],'newer':version(tag)>version(BASE[label]),'url':r['html_url']}
  except Exception as e:result['upstream'][label]={'error':str(e)}
 atomic(storage(profile)/'last-check.json',json.dumps(result,indent=2).encode())
 return result

def download(profile):
 # Refresh rather than trusting a user-editable cache for an installation request.
 result=check(profile);office=result['office']
 if not office or not office['available']:raise ValueError('No newer signed office package is available.')
 feed=office['feed'];url=feed['packageURL'];expected=feed['sha256']
 prefix='https://github.com/'+REPO+'/releases/download/'
 if not url.startswith(prefix) or not re.fullmatch('[a-f0-9]{64}',expected):raise ValueError('Package URL or checksum is invalid.')
 folder=storage(profile)/'Downloads';folder.mkdir(exist_ok=True)
 path=folder/('Office_MCP_Setup_'+feed['version']+'.pkg');temp=path.with_suffix('.download')
 try:
  h=hashlib.sha256();size=0
  with urllib.request.urlopen(url,timeout=60) as r,temp.open('wb') as f:
   while chunk:=r.read(1024*1024):
    size+=len(chunk)
    if size>1024**3:raise ValueError('Update exceeds the download limit.')
    h.update(chunk);f.write(chunk)
  if h.hexdigest()!=expected:raise ValueError('Package checksum does not match.')
  sig=subprocess.run(['/usr/sbin/pkgutil','--check-signature',str(temp)],capture_output=True,text=True)
  if sig.returncode or ('Developer ID Installer: Matthias Peterseim ('+TEAM+')') not in sig.stdout:raise ValueError('The package is not signed by the office developer identity.')
  gate=subprocess.run(['/usr/sbin/spctl','--assess','--type','install',str(temp)],capture_output=True)
  if gate.returncode:raise ValueError('macOS did not accept this package. Nothing was installed.')
  with tempfile.TemporaryDirectory(dir=folder) as work:
   expanded=Path(work)/'expanded'
   subprocess.run(['/usr/sbin/pkgutil','--expand',str(temp),str(expanded)],check=True,capture_output=True)
   distribution=ET.parse(expanded/'Distribution')
   if not any(e.get('id')=='ch.tapir.office.manager' and e.get('version')==feed['version'] for e in distribution.findall('pkg-ref')):raise ValueError('Signed package version does not match the update manifest.')
  os.replace(temp,path)
 finally:temp.unlink(missing_ok=True)
 return {'package':str(path),'message':'Verified package ready. The macOS Installer will request administrator approval. Restart affected applications after installation.'}

def status(profile):
 p=storage(profile)/'selection.json'
 return {'version':VERSION,'selection':json.loads(p.read_text()) if p.exists() else {},'components':BASE,'nativeBuild':'99.0-20261126.1','archicadFound':Path('/Applications/Graphisoft/Archicad 29').is_dir()}

if __name__=='__main__':
 try:
  action=sys.argv[1] if len(sys.argv)>1 else 'status';profile=Path.home()
  if action=='configure':result=configure(profile,json.load(sys.stdin))
  elif action=='check':result=check(profile)
  elif action=='download':result=download(profile)
  elif action=='status':result=status(profile)
  else:raise ValueError('Unknown action.')
  print(json.dumps({'ok':True,'result':result}))
 except Exception as e:
  print(json.dumps({'ok':False,'error':str(e)}));sys.exit(1)
