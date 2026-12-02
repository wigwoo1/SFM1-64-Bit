"""Fresh paired original/native budget states and inherited ownership regressions.

Native binaries take no original inputs. Original providers/private artifacts
remain under the dedicated D test root; originals and accepted gates are frozen.
"""
import hashlib,json,re,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from derive_cache_budget_policy import generated_sources
from verify_cache_budget_reference import oracle
from verify_cache_resource_section_owned import actual_oracle, EXPECTED as REGRESSION_REPORT
from verify_cache_record_frame_reference import oracle as frame_oracle
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261202-cache-budget3/verify-3beaju56/results.json'
PIN='f758c9f385966f0c0e63701af0ea97a5c6066d54964500f8ecae03bb2462e16c'
REPORT=dict(passed=True,records=3,states=14,evictions=3,callback_states=3,record_returns=3,fullwidth_contexts=True,balanced_storage=True,reentry_refusals=3,pressure_admission_refusals=1)

def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def receipt_call(script,directory,run):
    p=subprocess.run([sys.executable,str(ROOT/'work'/script),str(directory)],cwd=ROOT,capture_output=True,text=True,timeout=900)
    (run/(script+'.stdout.local.txt')).write_text(p.stdout)
    (run/(script+'.stderr.local.txt')).write_text(p.stderr)
    assert p.returncode==0,(script,p.returncode,p.stdout,p.stderr)
    # These accepted scripts print progress before their final JSON summary.
    start=p.stdout.rfind('\n{');summary=json.loads(p.stdout[start+1:] if start>=0 else p.stdout)
    path=Path(summary['receipt']);assert sha(path)==summary['sha256']
    return path,json.loads(path.read_text())

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    protected[prior['executable']]=prior['executable_sha256']
    for path,digest in protected.items():assert sha(path)==digest,path
    for name,content in generated_sources().items():assert (ROOT/'work'/name).read_bytes()==content.encode('utf-8'),name
    names=list(generated_sources())+['derive_cache_budget_policy.py','probe_cache_budget_owned.cpp','build_cache_budget_owned.cmd','verify_cache_budget_owned.py']
    for name in names:protected[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    expected,callback_expected=oracle();regression_expected,_=frame_oracle();actual_expected=actual_oracle()
    assert len(expected)==2044 and hashlib.sha256(expected).hexdigest()=='5a62f37dfda3ede3af53aa1c16f605d3252d867769cf15e441925e21e1fc3423'
    assert len(callback_expected)==156 and hashlib.sha256(callback_expected).hexdigest()=='8431911a484e29a987804506c106c203ff9d05b9020a96da5b5ebf40dd532a2e'
    native=run/'native';native.mkdir();build=subprocess.run(['cmd','/c',str(ROOT/'work/build_cache_budget_owned.cmd'),str(native)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (native/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
    builds={};runs=[]
    for kind in ('budget','regression'):
        log=(native/(kind+'-build.log')).read_text();assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
        exe=native/('cache_budget_owned_x64.exe' if kind=='budget' else 'cache_budget_regression_x64.exe')
        executable_digest=verify_pe(exe,0x8664,0x20b)
        imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout
        (native/(kind+'-imports.local.txt')).write_text(imports)
        dlls=[n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
        assert all(n not in exe.read_bytes().lower() for n in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll',b'datacache.dll'))
        builds[kind]=dict(executable=str(exe),sha256=executable_digest,warnings=0,direct_imports=dlls)
        for profile in (('low','high') if kind=='budget' else ('default',)):
            for repeat in range(2):
                wire=native/f'{kind}-{profile}-{repeat}.bin';args=[str(exe),str(wire)]+([profile] if kind=='budget' else [])
                p=subprocess.run(args,cwd=native,capture_output=True,text=True,timeout=60,creationflags=0x08000000)
                (native/f'{kind}-{profile}-{repeat}.stdout.local.txt').write_text(p.stdout);(native/f'{kind}-{profile}-{repeat}.stderr.local.txt').write_text(p.stderr)
                assert p.returncode==0,(kind,profile,repeat,p.returncode,p.stdout,p.stderr)
                assert json.loads(p.stdout)==(REPORT if kind=='budget' else REGRESSION_REPORT),p.stdout
                streams=[(wire,expected if kind=='budget' else regression_expected),(Path(str(wire)+('.callbacks.bin' if kind=='budget' else '.actual.bin')),callback_expected if kind=='budget' else actual_expected)]
                for path,wanted in streams:
                    actual=path.read_bytes()
                    if actual!=wanted:raise AssertionError((kind,profile,repeat,str(path),len(actual),len(wanted),next((i for i,(a,b) in enumerate(zip(actual,wanted)) if a!=b),None)))
                runs.append(dict(kind=kind,profile=profile,repeat=repeat,result=json.loads(p.stdout),streams=[dict(path=str(path),bytes=path.stat().st_size,sha256=sha(path)) for path,_ in streams]))
                print(f'PASS native {kind} {profile} repeat{repeat}: independent whole streams,real storage and lifetime checks',flush=True)
    original_path,original=receipt_call('verify_cache_budget_reference.py',run/'original-budget',run)
    assert original['warnings']==0 and len(original['runs'])==2 and original['expected']['states']['sha256']==hashlib.sha256(expected).hexdigest() and original['expected']['callbacks']['sha256']==hashlib.sha256(callback_expected).hexdigest()
    assert sha(original['executable'])==original['executable_sha256']
    for native_run in runs:
        if native_run['kind']=='budget':
            for stream,suffix in zip(native_run['streams'],('', '.callbacks.bin')):
                assert Path(stream['path']).read_bytes()==(original_path.parent/('states-0.bin'+suffix)).read_bytes()
    print('PASS freshly rebuilt original occupied-budget profile repeated twice; all native budget/callback bytes match',flush=True)
    old_path,old=receipt_call('verify_cache_resource_section_owned.py',run/'accepted-unlimited-regression',run)
    assert old['native']['warnings']==0 and len(old['runs'])==2 and old['expected_legacy_sha256']==hashlib.sha256(regression_expected).hexdigest()
    assert sha(old['native']['executable'])==old['native']['executable_sha256']
    print('PASS unchanged unlimited candidate and original frame reference freshly rebuilt and repeated',flush=True)
    for result,path in ((original,original_path),(old,old_path)):
        protected.update(result['guarded_inputs']);protected[str(path)]=sha(path)
    for path,digest in protected.items():assert sha(path)==digest,path
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    for entry in builds.values():assert sha(entry['executable'])==entry['sha256']
    result=dict(status='VERIFIED_BOUNDED_NATIVE64_OCCUPIED_CACHE_BUDGET',verified_utc=datetime.now(timezone.utc).isoformat(),builds=builds,runs=runs,original=dict(receipt=str(original_path),sha256=sha(original_path),executable=original['executable'],executable_sha256=original['executable_sha256']),accepted_unlimited_regression=dict(receipt=str(old_path),sha256=sha(old_path),native=old['native'],reference=old['reference']),guarded_inputs=protected,editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['one actual typed native record/slot/generation owner with intrusive eligible/held queues and FIFO free slots;no shadow records,payloads or fake lookup suppression','14whole original/native/Python states and3whole consuming callback states;default32MiB,explicit hold touch order,nested holds,shrinking64/16/0,over-budget protected record,last-public-unlock immediate consumption,empty/repeated capacity changes','actual manager usage/slot invalidation/generation retirement/free-queue insertion precede borrowed reason1 callback;guarded actual record and payload live during callback;legacy statistics update and exact record allocation return follow successful consuming client','actual section/client/callable/record/payload pointers above4GiB,high client ids retain fullwidth through callback;high/low native profiles each twice,normalized observation ids only','new named policy preserves complete3244byte legacy frame/remove wire and504byte actual-usage wire twice including28native refusal cases,additional high client ids/generation reuse/RAII cleanup;old frozen native and original x86 regressions also freshly rebuilt and repeated','fresh strict native budget/regression plus original budget/oldnative/frame reference builds zero warnings,PE32+/8MiB/asInvoker/directKERNEL32only,native no original module args/imports/names;guards/retiredpoison/whole storage balance;543editor closure andprotected inputs unchanged'],
      limitations=['bounded serialized owner thread and successful noexcept clients;no native manager mutex or original thread/lock ABI claim;read-only callback observations supported,mutating reentry explicitly refused,not original reentrancy/veto/error parity','insertion must fit current capacity;constrained insertion refuses before effects until original pressure-admission semantics are proven;multiple occupied sections/frame-held budget consumption/reuse under pressure require paired original runtime extension','inherited native frames/handle reuse retain unlimited-profile evidence,not proof of every combined budget/frame/section policy;default capacity models observed initialized32MiB without implementing control registration','new independent named policy and tests are not editor integration;complete map-memory/cache setup,total-memory input lifetime,edict/standard entity/world/application workflows remain incomplete;no original application launch or writes;editor unchanged'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),builds=builds,original_executable=original['executable'],original_sha256=original['executable_sha256'],protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
