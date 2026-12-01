"""Build and compare the bounded native64 middle-rules lifecycle profile.

The original reference verifier remains the authority for the x86 run. Native
inputs and outputs are disposable files under D:/SFM64-development-tests only.
"""
import hashlib,json,re,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
ORIGINAL_RECEIPT=TEST/'20261130-middle-rules-accepted/verify-amgpb3kf/results.json'
ORIGINAL_PIN='24431f02b73e8a89b8df0abac6455662a1ba66371c6b69fca5666f9f0a4ed7c4'
INHERITED_RECEIPT=TEST/'20261130-native-inherited-accepted/verify-cx65k3ho/results.json'
INHERITED_PIN='50dab77e14b9fea4a61538db79cfbc0b566652d058889031c8ec7638a82d7b50'
DUMP=Path(r'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe')

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def compare(path,expected,labels):
    actual=Path(path).read_bytes()
    if actual!=expected:
        at=next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),min(len(actual),len(expected)))
        label=next((name for offset,name in reversed(labels) if offset<=at),'header')
        raise AssertionError(dict(file=str(path),first_difference=at,field=label,actual_size=len(actual),expected_size=len(expected),actual_hex=actual[max(0,at-8):at+24].hex(),expected_hex=expected[max(0,at-8):at+24].hex()))

def source_guards():
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
    assert len(deps)==543 and all(sha(ROOT/p)==h for p,h in deps.items())
    guards={str(ROOT/p):h for p,h in deps.items()}
    for receipt,pin in ((ORIGINAL_RECEIPT,ORIGINAL_PIN),(INHERITED_RECEIPT,INHERITED_PIN)):
        assert sha(receipt)==pin
        guards[str(receipt)]=pin
        record=json.loads(receipt.read_text())
        for name,digest in record.get('guarded_inputs',{}).items():
            path=Path(name)
            if path.exists():
                assert sha(path)==digest,(str(path),digest,sha(path))
                guards[str(path)]=digest
    def visit(path):
        path=Path(path).resolve();key=str(path)
        if key in guards:return
        guards[key]=sha(path)
        if path.suffix.lower() in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/inc)
    for name in ('source_middle_rules_candidate.h','probe_middle_rules_owned.cpp','build_middle_rules_owned.cmd','verify_middle_rules_owned.py'):
        visit(ROOT/'work'/name)
    # The original-side reference sources and native inherited sources are also
    # pinned by the accepted receipts; explicitly confirm these key files.
    for name in ('source_inherited_rules_candidate.h','probe_inherited_rules_owned.cpp','build_inherited_rules_owned.cmd','verify_inherited_rules_owned.py',
                 'probe_middle_rules_reference.cpp','build_middle_rules_reference.cmd','verify_middle_rules_reference.py',
                 'middle_rules_crt_test_fixture.h','middle_rules_reference_fixture.h','middle_rules_snapshot_test_fixture.h','middle_rules_tokenizer_observation_test_fixture.h'):
        path=ROOT/'work'/name
        if str(path) not in guards:guards[str(path)]=sha(path)
    return guards

