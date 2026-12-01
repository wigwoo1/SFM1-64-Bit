"""Build and verify the bounded owned x64 round-constructor profile."""
import hashlib,json,re,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
ROUND_RECEIPT=TEST/'20261130-round-constructor-accepted/verify-4hnm6ilf/results.json'
ROUND_PIN='3caaddf44b2267556f22bfb6f74504f7ce786a07905f83249c1e33523bc366ad'
ROUND_EXE=ROUND_RECEIPT.parent/'round_rules_reference_x86.exe'
ROUND_EXE_PIN='e31d7503d06f5e15ebe0390fef06dda26986693dcc04951f03102b22ece6172d'
MIDDLE_RECEIPT=TEST/'20261130-native-middle-rules-accepted/verify-vlsaoi_6/results.json'
MIDDLE_PIN='3aad35809054ea1e2552a6e136dc1a34aa6d172de8a0a5d1f009c81d02204a98'
TABLE_RECEIPT=TEST/'20261130-round-state-table-strict/verify-5ej4ygal/results.json'
TABLE_PIN='6db85c48f9316a9694892dd89f8c4cd5492d7cd607f34930004f0e1b372a67f6'
DUMP=Path(r'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe')

def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def compare(path,expected,labels):
    actual=Path(path).read_bytes()
    if actual!=expected:
        at=next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),min(len(actual),len(expected)))
        label=next((name for offset,name in reversed(labels) if offset<=at),'header')
        raise AssertionError(dict(file=str(path),first_difference=at,field=label,actual_size=len(actual),expected_size=len(expected),actual_hex=actual[max(0,at-8):at+24].hex(),expected_hex=expected[max(0,at-8):at+24].hex()))

def guarded_sources():
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies']
    assert len(deps)==543 and all(sha(ROOT/name)==digest for name,digest in deps.items())
    guards={str(ROOT/name):digest for name,digest in deps.items()}
    for path,pin in ((ROUND_RECEIPT,ROUND_PIN),(ROUND_EXE,ROUND_EXE_PIN),(MIDDLE_RECEIPT,MIDDLE_PIN),(TABLE_RECEIPT,TABLE_PIN)):
        assert sha(path)==pin,(path,sha(path),pin)
        guards[str(path)]=pin
        record=json.loads(path.read_text()) if path.suffix=='.json' else {}
        for name,digest in record.get('guarded_inputs',{}).items():
            candidate=Path(name)
            if candidate.exists():
                assert sha(candidate)==digest,(candidate,sha(candidate),digest)
                guards[str(candidate)]=digest
    def visit(path):
        path=Path(path).resolve(); key=str(path)
        if key in guards:return
        guards[key]=sha(path)
        if path.suffix.lower() in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/inc)
    for name in ('source_round_rules_candidate.h','probe_round_rules_owned.cpp','build_round_rules_owned.cmd','verify_round_rules_owned.py'):
        visit(ROOT/'work'/name)
    return guards

