"""Check operation bindings against the independently reviewed upstream fixtures."""
import json,pathlib,re,sys
base=pathlib.Path(__file__).resolve().parent.parent
source=(base/'src/standalone/OperationData.h').read_text(encoding='utf8').split('static NSDictionary *TEUpstreamFeatures',1)[0]
fixture=(base/'tests/UpstreamOperationContracts.h').read_text(encoding='utf8')
config=(base/'TEConfig.h').read_text(encoding='utf8')
constants=dict(re.findall(r'static NSString \*const (kQueryId\w+)\s*=\s*@"([^"]+)"',config))
bindings=re.findall(r'@"([^"\n]+)":@\[@"([^"\n]+)",(kQueryId\w+)\]',source)
actual_rows=[(name,key,constants[constant]) for name,key,constant in bindings]
expected_rows=re.findall(r'@\[@"([^"\n]+)",@"([^"\n]+)",@"([^"\n]+)"\]',fixture)
actual={name:(key,qid) for name,key,qid in actual_rows}
expected={name:(key,qid) for name,key,qid in expected_rows}
if len(expected)!=28 or len(expected_rows)!=28 or len(actual_rows)!=len(actual):raise SystemExit('Incomplete or duplicate operation contracts')
differences=[name for name in sorted(set(actual)|set(expected)) if actual.get(name)!=expected.get(name)]
if differences:raise SystemExit('Operation contract mismatch: '+', '.join(differences))
print(json.dumps({'checked_operations':len(expected),'operation_preference_query_id_bindings':'match','check_kind':'static; does not execute Objective-C or contact X'},indent=2))
