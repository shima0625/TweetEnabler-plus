"""Ensure a package cannot describe source files added after compilation."""
import pathlib,sys,tempfile,unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'scripts'))
from build_sources import compiled_source_hashes,verify_compiled_sources

class BuildSourcesTests(unittest.TestCase):
    def setUp(self):
        self.temporary=tempfile.TemporaryDirectory();self.addCleanup(self.temporary.cleanup);self.root=pathlib.Path(self.temporary.name)
        for name in ['VERSION','TEConfig.h','Makefile','control','TweetEnablerPlus.plist','scripts/build.sh','scripts/build-stamp.py','scripts/build_sources.py','src/main.m']:
            p=self.root/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text('fixture',encoding='utf8')
        self.stamp=compiled_source_hashes(self.root)
    def test_same_source(self):verify_compiled_sources(self.root,self.stamp)
    def test_modified_source(self):
        (self.root/'src/main.m').write_text('changed',encoding='utf8')
        with self.assertRaisesRegex(ValueError,'Source changed after build'):verify_compiled_sources(self.root,self.stamp)
    def test_changed_build_configuration(self):
        for name in ['TEConfig.h','Makefile','control','TweetEnablerPlus.plist']:
            with self.subTest(name=name):
                p=self.root/name;original=p.read_bytes();p.write_bytes(b'changed')
                try:
                    with self.assertRaisesRegex(ValueError,'Source changed after build'):verify_compiled_sources(self.root,self.stamp)
                finally:p.write_bytes(original)
    def test_added_source(self):
        (self.root/'src/new.h').write_text('new',encoding='utf8')
        with self.assertRaisesRegex(ValueError,'file set changed'):verify_compiled_sources(self.root,self.stamp)
    def test_deleted_source(self):
        (self.root/'src/main.m').unlink()
        with self.assertRaisesRegex(ValueError,'file set changed'):verify_compiled_sources(self.root,self.stamp)
if __name__=='__main__':unittest.main()
