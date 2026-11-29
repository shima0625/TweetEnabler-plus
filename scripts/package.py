"""Package TweetEnabler+ directly from its source-built module (Linux/WSL)."""
import argparse,hashlib,json,pathlib,plistlib,re,shutil,subprocess,tempfile
import lief
parser=argparse.ArgumentParser()
parser.add_argument('--output-dir',type=pathlib.Path,default=pathlib.Path('build/package-output'))
parser.add_argument('--module',type=pathlib.Path)
args=parser.parse_args()
base=pathlib.Path(__file__).resolve().parent.parent
version=(base/'VERSION').read_text(encoding='utf8').strip()
if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9.+:~_-]*',version):raise ValueError('Invalid VERSION')
module=args.module or base/'build/standalone/TETransportFix.dylib'
if not module.is_file():raise ValueError('Run scripts/build.sh first')
stamp_path=module.parent/'build-source.json'
if not stamp_path.is_file():raise ValueError('Missing source build stamp; run scripts/build.sh')
build_stamp=json.loads(stamp_path.read_text(encoding='utf8'))
if build_stamp['module_sha256']!=hashlib.sha256(module.read_bytes()).hexdigest():raise ValueError('Module differs from completed build stamp')
for name,sha in build_stamp['source_sha256'].items():
 if hashlib.sha256((base/name).read_bytes()).hexdigest()!=sha:raise ValueError('Source changed after build: '+name)
compiled=lief.MachO.parse(str(module))
if len(compiled)!=2 or {str(b.header.cpu_type) for b in compiled}!={'CPU_TYPE.ARM','CPU_TYPE.ARM64'}:raise ValueError('Expected armv7 and arm64 module')
for binary in compiled:
 subtype=9 if str(binary.header.cpu_type)=='CPU_TYPE.ARM' else 0
 if binary.header.cpu_subtype&0xffffff!=subtype:raise ValueError('Unexpected CPU subtype')
 if not binary.has_code_signature:raise ValueError('Module must be signed')
 strings=binary.get_section('__cstring')
 if not strings or ('loaded '+version+' source reconstruction').encode() not in bytes(strings.content):raise ValueError('Stale module version; rebuild')
 if b'standalone source protocol active' not in bytes(strings.content):raise ValueError('Expected standalone source build')
 minima=[command for command in binary.commands if str(command.command).endswith('VERSION_MIN_IPHONEOS')]
 if len(minima)!=1 or tuple(minima[0].version)!=(9,0,0):raise ValueError('Minimum iOS differs from target')
 for library in binary.libraries:
  if library.name.endswith('/TweetEnabler.dylib') or library.name.endswith('/TETransportFix.dylib'):raise ValueError('Upstream/replacement load dependency is prohibited')
source_files=[base/name for name in ['VERSION','LICENSE','THIRD_PARTY_NOTICES.md','README.md','requirements-build.txt','.gitattributes']]
for directory in ['src','tests','scripts','docs','HeaderRuntime']:
 source_files.extend(p for p in (base/directory).rglob('*') if p.is_file() and '__pycache__' not in p.parts)
source_hashes={p.relative_to(base).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(set(source_files))}
output=args.output_dir.resolve();output.mkdir(parents=True,exist_ok=True)
with tempfile.TemporaryDirectory(prefix='tweetenabler-plus-') as temporary:
 root=pathlib.Path(temporary)/'package';dynamic=root/'Library/MobileSubstrate/DynamicLibraries';dynamic.mkdir(parents=True)
 shutil.copy2(module,dynamic/'TweetEnablerPlus.dylib')
 (dynamic/'TweetEnablerPlus.plist').write_bytes(plistlib.dumps({'Filter':{'Bundles':['com.atebits.Tweetie2']}}))
 support=root/'Library/Application Support/TweetEnabler';support.mkdir(parents=True)
 shutil.copytree(base/'HeaderRuntime',support/'HeaderRuntime')
 for name in ['LICENSE','THIRD_PARTY_NOTICES.md']:shutil.copy2(base/name,support/name)
 (support/'source-manifest.json').write_text(json.dumps({'version':version,'source_sha256':source_hashes},indent=2)+'\n',encoding='utf8')
 control=root/'DEBIAN';control.mkdir()
 (control/'control').write_text('\n'.join([
  'Package: com.himais0giiiin.twenabler','Name: TweetEnabler+','Version: '+version,
  'Architecture: iphoneos-arm','Section: Tweaks','Depends: mobilesubstrate, firmware (>= 9.0)',
  'Maintainer: TweetEnabler+ contributors','Author: TweetEnabler+ contributors; upstream TweetEnabler by himais0giiiin',
  'Conflicts: org.tweetenabler.responsefix','Replaces: org.tweetenabler.responsefix',
  'Homepage: https://github.com/shima0625/TweetEnabler-plus',
  'Description: Source-built compatibility tweak for Twitter 7.29.1.','']) ,encoding='utf8')
 root.chmod(0o755)
 for item in root.rglob('*'):item.chmod(0o755 if item.is_dir() else 0o644)
 result=output/('com.himais0giiiin.twenabler_'+version+'_iphoneos-arm.deb')
 subprocess.run(['dpkg-deb','--root-owner-group','-Zgzip','-b',str(root),str(result)],check=True)
manifest={'version':version,'architectures':['armv7','arm64'],'minimum_ios':'9.0','standalone':True,'compiled_source_sha256':build_stamp['source_sha256'],'module_sha256':hashlib.sha256(module.read_bytes()).hexdigest(),'package_sha256':hashlib.sha256(result.read_bytes()).hexdigest(),'source_sha256':source_hashes}
manifest_path=result.with_suffix('.manifest.json');manifest_path.write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf8')
print('Standalone package:',result)
print('Package and source manifest:',manifest_path)