def main(parent):
    parent=Path(parent).resolve();assert parent.is_relative_to(TEST.resolve()),parent
    parent.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
    guards=guarded_sources()
    # Freshly rebuild the original x86 reference gate in a separate disposable
    # directory. The reference verifier only reads the installed game files.
    ref_parent=run/'reference-gate';ref_parent.mkdir()
    ref=subprocess.run([sys.executable,str(ROOT/'work/verify_round_rules_reference.py'),str(ref_parent)],cwd=ROOT,capture_output=True,text=True,timeout=1200)
    (run/'reference-gate.stdout.txt').write_text(ref.stdout);(run/'reference-gate.stderr.txt').write_text(ref.stderr)
    assert ref.returncode==0,(ref.returncode,ref.stdout,ref.stderr)
    found=re.search(r'"receipt":\s*"([^"]+)"',ref.stdout);assert found,ref.stdout
    reference_receipt=Path(found.group(1));reference_data=json.loads(reference_receipt.read_text())
    reference_exe=Path(reference_data['executable']);assert sha(reference_exe)==reference_data['executable_sha256']
    from verify_round_rules_reference import oracle
    expected,labels=oracle()
    assert len(expected)==9967 and hashlib.sha256(expected).hexdigest()=='bade47d7a513e2ce388744eb643c87314e24878ca614b6df5ef41da6439dc230'
    (run/'expected.bin').write_bytes(expected);(run/'wire-labels.json').write_text(json.dumps(labels,indent=2))

    owned=run/'owned';owned.mkdir()
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_round_rules_owned.cmd'),str(owned)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (owned/'build-console.txt').write_text(build.stdout+build.stderr)
    log=(owned/'build.log').read_text() if (owned/'build.log').exists() else ''
    assert build.returncode==0,(build.returncode,build.stdout,build.stderr,log)
    assert not re.search(r'\b(?:warning|error)\s+[A-Z]?\d+',log,re.I),log
    from verify_composed_base_voice import verify_pe
    native_exe=owned/'round_rules_owned_x64.exe';native_hash=verify_pe(native_exe,0x8664,0x20b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(native_exe)],capture_output=True,text=True,timeout=60,check=True).stdout
    (owned/'imports.txt').write_text(imports)
    dlls=[item.lower() for item in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)]
    assert dlls==['kernel32.dll'],dlls
    binary=native_exe.read_bytes()
    assert all(name.encode().lower() not in binary.lower() for name in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll','engine.dll','server.dll'))
    results=[]
    for repeat in range(2):
        reference_out=run/f'reference-{repeat}.bin'
        game=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
        p=subprocess.run([str(reference_exe),str(game/'bin/engine.dll'),str(reference_receipt.parent/'providers'),str(reference_receipt.parent/'files'),str(game/'tf/bin/server.dll'),str(reference_out),str(reference_receipt.parent/'round-extra.bin')],cwd=reference_receipt.parent,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        (run/f'reference-{repeat}.stdout.txt').write_text(p.stdout);(run/f'reference-{repeat}.stderr.txt').write_text(p.stderr)
        assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
        lines=p.stdout.splitlines();assert len(lines)==2 and lines[0]=='Executing listen server config file',p.stdout
        ref_result=json.loads(lines[1]);assert ref_result==dict(passed=True,supplied_owner_bytes=2316,voice_menus=1,voice_items=1,commands_dispatched=3,config_opens=2,recorder_calls=5,deferred_config_verified=True)
        compare(reference_out,expected,labels)
        native_out=run/f'native-{repeat}.bin'
        pn=subprocess.run([str(native_exe),'-','-',str(reference_receipt.parent/'files'),str(native_out)],cwd=owned,capture_output=True,text=True,timeout=30,creationflags=0x08000000)
        (run/f'native-{repeat}.stdout.txt').write_text(pn.stdout);(run/f'native-{repeat}.stderr.txt').write_text(pn.stderr)
        assert pn.returncode==0,(pn.returncode,pn.stdout,pn.stderr)
        native_result=json.loads(pn.stdout)
        assert native_result==dict(passed=True,snapshots=4,commands_dispatched=3,recorder_calls=5,config_opens=2,native_voice_allocations_retired=2,tokenizer_calls=1,null_player_lookups=1,out_of_profile_rejections=7,invalid_index_guards=2,round_deadline_bits=1036831949,empty_event_deliveries=0,round_controls_retired=2,round_event_create_attempts=1,round_specific_rejections=4,delivered_notifications=0),native_result
        compare(native_out,expected,labels)
        results.append(dict(repeat=repeat,reference_wire_sha256=sha(reference_out),native=native_result,native_wire_sha256=sha(native_out)))
    assert all(sha(path)==digest for path,digest in guards.items()),[(path,digest,sha(path)) for path,digest in guards.items() if sha(path)!=digest]
    receipt=dict(status='VERIFIED_BOUNDED_NATIVE64_ROUND_RULES_PROFILE',verified_utc=datetime.now(timezone.utc).isoformat(),
      original_reference=dict(receipt=str(reference_receipt),receipt_sha256=sha(reference_receipt),executable=str(reference_exe),executable_sha256=sha(reference_exe)),
      native_build=dict(executable=str(native_exe),sha256=native_hash,warnings=0,direct_imports=dlls),runs=results,
      expected_wire_bytes=len(expected),expected_wire_sha256=sha(run/'expected.bin'),snapshots_per_run=4,guarded_inputs=guards,
      editor_rebuilt=False,editor_dependencies_unchanged=543,
      verified=['fresh original x86 reference and owned native x64 builds; two runs each matched the independent 9967-byte oracle','native fullwidth derived owner is the actual published rules/root identity and owns the PREGAME descriptor','typed defaults, reset flags and double-add-then-float PREGAME deadline match reference bytes; serialization emits known fields and explicit canonical reserved bytes','real empty-schema dispatcher lookup refuses the map-time event without allocation or delivery; null pre-start proxy path and pending controls are represented','round-specific clock/control/schema/proxy rejection happens before inherited mutation; inherited voice/config/queue/history/cleanup checks remain active','x64 PE32+, asInvoker manifest, 8 MiB stack, only direct KERNEL32 import; no original runtime input; all protected sources and 543 editor dependency hashes unchanged'],
      limitations=['only the observed pre-start, zero-clock, default-controls, empty-schema, null-proxy constructor profile is verified','this does not execute the original final factory or CTF constructor, implement live event schemas/network behavior, or integrate the owner into the SFM editor'])
    out=run/'results.json';out.write_text(json.dumps(receipt,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(out),sha256=sha(out),native_executable=str(native_exe),native_sha256=native_hash,wire_sha256=receipt['expected_wire_sha256']),indent=2))

if __name__=='__main__':main(sys.argv[1])
