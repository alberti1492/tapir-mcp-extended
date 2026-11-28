from pathlib import Path
import importlib.util,io,tempfile,hashlib,unittest
from unittest.mock import patch
from types import SimpleNamespace
p=Path(__file__).parent/'src/manager.py';spec=importlib.util.spec_from_file_location('manager_security',p);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
class UpdateSecurity(unittest.TestCase):
 def feed(self,payload=b'test package'):
  return {'version':'99.0.9','packageURL':'https://github.com/'+m.REPO+'/releases/download/office-99.0.9/Office.pkg','sha256':hashlib.sha256(payload).hexdigest()}
 def invoke(self,profile,feed,data=b'test package',run=None):
  with patch.object(m,'check',return_value={'office':{'available':True,'feed':feed}}),patch.object(m.urllib.request,'urlopen',return_value=io.BytesIO(data)),patch.object(m.subprocess,'run',side_effect=run) as process:
   result=m.download(profile)
  return result
 def test_untrusted_download_origin(self):
  with tempfile.TemporaryDirectory() as t:
   feed=self.feed();feed['packageURL']='https://untrusted.example/Office.pkg'
   with self.assertRaisesRegex(ValueError,'URL'):self.invoke(Path(t),feed)
 def test_checksum_rejection(self):
  with tempfile.TemporaryDirectory() as t:
   with self.assertRaisesRegex(ValueError,'checksum'):self.invoke(Path(t),self.feed(),b'changed package')
   self.assertFalse(list(Path(t).rglob('*.download')))
 def test_wrong_signer(self):
  with tempfile.TemporaryDirectory() as t:
   def run(args,**kw):return SimpleNamespace(returncode=0,stdout='Developer ID Installer: Somebody Else (OTHERTEAM)')
   with self.assertRaisesRegex(ValueError,'not signed'):self.invoke(Path(t),self.feed(),run=run)
 def test_gatekeeper_rejection(self):
  with tempfile.TemporaryDirectory() as t:
   def run(args,**kw):return SimpleNamespace(returncode=1 if 'spctl' in args[0] else 0,stdout='Developer ID Installer: Matthias Peterseim ('+m.TEAM+')')
   with self.assertRaisesRegex(ValueError,'macOS did not accept'):self.invoke(Path(t),self.feed(),run=run)
 def test_package_version_mismatch(self):
  with tempfile.TemporaryDirectory() as t:
   def run(args,**kw):
    if '--expand' in args:
     p=Path(args[-1]);p.mkdir();(p/'Distribution').write_text('<installer-gui-script><pkg-ref id="ch.tapir.office.manager" version="99.0.7"/></installer-gui-script>')
    return SimpleNamespace(returncode=0,stdout='Developer ID Installer: Matthias Peterseim ('+m.TEAM+')')
   with self.assertRaisesRegex(ValueError,'version does not match'):self.invoke(Path(t),self.feed(),run=run)
 def test_verified_package_kept(self):
  with tempfile.TemporaryDirectory() as t:
   def run(args,**kw):
    if '--expand' in args:
     p=Path(args[-1]);p.mkdir();(p/'Distribution').write_text('<installer-gui-script><pkg-ref id="ch.tapir.office.manager" version="99.0.9"/></installer-gui-script>')
    return SimpleNamespace(returncode=0,stdout='Developer ID Installer: Matthias Peterseim ('+m.TEAM+')')
   r=self.invoke(Path(t),self.feed(),run=run);self.assertEqual(Path(r['package']).read_bytes(),b'test package')
if __name__=='__main__':unittest.main()
