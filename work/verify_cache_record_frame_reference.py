"""Real original cache records/frame holds using legitimate authored payloads.

This is a reference extension, not an implementation of a model loader/cache.
All private original functions execute normally; client notifications retire
actual authored payload owners. No original bytes or proprietary assets here.
"""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP
from verify_model_cache_empty_lifecycle_reference import authenticate as authenticate_empty

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261201-model-cache-empty-reference-accepted/verify-1t3sdsro/results.json'
PIN='11cc44a3bf5f45f723038d88d676747b4e06c8ab97aa3dfb480740df964f5174'
EXPECTED=dict(records=3,states=14,frame_events=13,record_pool_returns=3,section_frees=7,client_notifications=2,ownership_transfers=1,original_code_intact=True)

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def oracle():
    # Separate logical specification derived from the authenticated full bodies,
    # not from observed process output. Record links are identity-normalized.
    result=bytearray();labels=[];sizes=[32,48,16]
    depths=[0,1,1,2,2,2,2,1,1,0,0,0,0,0]
    chains=[[],[1],[1],[2,1],[2,1],[2,1],[3,2,1],[3,2,1],[3,2,1],[],[],[],[],[]]
    holds=[[0,0,0],[1,0,0],[1,0,0],[1,1,0],[1,1,0],[1,1,1],[1,1,2],[1,1,2],[1,1,2],[0,0,1],[0,0,0],[0,0,0],[0,0,0],[0,0,0]]
    # FrameGet temporarily calls manager Lock before section Lock, so the
    # section's first-lock counter path (new count==1) is not taken. Outer End
    # does call section Unlock. Preserve this exact selected unsigned accounting
    # behavior in the evidence, without calling it correct general accounting.
    locked_bytes=[0,0,0,0,0,16,16,16,16,-64,-80,-80,-80,-80]
    locked_count=[0,0,0,0,0,1,1,1,1,-1,-2,-2,-2,-2]
    def put(*values):result.extend(struct.pack('<'+'I'*len(values),*[v&0xffffffff for v in values]))
    for phase in range(14):
        labels.append((len(result),f'phase{phase} header/backing/owner statistics'))
        alive=[int(phase<11),int(phase<12),int(phase<13)];count=sum(alive);size=sum(sizes[i]*alive[i] for i in range(3))
        notice_count=int(phase>=11)+int(phase>=13)
        put(phase,int(phase!=13),4 if phase!=13 else 3,size,count,locked_bytes[phase],locked_count[phase],count,notice_count,int(phase>=12))
        if phase!=13:
            labels.append((len(result),f'phase{phase} actual section statistics/tagged frame partition'))
            put(0 if phase<9 else 2 if phase==9 else 3,size,count,locked_bytes[phase],locked_count[phase])
            depth=depths[phase];put(0x60006 if phase==0 else 0x60005 if phase<9 else 0x70006)
            ids=list(range(4 if depth else 5,-1,-1));put(len(ids),*ids,int(depth!=0))
            if depth:put(depth,5,len(chains[phase]),*chains[phase])
        for i in range(3):
            labels.append((len(result),f'phase{phase} record{i+1} lifetime/handle/hold/all six frame links'))
            put(alive[i],alive[i])
            if alive[i]:
                links=[-1]*6
                if i+1 in chains[phase]:
                    at=chains[phase].index(i+1);links[5]=chains[phase][at+1] if at+1<len(chains[phase]) else 0
                put(sizes[i],0xb001+i,0x10001+i,holds[phase][i],*links)
        if notice_count:put(3,0xb001,32)
        if notice_count==2:put(2,0xb003,16)
    return bytes(result),labels

