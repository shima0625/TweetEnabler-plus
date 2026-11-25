"""Build a local deb from the user's original 0.3.7 package (Linux/WSL).

Requires: Python lief, dpkg-deb, ldid; first run build.sh.
The original application/tweak is not downloaded or included in this repository.
"""
import argparse,hashlib,pathlib,shutil,subprocess,tarfile,io
import lief

def ar_members(data):
    if not data.startswith(b'!<arch>\n'):raise ValueError('Not a Debian ar archive')
    offset=8;members={}
    while offset<len(data):
        header=data[offset:offset+60]
        if len(header)!=60 or header[58:]!=b'`\n':raise ValueError('Invalid ar header')
        length=int(header[48:58]);name=header[:16].decode('ascii').strip().rstrip('/')
        members[name]=data[offset+60:offset+60+length];offset+=60+length+(length%2)
    return members

def read_tar(blob,names):
    result={}
    with tarfile.open(fileobj=io.BytesIO(blob),mode='r:*') as archive:
        for member in archive:
            name=member.name.removeprefix('./')
            if name in names:
                if not member.isfile():raise ValueError('Expected regular file: '+name)
                result[name]=archive.extractfile(member).read()
    if set(result)!=set(names):raise ValueError('Required original files are missing')
    return result

parser=argparse.ArgumentParser();parser.add_argument('--original-deb',type=pathlib.Path,required=True);parser.add_argument('--output-dir',type=pathlib.Path,default=pathlib.Path('build'));args=parser.parse_args()
base=pathlib.Path(__file__).resolve().parent
raw=args.original_deb.read_bytes()
if hashlib.sha256(raw).hexdigest()!='ca52a9390fed908a52d6e00cba272c4b57286bb362378f33b051c5f761f0eb4c':raise ValueError('Expected the analyzed upstream TweetEnabler 0.3.7 deb; refusing unknown binary offsets/contracts')
if not (base/'TETransportFix.dylib').is_file():raise ValueError('Run build.sh first')
parts=ar_members(raw);data=next(v for k,v in parts.items() if k.startswith('data.tar'));control=next(v for k,v in parts.items() if k.startswith('control.tar'))
prefix='Library/MobileSubstrate/DynamicLibraries/'
files=read_tar(data,[prefix+'TweetEnabler.dylib',prefix+'TweetEnabler.plist']);ctl=read_tar(control,['control'])['control'].decode()
output=args.output_dir.resolve();output.mkdir(parents=True,exist_ok=True)
root=output/'package'
if root.exists():raise ValueError('Output package directory already exists; choose a fresh output directory')
target=root/prefix;target.mkdir(parents=True)
original=output/'original.dylib';original.write_bytes(files[prefix+'TweetEnabler.dylib'])
fat=lief.MachO.parse(str(original));before=[bytes(b.get_section('__text').content) for b in fat]
for binary in fat:
    binary.remove_signature();binary.add_library('/Library/Application Support/TweetEnabler/TETransportFix.dylib')
patched=target/'TweetEnabler.dylib';fat.write(str(patched))
after=lief.MachO.parse(str(patched))
assert len(after)==len(before)==2
for index,binary in enumerate(after):assert bytes(binary.get_section('__text').content)==before[index]
subprocess.run(['ldid','-S',str(patched)],check=True)
assert all(binary.has_code_signature for binary in lief.MachO.parse(str(patched))), 'Patched tweak must be signed before packaging'
(target/'TweetEnabler.plist').write_bytes(files[prefix+'TweetEnabler.plist'])
private=root/'Library/Application Support/TweetEnabler';private.mkdir(parents=True)
shutil.copy2(base/'TETransportFix.dylib',private/'TETransportFix.dylib');shutil.copytree(base/'HeaderRuntime',private/'HeaderRuntime')
for source in list(base.glob('*.h'))+[base/'TETransportNative.m',base/'LICENSE',base/'THIRD_PARTY_NOTICES.md',base/'README.md',base/'VERSION']:shutil.copy2(source,private/source.name)
version=(base/'VERSION').read_text().strip();lines=[]
for line in ctl.splitlines():
    if line.startswith('Installed-Size:'):continue
    if line.startswith('Version:'):line='Version: '+version
    if line.startswith('Name:'):line='Name: TweetEnabler (Compatibility)'
    if line.startswith('Maintainer:'):line='Maintainer: TweetEnabler Compatibility contributors'
    if line.startswith('Description:'):line='Description: Local TweetEnabler 0.3.7 with transport and response compatibility corrections.'
    if line.startswith(('Homepage:','Depiction:','SileoDepiction:')):continue
    lines.append(line)
lines.append('Homepage: https://github.com/shima0625/TweetEnabler-Compatibility')
debian=root/'DEBIAN';debian.mkdir();(debian/'control').write_text('\n'.join(lines)+'\n')
for item in root.rglob('*'):item.chmod(0o755 if item.is_dir() else 0o644)
result=output/('com.himais0giiiin.twenabler_'+version+'_iphoneos-arm.deb')
subprocess.run(['dpkg-deb','--root-owner-group','-Zgzip','-b',str(root),str(result)],check=True)
print('Both original __text sections unchanged. Package:',result)
