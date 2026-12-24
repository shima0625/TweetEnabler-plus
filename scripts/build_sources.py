"""Source inputs bound to the standalone binary by the build stamp."""
import hashlib,pathlib

def compiled_source_hashes(base):
    base=pathlib.Path(base)
    paths=[base/'VERSION',base/'TEConfig.h',base/'Makefile',base/'control',base/'TweetEnablerPlus.plist',base/'scripts/build.sh',base/'scripts/build-stamp.py',base/'scripts/build_sources.py']
    paths.extend(p for p in (base/'src').rglob('*') if p.is_file() and (p.suffix in {'.h','.m','.plist'} or p.name=='Makefile') and '.theos' not in p.parts)
    return {p.relative_to(base).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(paths)}

def verify_compiled_sources(base,expected):
    current=compiled_source_hashes(base)
    if set(current)!=set(expected):raise ValueError('Source file set changed after build; rebuild required')
    for name,digest in current.items():
        if expected[name]!=digest:raise ValueError('Source changed after build: '+name)