def authenticate(run):
    baseline=authenticate_empty(run)
    p,spans=verify_installed_ranges(GAME/'bin/datacache.dll',run/'record-frame-services.local.txt',[
      ('whole simple insertion wrapper',0x100011b0,0x100011d0),
      ('whole actual insertion',0x10002f30,0x10003039),
      ('whole authored record construction/allocation',0x100025a0,0x10002627),
      ('whole record allocation pool wrapper',0x10001650,0x100016b9),
      ('whole record release pool wrapper',0x100016c0,0x10001729),
      ('whole record fixed pool allocate',0x100183b0,0x100183fe),
      ('whole record fixed pool release',0x100182d0,0x100182e9),
      ('whole selected capacity check',0x100042a0,0x1000430b),
      ('whole selected actual flush control',0x100017c0,0x1000184a),
      ('whole actual section Lock',0x10001c50,0x10001cc6),
      ('whole actual section Unlock',0x10001cd0,0x10001d9f),
      ('whole actual frame record access',0x10001ff0,0x10002076),
      ('whole actual Remove',0x10003040,0x10003111),
      ('whole removal client notification contract',0x100012f0,0x100013fb),
      ('whole actual record destruction',0x10001900,0x10001924),
      ('whole actual section remove record',0x10002200,0x100022f1),
      ('whole actual section Flush',0x10003f90,0x10004097),
      ('whole genuine record handle validation/access',0x10016bf0,0x10016c5f),
      ('whole genuine record lock count query',0x100019a0,0x10001a02),
      ('whole genuine manager Lock',0x10017440,0x100174e8),
      ('whole genuine manager Lock with count',0x100174f0,0x100175aa),
      ('whole genuine manager Unlock',0x100175b0,0x1001766c),
      ('whole genuine manager remove',0x10017c10,0x10017cc5),
      ('whole genuine manager free-slot acquisition',0x10017e00,0x10017ecf),
      ('whole genuine manager handle installation',0x10017090,0x100170dc)])
    for offset,target in [(0x18,0x100011b0),(0x20,0x10003040),(0x28,0x10001c50),(0x2c,0x10001cd0),(0x40,0x10001ff0),(0x74,0x10002f30),(0x5c,0x10003f90)]:assert p.word(0x1002a434+offset)==target
    assert p.word(0x1002a3f8+16)==0x10001900
    return dict(empty_provenance=baseline,record_spans=spans)

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;protected=dict(json.loads(PRIOR.read_text())['guarded_inputs']);protected[str(PRIOR)]=PIN
    for path,digest in protected.items():assert sha(path)==digest,path
    for name in ('probe_cache_record_frame_reference.cpp','build_cache_record_frame_reference.cmd','verify_cache_record_frame_reference.py'):
        p=ROOT/'work'/name;protected[str(p)]=sha(p)
    evidence=authenticate(run);providers=run/'providers';providers.mkdir()
    for name in ('tier0.dll','vstdlib.dll','datacache.dll'):
        source=GAME/'bin'/name;shutil.copyfile(source,providers/name);protected[str(source)]=sha(source);protected[str(providers/name)]=sha(source)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_cache_record_frame_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (run/'build-console.local.txt').write_text(build.stdout+build.stderr);log=(run/'build.log').read_text() if (run/'build.log').exists() else ''
    assert build.returncode==0,(build.returncode,log);assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'cache_record_frame_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout
    (run/'imports.local.txt').write_text(imports);dlls=[x.lower() for x in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    expected,labels=oracle();(run/'expected.bin').write_bytes(expected);runs=[]
    for repeat in range(2):
        wire=run/f'states-{repeat}.bin';p=subprocess.run([str(exe),str(providers),str(wire)],cwd=run,capture_output=True,text=True,timeout=45,creationflags=0x08000000)
        (run/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.local.txt').write_text(p.stderr)
        assert p.returncode==0,(p.returncode,p.stdout,p.stderr,str(run));assert json.loads(p.stdout)==EXPECTED,p.stdout
        actual=wire.read_bytes();first=next((i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b),None)
        if actual!=expected:
            field=next((text for offset,text in reversed(labels) if first is not None and offset<=first),'length');raise AssertionError((len(actual),len(expected),first,field,str(run)))
        runs.append(dict(repeat=repeat,result=EXPECTED,wire_sha256=sha(wire)));print(f'PASS record/frame repeat{repeat}:14states,3real records,13real frame/unlock calls,exact pool/client ownership retirement',flush=True)
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    changed=[path for path,digest in protected.items() if sha(path)!=digest];assert not changed,changed
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_CACHE_RECORD_FRAME_LIFETIME_NATIVE_SERVICE_PENDING',verified_utc=datetime.now(timezone.utc).isoformat(),executable=str(exe),executable_sha256=digest,warnings=0,direct_imports=dlls,runs=runs,guarded_inputs=protected,static_evidence=evidence,expected_bytes=len(expected),expected_sha256=sha(run/'expected.bin'),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['normal private original provider lifecycle; genuine three model-owned sections preserved separately and whole172byte logical wire unchanged','genuine additional standard cache section with legitimate authored client/payloads,3real44byte pooled records,actual generation-tagged handles and exact live record identity','all14logical states compared with independently authored expectation, all six links/hold counts/payload guards/actual backing and section counters checked','nested/duplicate frame access adds only one frame hold per record; inner End performs no unlock; outer End calls original Unlock C/B/A; explicit C hold survives until final manual unlock','held removal returns2 preserving authored output sentinels, payloads and client history','actual removal A notifies reason3 and retires guarded payload; removal B returns payload/size without notification and test owner actually retires transferred payload','real section Flush/retirement notifies reason2 for remaining C; exact3pool record returns and6frame plus1section frees; actual destructor once, pool count0 and handles/section lookup invalid','actual original unsigned lock statistics wrap for frame-protected records in this declared profile; evidence retained, not relabeled as correct accounting','original executable code pages and guarded files unchanged, real Shutdown/Disconnect/unload; no original SFM launch or original writes'],
      limitations=['reference x86 only; no native cache implementation/editor integration or complete model-loading proof','authored generic client/section is legitimate test-owned payload infrastructure, not original model clients or fabricated model assets; all3original model sections remain empty','single actual main-thread id,6frame nodes,3records,unlimited capacity; no eviction pressure, concurrency, allocation-failure/veto callback or new insertion inside an active frame tested','original selected counters underflow after outer frame holds; native accounting policy and broader service semantics require deliberate review before integration','normal real provider record pool/heap; exact selected pool returns/owner frees and authored guards, not whole-process heap balance','normal full-world/startup order and started final/public rules callbacks remain unverified'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=digest,protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
