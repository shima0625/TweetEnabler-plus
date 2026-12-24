"""Bind a completed module to the exact source files used by its build."""
import hashlib,json,pathlib,sys
base=pathlib.Path(__file__).resolve().parent.parent
phase=sys.argv[1];output=pathlib.Path(sys.argv[2]);output.mkdir(parents=True,exist_ok=True)
from build_sources import compiled_source_hashes
current=compiled_source_hashes(base)
pending=output/'build-source-pending.json';finished=output/'build-source.json'
if phase=='begin':pending.write_text(json.dumps(current,indent=2)+'\n',encoding='utf8')
elif phase=='finish':
 before=json.loads(pending.read_text(encoding='utf8'))
 if before!=current:raise SystemExit('Source changed during build; rebuild required')
 module=output/'TETransportFix.dylib';legacy=output/'TweetEnablerPlusLegacy.dylib'
 finished.write_text(json.dumps({'source_sha256':current,'module_sha256':hashlib.sha256(module.read_bytes()).hexdigest(),'legacy_module_sha256':hashlib.sha256(legacy.read_bytes()).hexdigest()},indent=2)+'\n',encoding='utf8')
else:raise SystemExit('Expected begin or finish')
