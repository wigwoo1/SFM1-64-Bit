"""Recheck frozen cache tests and correct their executable-hash metadata.

The frozen empty/record verifiers reuse `digest` in their final editor-dependency
loop. Their PE checks and runtime comparisons execute correctly, but the final
executable_sha256 field contains the last dependency digest. Preserve those
receipts verbatim and issue explicit corrected artifact evidence. Do not treat
the old field as an executable checksum or silently rewrite accepted history.
"""
import hashlib,json,re,subprocess,sys
from datetime import datetime,timezone
from pathlib import Path
from verify_composed_base_voice import verify_pe
from verify_cache_record_frame_reference import oracle,EXPECTED

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
EMPTY=TEST/'20261201-model-cache-empty-reference-accepted/verify-1t3sdsro/results.json'
EMPTY_PIN='11cc44a3bf5f45f723038d88d676747b4e06c8ab97aa3dfb480740df964f5174'
RECORD=TEST/'20261201-cache-record-frame-reference-attempt1/verify-qqkmwhxq/results.json'
RECORD_PIN='e8a5c27ec4ca39e794f130f5787177c546d28393af3a2093ae9cc19e9a036c82'

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def check(receipt,pin):
    assert sha(receipt)==pin
    r=json.loads(receipt.read_text());exe=Path(r['executable']).resolve();assert exe.is_relative_to(TEST.resolve()) and exe.exists()
    actual=verify_pe(exe,0x14c,0x10b);assert actual==sha(exe)
    for path,wanted in r['guarded_inputs'].items():assert sha(path)==wanted,path
    assert len(r['runs'])==2 and all(v['wire_sha256']==r['expected_sha256'] for v in r['runs'])
    for repeat in range(2):assert sha(receipt.parent/f'states-{repeat}.bin')==r['expected_sha256']
    return dict(receipt=str(receipt),receipt_sha256=pin,executable=str(exe),recorded_incorrect_executable_sha256=r['executable_sha256'],actual_executable_sha256=actual,actual_executable_bytes=exe.stat().st_size,reason='final dependency loop shadows executable digest; original receipt preserved',run_results_unchanged=True)

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    # Independently pin/revalidate both original accepted receipts before a fresh
    # record build. Check final artifact hashes again after running the test.
    corrections=[check(EMPTY,EMPTY_PIN),check(RECORD,RECORD_PIN)]
    p=subprocess.run([sys.executable,str(ROOT/'work/verify_cache_record_frame_reference.py'),str(directory)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (directory/'frozen-verifier-console.local.txt').write_text(p.stdout+p.stderr)
    assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    match=re.search(r'\{\s*"receipt"\s*:',p.stdout);assert match,p.stdout
    summary=json.loads(p.stdout[match.start():]);legacy=Path(summary['receipt']);assert legacy.resolve().is_relative_to(directory)
    r=json.loads(legacy.read_text());exe=Path(r['executable']);actual=verify_pe(exe,0x14c,0x10b)
    expected,_=oracle();assert hashlib.sha256(expected).hexdigest()==r['expected_sha256']
    for repeat in range(2):
        assert (legacy.parent/f'states-{repeat}.bin').read_bytes()==expected
        assert json.loads((legacy.parent/f'run-{repeat}.stdout.local.txt').read_text())==EXPECTED
    for path,wanted in r['guarded_inputs'].items():assert sha(path)==wanted,path
    for item in corrections:assert sha(item['executable'])==item['actual_executable_sha256']
    assert sha(exe)==actual
    protected=dict(r['guarded_inputs'])
    for path in (Path(__file__).resolve(),EMPTY,RECORD,legacy):protected[str(path)]=sha(path)
    original_recorded=r['executable_sha256'];r['executable_sha256']=actual
    r['artifact_metadata_correction']=dict(original_receipt=str(legacy),original_receipt_sha256=sha(legacy),original_incorrect_executable_sha256=original_recorded,reason='independent final PE/SHA256 check after dependency validation; frozen verifier metadata shadowing corrected here only')
    r['guarded_inputs']=protected;r['verified_utc']=datetime.now(timezone.utc).isoformat();r['historical_artifact_corrections']=corrections
    receipt=legacy.parent/'checked-results.json';receipt.write_text(json.dumps(r,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=actual,expected_sha256=r['expected_sha256'],expected_bytes=r['expected_bytes'],protected=len(protected),historical_corrections=corrections),indent=2))

if __name__=='__main__':main(sys.argv[1])
