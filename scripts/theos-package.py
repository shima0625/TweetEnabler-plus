"""Validate and finish packages staged and built by Theos."""
import argparse,hashlib,io,json,pathlib,plistlib,re,shutil,subprocess,tarfile
import lief
from build_sources import verify_compiled_sources
parser=argparse.ArgumentParser()
parser.add_argument('phase',choices=['stage','manifest'])
parser.add_argument('path',type=pathlib.Path)
args=parser.parse_args()
base=pathlib.Path(__file__).resolve().parent.parent
version=(base/'VERSION').read_text(encoding='utf8').strip()
if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9.+:~_-]*',version):raise ValueError('Invalid VERSION')
module=base/'build/standalone/TETransportFix.dylib'
if not module.is_file():raise ValueError('Run make first')
stamp_path=module.parent/'build-source.json'
if not stamp_path.is_file():raise ValueError('Missing source build stamp; run make')
build_stamp=json.loads(stamp_path.read_text(encoding='utf8'))
if build_stamp['module_sha256']!=hashlib.sha256(module.read_bytes()).hexdigest():raise ValueError('Module differs from completed build stamp')
verify_compiled_sources(base,build_stamp['source_sha256'])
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
source_files=[base/name for name in ['VERSION','TEConfig.h','Makefile','control','TweetEnablerPlus.plist','LICENSE','THIRD_PARTY_NOTICES.md','README.md','requirements-build.txt','.gitattributes']]
for directory in ['src','tests','scripts','docs','HeaderRuntime']:
 source_files.extend(p for p in (base/directory).rglob('*') if p.is_file() and '__pycache__' not in p.parts)
source_hashes={p.relative_to(base).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(set(source_files))}
relative='Library/MobileSubstrate/DynamicLibraries/TweetEnablerPlus.dylib'
if args.phase=='stage':
 root=args.path.resolve();root.chmod(0o755)
 staged=root/relative
 if not staged.is_file() or staged.read_bytes()!=module.read_bytes():raise ValueError('Staged module differs from completed build')
 support=root/'Library/Application Support/TweetEnabler';support.mkdir(parents=True,exist_ok=True)
 shutil.copytree(base/'HeaderRuntime',support/'HeaderRuntime',dirs_exist_ok=True)
 for name in ['LICENSE','THIRD_PARTY_NOTICES.md']:shutil.copy2(base/name,support/name)
 (support/'source-manifest.json').write_text(json.dumps({'version':version,'source_sha256':source_hashes},indent=2)+'\n',encoding='utf8')
 for item in root.rglob('*'):item.chmod(0o755 if item.is_dir() else 0o644)
 print('Theos staging verified:',root)
else:
 result=args.path.resolve()
 control=subprocess.check_output(['dpkg-deb','--field',str(result)]).decode()
 fields=dict(line.split(': ',1) for line in control.splitlines() if ': ' in line)
 if fields.get('Version')!=version or fields.get('Package')!='com.himais0giiiin.twenabler' or fields.get('Architecture')!='iphoneos-arm':raise ValueError('Package control differs from build')
 archive=tarfile.open(fileobj=io.BytesIO(subprocess.check_output(['dpkg-deb','--fsys-tarfile',str(result)])))
 members={m.name.lstrip('./'):m for m in archive.getmembers() if m.isfile()}
 if [name for name in members if name.endswith('.dylib')]!=[relative]:raise ValueError('Expected one standalone module')
 if archive.extractfile(members[relative]).read()!=module.read_bytes():raise ValueError('Packaged module differs from completed build')
 expected={'Filter':{'Bundles':['com.atebits.Tweetie2']}}
 if plistlib.loads(archive.extractfile(members[relative.replace('.dylib','.plist')]).read())!=expected:raise ValueError('Unexpected substrate filter')
 embedded=json.loads(archive.extractfile(members['Library/Application Support/TweetEnabler/source-manifest.json']).read())
 if embedded!={'version':version,'source_sha256':source_hashes}:raise ValueError('Source changed during package build')
 for member in archive.getmembers():
  if member.uid!=0 or member.gid!=0:raise ValueError('Package paths must be owned by root')
  if member.isfile() and member.mode&0o777!=0o644:raise ValueError('Unexpected package file mode')
 manifest={'version':version,'architectures':['armv7','arm64'],'minimum_ios':'9.0','standalone':True,'compiled_source_sha256':build_stamp['source_sha256'],'module_sha256':hashlib.sha256(module.read_bytes()).hexdigest(),'package_sha256':hashlib.sha256(result.read_bytes()).hexdigest(),'source_sha256':source_hashes}
 path=result.with_suffix('.manifest.json');path.write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf8')
 print('Theos package verified:',result);print('Package and source manifest:',path)