def main(parent):
    parent=Path(parent).resolve();assert parent.is_relative_to(TEST.resolve()),parent
    parent.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
    guards=source_guards()

    # Freshly rebuild and run the complete x86 reference gate in its own D-only
    # output directory. Its verifier pins the original binary/reference inputs.
    ref_parent=run/'reference-gate';ref_parent.mkdir()
    ref=subprocess.run([sys.executable,str(ROOT/'work/verify_middle_rules_reference.py'),str(ref_parent)],cwd=ROOT,capture_output=True,text=True,timeout=900)
    (run/'reference-gate.stdout.txt').write_text(ref.stdout);(run/'reference-gate.stderr.txt').write_text(ref.stderr)
    assert ref.returncode==0,(ref.returncode,ref.stdout,ref.stderr)
    found=re.search(r'"receipt":\s*"([^"]+)"',ref.stdout);assert found,ref.stdout
    ref_receipt=Path(found.group(1));ref_data=json.loads(ref_receipt.read_text())
    reference_exe=Path(ref_data['executable']);reference_hash=ref_data['executable_sha256']
    assert sha(reference_exe)==reference_hash

    from verify_middle_rules_reference import oracle
    expected,labels=oracle();assert len(expected)==6447 and hashlib.sha256(expected).hexdigest()=='db1a28e6af5bb0add5e52d7336138090778748adfe59f4f1dd9f04faad0e3bb4'
    (run/'expected.bin').write_bytes(expected);(run/'wire-labels.json').write_text(json.dumps(labels,indent=2))

    owned_dir=run/'owned';owned_dir.mkdir()
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_middle_rules_owned.cmd'),str(owned_dir)],cwd=ROOT,capture_output=True,text=True,timeout=240)
    (owned_dir/'build-console.txt').write_text(build.stdout+build.stderr)
    log=(owned_dir/'build.log').read_text() if (owned_dir/'build.log').exists() else ''
    assert build.returncode==0,(build.returncode,build.stdout,build.stderr,log)
    assert not re.search(r'\b(?:warning|error)\s+[A-Z]?\d+',log,re.I),log
    from verify_composed_base_voice import verify_pe
    native_exe=owned_dir/'middle_rules_owned_x64.exe';native_hash=verify_pe(native_exe,0x8664,0x20b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(native_exe)],capture_output=True,text=True,timeout=60,check=True).stdout
    (owned_dir/'imports.txt').write_text(imports)
    dlls=[x.lower() for x in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)]
    assert dlls==['kernel32.dll'],dlls
    raw=native_exe.read_bytes()
    assert all(n.encode().lower() not in raw.lower() for n in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll','engine.dll','server.dll'))

    runs=[]
    for repeat in range(2):
        ref_out=run/f'reference-state-{repeat}.bin'
        # The reference verifier's accepted runtime path is the protected F: installation.
        game=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
        providers=ref_receipt.parent/'providers';mount=ref_receipt.parent/'files'
        p=subprocess.run([str(reference_exe),str(game/'bin/engine.dll'),str(providers),str(mount),str(game/'tf/bin/server.dll'),str(ref_out)],cwd=ref_receipt.parent,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        (run/f'reference-{repeat}.stdout.txt').write_text(p.stdout);(run/f'reference-{repeat}.stderr.txt').write_text(p.stderr)
        assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
        compare(ref_out,expected,labels)
        native_out=run/f'native-state-{repeat}.bin'
        pn=subprocess.run([str(native_exe),'-','-',str(ref_receipt.parent/'files'),str(native_out)],cwd=owned_dir,capture_output=True,text=True,timeout=30,creationflags=0x08000000)
        (run/f'native-{repeat}.stdout.txt').write_text(pn.stdout);(run/f'native-{repeat}.stderr.txt').write_text(pn.stderr)
        assert pn.returncode==0,(pn.returncode,pn.stdout,pn.stderr)
        result=json.loads(pn.stdout)
        assert result==dict(passed=True,snapshots=4,commands_dispatched=3,recorder_calls=5,config_opens=2,native_voice_allocations_retired=2,tokenizer_calls=1,null_player_lookups=1,out_of_profile_rejections=3,invalid_index_guards=2),result
        compare(native_out,expected,labels)
        runs.append(dict(repeat=repeat,reference_wire_sha256=sha(ref_out),native=result,native_wire_sha256=sha(native_out)))

    assert all(sha(path)==digest for path,digest in guards.items()),[(p,h,sha(p)) for p,h in guards.items() if sha(p)!=h]
    receipt=dict(status='VERIFIED_BOUNDED_NATIVE64_MIDDLE_RULES_PROFILE',verified_utc=datetime.now(timezone.utc).isoformat(),
        original_reference=dict(receipt=str(ref_receipt),receipt_sha256=sha(ref_receipt),executable=str(reference_exe),executable_sha256=reference_hash),
        native_build=dict(executable=str(native_exe),sha256=native_hash,warnings=0,direct_imports=dlls),runs=runs,
        expected_wire_bytes=len(expected),expected_wire_sha256=sha(run/'expected.bin'),snapshots_per_run=4,
        guarded_inputs=guards,editor_rebuilt=False,editor_dependencies_unchanged=543,
        verified=['fresh x86 original-reference and x64 native builds; both run twice against independently authored expected snapshots','native x64 has asInvoker manifest, 8 MiB stack, PE32+ and only direct KERNEL32 import; no 32-bit SFM runtime input','derived native factory owner identity equals the actual fullwidth root/currentRules publication','typed middle owner/scalars/512-byte team list, team arrays/count and three documented wire-padding bytes are emitted from owned state','empty-list semicolon tokenizer operation observed once; player index/null-edict lookup executes once; invalid index guards tested','nonempty team list, other maxClients and nonnull edict domains reject before inherited state mutation','native nested voice buffers retire exactly once; inherited service/control/module cleanup passes; protected source and all 543 editor dependencies remain unchanged'],
        limitations=['only pre-start, maxClients=1, null-edict, empty team-list, empty map, skill1, authored config/voice files, inactive-recorder profile is verified','no native engine/editor integration, live players, nonempty team parsing or full SFM application compatibility is claimed'])
    out=run/'results.json';out.write_text(json.dumps(receipt,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(out),sha256=sha(out),native_executable=str(native_exe),native_sha256=native_hash,wire_sha256=receipt['expected_wire_sha256']),indent=2))

if __name__=='__main__':main(sys.argv[1])
