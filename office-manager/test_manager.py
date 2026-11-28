from pathlib import Path
import importlib.util,json,tempfile,unittest
src=Path(__file__).parent/'src/manager.py';spec=importlib.util.spec_from_file_location('manager',src);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
class SetupTests(unittest.TestCase):
 def test_preserve_and_repeat(self):
  with tempfile.TemporaryDirectory() as t:
   p=Path(t);(p/'.codex').mkdir();(p/'.codex/config.toml').write_text('# Office\nmodel="keep"\n[mcp_servers.other]\ncommand="/example"\n')
   (p/'.claude.json').write_text(json.dumps({'theme':'keep','mcpServers':{'other':{'command':'/example'}}}))
   req={'clients':['codex','claude'],'components':list(m.COMPONENTS),'daily':True};m.configure(p,req,activate=False)
   toml=m.tomlkit.parse((p/'.codex/config.toml').read_text());claude=json.loads((p/'.claude.json').read_text())
   self.assertEqual(toml['model'],'keep');self.assertEqual(claude['theme'],'keep');self.assertEqual(claude['mcpServers']['other']['command'],'/example')
   self.assertIn('# Office',(p/'.codex/config.toml').read_text());self.assertEqual(toml['mcp_servers']['photoshop-mcp']['env']['ANALYTICS_DISABLED'],'true')
   before=(p/'.claude.json').read_bytes();m.configure(p,req,activate=False);self.assertEqual(before,(p/'.claude.json').read_bytes())
   backups=list((m.storage(p)/'Backups').iterdir());self.assertEqual(len(backups),2)
   for b in backups:self.assertEqual(b.stat().st_mode&0o777,0o600)
   agent=p/'Library/LaunchAgents/ch.tapir.office.update-check.plist';self.assertTrue(agent.exists())
   req['daily']=False;m.configure(p,req,activate=False);self.assertFalse(agent.exists())
 def test_invalid_configuration_untouched(self):
  with tempfile.TemporaryDirectory() as t:
   p=Path(t);(p/'.claude.json').write_text('invalid JSON')
   with self.assertRaises(json.JSONDecodeError):m.configure(p,{'clients':['claude'],'components':['photoshop-mcp']},activate=False)
   self.assertEqual((p/'.claude.json').read_text(),'invalid JSON')
 def test_symlink_rejected(self):
  with tempfile.TemporaryDirectory() as t:
   p=Path(t);target=p/'settings.json';target.write_text('{}');(p/'.claude.json').symlink_to(target)
   with self.assertRaises(ValueError):m.configure(p,{'clients':['claude'],'components':['indesign-mcp']},activate=False)
   self.assertEqual(target.read_text(),'{}')
 def test_versions(self):
  self.assertGreater(m.version('99.0.10'),m.version('99.0.9'))
  with self.assertRaises(ValueError):m.version('latest; run command')
 def test_update_identity_rejected(self):
  old=m.release;m.release=lambda repo:{'assets':[{'name':'office-update.json','browser_download_url':'https://github.com/a'}]};fetch=m.fetch_json;m.fetch_json=lambda url:{'schemaVersion':1,'version':'99.0.9','teamId':'UNTRUSTED'}
  try:
   with tempfile.TemporaryDirectory() as t:
    r=m.check(Path(t));self.assertIsNone(r['office']);self.assertTrue(r['errors'])
  finally:m.release=old;m.fetch_json=fetch
if __name__=='__main__':unittest.main()
