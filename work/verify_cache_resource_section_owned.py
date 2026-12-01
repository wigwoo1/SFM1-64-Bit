"""Fresh native64 cache resource/frame proof versus frozen original semantics.

Compares the unchanged independently authored reference wire and a separate
native actual-usage oracle. Legacy counters are not trusted for actual usage.
"""
import hashlib,json,re,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_cache_record_frame_reference import oracle
from verify_composed_base_voice import verify_pe
from verify_sliding_door_spawn import verify_installed_ranges
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261201-cache-record-frame-checked/verify-w7vmqpvg/checked-results.json'
PIN='777e707a48fd006562d2eb5ae2ab1d05bc0816af3aad63a821b754be2e49ab74'
EXPECTED=dict(records=3,states=14,frame_events=13,client_notifications=2,ownership_transfers=1,native_refusals=28,fullwidth_ids=True,balanced_storage=True)

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def actual_oracle():
    held_bytes=[0,32,32,80,80,96,96,96,96,16,0,0,0,0]
    held_items=[0,1,1,2,2,3,3,3,3,1,0,0,0,0]
    out=bytearray()
    for phase in range(14):
        alive=[phase<11,phase<12,phase<13]
        out+=struct.pack('<I4Q',phase,sum(a*b for a,b in zip(alive,[32,48,16])),sum(alive),held_bytes[phase],held_items[phase])
    return bytes(out)

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());assert sha(prior['executable'])==prior['executable_sha256']
    protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for path,wanted_digest in protected.items():assert sha(path)==wanted_digest,path
    for name in ('source_cache_resource_section_candidate.h','cache_resource_owned_test_fixture.h','probe_cache_resource_section_owned.cpp','build_cache_resource_section_owned.cmd','verify_cache_resource_section_owned.py'):
        p=ROOT/'work'/name;protected[str(p)]=sha(p)
    owned=run/'owned';owned.mkdir()
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_cache_resource_section_owned.cmd'),str(owned)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (owned/'build-console.local.txt').write_text(build.stdout+build.stderr);log=(owned/'build.log').read_text() if (owned/'build.log').exists() else ''
    assert build.returncode==0,(build.returncode,log);assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=owned/'cache_resource_section_owned_x64.exe';executable_digest=verify_pe(exe,0x8664,0x20b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout
    (owned/'imports.local.txt').write_text(imports);dlls=[name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    raw=exe.read_bytes().lower();assert all(name not in raw for name in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll',b'datacache.dll',b'filesystem_stdio.dll'))
    expected,labels=oracle();assert len(expected)==3244 and hashlib.sha256(expected).hexdigest()=='736b5117589d192b7e0ce12454593a117ebbfd4948ce6ca22a5c1687ad3c99ee'
    actual_expected=actual_oracle();(run/'expected.bin').write_bytes(expected);(run/'expected-actual.bin').write_bytes(actual_expected);runs=[]
    for repeat in range(2):
        wire=owned/f'states-{repeat}.bin';p=subprocess.run([str(exe),str(wire)],cwd=owned,capture_output=True,text=True,timeout=45,creationflags=0x08000000)
        (owned/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(owned/f'run-{repeat}.stderr.local.txt').write_text(p.stderr)
        assert p.returncode==0,(p.returncode,p.stdout,p.stderr,str(run));assert json.loads(p.stdout)==EXPECTED,p.stdout
        actual=wire.read_bytes()
        if actual!=expected:
            first=next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None);field=next((text for offset,text in reversed(labels) if first is not None and offset<=first),'length');raise AssertionError((len(actual),len(expected),first,field,str(run)))
        assert Path(str(wire)+'.actual.bin').read_bytes()==actual_expected
        assert sha(exe)==executable_digest
        runs.append(dict(repeat=repeat,result=EXPECTED,legacy_wire_sha256=sha(wire),actual_wire_sha256=sha(str(wire)+'.actual.bin')))
        print(f'PASS owned x64 repeat{repeat}:14reference states,real fullwidth ownership,28refusals,independent actual usage and balanced storage',flush=True)
    # Fresh original32 build/runs with explicit corrected artifact hashing. This
    # uses private copied inputs only and preserves every frozen reference file.
    reference=subprocess.run([sys.executable,str(ROOT/'work/verify_cache_record_frame_artifacts.py'),str(run/'reference')],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'reference-build-console.local.txt').write_text(reference.stdout+reference.stderr);assert reference.returncode==0,(reference.returncode,reference.stdout,reference.stderr)
    report=json.loads(reference.stdout);reference_receipt=Path(report['receipt']);ref=json.loads(reference_receipt.read_text());assert sha(reference_receipt)==report['sha256'] and sha(ref['executable'])==ref['executable_sha256']
    assert ref['expected_sha256']==hashlib.sha256(expected).hexdigest()
    # Native reuse policy follows the actual FIFO free-list insertion and
    # generation increment bodies. Additional churn remains a native check,
    # not an unrun original reference claim.
    _,extra=verify_installed_ranges(Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin/datacache.dll'),run/'slot-retirement-services.local.txt',[
        ('whole manager generation retirement/free queue append',0x100177a0,0x10017836),
        ('whole actual list insertion',0x100171a0,0x1001724d)])
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,wanted_digest in deps.items():assert sha(ROOT/path)==wanted_digest,path
    for path,wanted_digest in protected.items():assert sha(path)==wanted_digest,path
    for path,wanted_digest in ref['guarded_inputs'].items():assert sha(path)==wanted_digest,path
    assert sha(exe)==executable_digest and sha(ref['executable'])==ref['executable_sha256']
    protected.update(ref['guarded_inputs']);protected[str(reference_receipt)]=sha(reference_receipt)
    result=dict(status='VERIFIED_BOUNDED_NATIVE64_CACHE_RESOURCE_SECTION_FRAME_LIFETIME',verified_utc=datetime.now(timezone.utc).isoformat(),
      native=dict(executable=str(exe),executable_sha256=executable_digest,warnings=0,direct_imports=dlls),reference=dict(receipt=str(reference_receipt),sha256=sha(reference_receipt),executable=ref['executable'],executable_sha256=ref['executable_sha256']),runs=runs,guarded_inputs=protected,extra_static_spans=extra,editor_dependencies_unchanged=543,editor_rebuilt=False,
      expected_legacy_bytes=len(expected),expected_legacy_sha256=sha(run/'expected.bin'),expected_actual_bytes=len(actual_expected),expected_actual_sha256=sha(run/'expected-actual.bin'),
      verified=['fresh strict original x86 and independent native x64 builds with zero warnings,two runs each;native takes output filename only and no original module arguments/imports/names','actual typed native cache/sections,6allocated native frame owners/section,generation handle slots,actual allocated records,borrowed legitimate payload/client ownership and real lifetime transfer','entire unchanged independent14state original3244byte normalized wire including legacy unsigned counter wrap reproduced;actual native usage separately matches504byte independent uint64 oracle without wrap','native actual method instrumentation checks outer-only C/B/A unlock and independent explicit C hold,nested duplicate fetch,held-remove output/client/history preservation','28native admission/failure cases preserve state and ownership,including all7section/frame allocation failure points,throwing/NULL record allocation failure,unsupported worker and cross-cache/section use','guarded native cache/section/frame/record owners and payload redzones/retired poison balanced;fullwidth section/record/frame/client/observer/function/payload identities checked above4GiB','additional high real native client ids retained in records and retirement callback;native generation reuse invalidates old handles and scope teardown retires remaining real payload','three actual native generic empty control sections remain unchanged;test isolation baseline only,not claimed original model-cache clients'],
      limitations=['single actual owner thread/selected slot,unlimited capacity,successful noexcept retirement client,insertion outside active frames;concurrency,pressure/eviction,new-in-frame insertion and original veto/failure paths not implemented/verified','native record/frame storage is independent typed ownership,not original x86ABI,pool packing,heap allocation policy or address reuse','legacy bookkeeping intentionally exposed separately from actual resource/hold totals;never use wrapped fields for budgets','native additional generation churn and RAII checks have static provenance and native verification,not paired original runtime churn/failure evidence','generic native resource service only;MDLCache model-specific clients,arbitrary model/mesh/animation loading,started full-final/public/world/editor integration remain pending'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),native_executable=str(exe),native_sha256=sha(exe),reference_executable=ref['executable'],reference_sha256=sha(ref['executable']),protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
