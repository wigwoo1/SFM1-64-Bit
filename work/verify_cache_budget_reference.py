"""Actual occupied cache limit/eviction reference; independent native policy pending."""
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from verify_sliding_door_spawn import verify_installed_ranges
from verify_cache_record_frame_reference import authenticate as authenticate_records
from verify_composed_base_voice import verify_pe
from audit_world_precache_dependencies import transfer
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261202-map-memory3/verify-lr40d6fc/results.json'
PIN='58c8da4fcaefe3555f462662948544e910881a152274c96e32249b74a06f380f'
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def oracle():
    out=bytearray();callbacks=bytearray();sizes=[32,48,16]
    eligible=[1,2,3];held=[];free=[];holds=[0,0,0];alive=[True]*3;generation=[1]*3
    limit=32*1024*1024;change=0;notices=[]
    def put(*values):out.extend(struct.pack('<'+'I'*len(values),*values))
    def snapshot(phase):
        used=sum(n for n,a in zip(sizes,alive) if a);count=sum(alive);locked=sum(sizes[i] for i in range(3) if alive[i] and holds[i]);locked_items=sum(alive[i] and holds[i]>0 for i in range(3))
        put(phase,limit,used,used,count,locked,locked_items,change,used,count,locked,locked_items,count,len(notices))
        for values in (eligible,held,free):put(len(values),*values)
        for i in range(3):put(int(alive[i]),int(alive[i]),generation[i],holds[i])
        for row in notices:put(*row)
    def lock(identity):
        i=identity-1
        if holds[i]==0:eligible.remove(identity);held.append(identity)
        holds[i]+=1
    def unlock(identity,phase):
        nonlocal change
        i=identity-1;holds[i]-=1
        if holds[i]==0:held.remove(identity);eligible.append(identity);change+=1;trim(phase)
    def trim(phase):
        used=sum(n for n,a in zip(sizes,alive) if a)
        while used>limit and eligible:
            identity=eligible.pop(0);i=identity-1;prior_count=sum(alive);prior_bytes=used
            used-=sizes[i];generation[i]+=1;free.append(identity)
            locked=sum(sizes[j] for j in range(3) if alive[j] and holds[j]);locked_items=sum(alive[j] and holds[j]>0 for j in range(3))
            callbacks.extend(struct.pack('<13I',phase,1,0xb001+i,sizes[i],limit,used,prior_bytes,prior_count,locked,locked_items,prior_count,2,len(notices)))
            alive[i]=False;notices.append((1,0xb001+i,sizes[i]))
    def enforce(phase,value):
        nonlocal limit
        limit=value;trim(phase);snapshot(phase)
    snapshot(0);lock(1);snapshot(1);unlock(1,2);snapshot(2);lock(3);snapshot(3);lock(3);snapshot(4)
    enforce(5,64);enforce(6,16);enforce(7,0);unlock(3,8);snapshot(8);enforce(9,0);unlock(3,10);snapshot(10);enforce(11,16);enforce(12,0);enforce(13,0)
    assert notices==[(1,0xb002,48),(1,0xb001,32),(1,0xb003,16)] and not any(alive)
    return bytes(out),bytes(callbacks)

def authenticate(run):
    previous=authenticate_records(run)
    image,spans=verify_installed_ranges(GAME/'bin/datacache.dll',run/'whole-cache-budget-services.local.txt',[
      ('whole public cache size setter',0x10001420,0x1000143e),('whole manager limit store',0x10016a70,0x10016a7d),
      ('whole manager enforcement entry',0x10018260,0x10018268),('whole manager enforcement loop',0x10017ed0,0x10017f53),
      ('whole slot retirement before consuming client',0x100177a0,0x10017836),
      ('whole actual manager lock receiver',0x100014e0,0x10001516),('whole actual manager unlock receiver',0x10001550,0x10001567),
      ('whole record destroy client dispatch',0x10001900,0x10001924),('whole actual record size getter',0x10001930,0x1000193d),
      ('whole list removal',0x100170e0,0x10017198),('whole list append',0x100171a0,0x10017258),
      ('whole public explicit hold',0x10001c50,0x10001cc6),('whole public explicit unlock',0x10001cd0,0x10001d9f),
      ('whole real default capacity control initializer',0x10028970,0x100289b7)])
    assert image.word(0x1002a5bc+0x20)==0x10001420
    assert image.word(0x1002a434+0x14)==0x100042a0 and image.string(0x1002a7f4)=='datacachesize' and image.string(0x1002a804)=='32'
    assert [image.word(0x1002a3f8+o) for o in (0,8,16,20)]==[0x100014e0,0x10001550,0x10001900,0x10001930]
    for at,target in [(0x1000142d,0x10016a70),(0x10001434,0x10018260),(0x10018262,0x10017ed0),
      (0x10017f17,0x100170e0),(0x10017f1f,0x100177a0),(0x10017825,0x100171a0),(0x10001911,0x100012f0),(0x10001917,0x100016c0),
      (0x10004300,0x10017ed0),(0x10003d4a,0x10016a70),(0x10003d54,0x10018260)]:transfer(image,at,target)
    return dict(previous_record_lifecycle=previous,budget_spans=spans)

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for entry in prior['builds'].values():protected[entry['executable']]=entry['sha256']
    for path,digest in protected.items():assert sha(path)==digest,path
    def visit(path):
        path=Path(path).resolve();name=str(path)
        if name in protected:return
        protected[name]=sha(path)
        if path.suffix in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/inc)
        if path.suffix=='.py':
            for module in re.findall(r'^from (\w+) import ',path.read_text(),re.M):
                sibling=path.parent/(module+'.py')
                if sibling.exists():visit(sibling)
    for name in ('probe_cache_budget_reference.cpp','build_cache_budget_reference.cmd','verify_cache_budget_reference.py'):visit(ROOT/'work'/name)
    evidence=authenticate(run);providers=run/'providers';providers.mkdir()
    for name in ('tier0.dll','vstdlib.dll','datacache.dll'):
        source=GAME/'bin'/name;target=providers/name;shutil.copyfile(source,target);protected[str(source)]=sha(source);protected[str(target)]=sha(source)
    expected,callback_expected=oracle();(run/'independent-expected.bin').write_bytes(expected);(run/'independent-callbacks.bin').write_bytes(callback_expected)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_cache_budget_reference.cmd'),str(run)],cwd=ROOT,capture_output=True,text=True,timeout=240);(run/'build-console.local.txt').write_text(build.stdout+build.stderr)
    log=(run/'build.log').read_text() if (run/'build.log').exists() else '';assert build.returncode==0,(build.returncode,log);assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=run/'cache_budget_reference_x86.exe';executable_digest=verify_pe(exe,0x14c,0x10b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(run/'imports.local.txt').write_text(imports)
    dlls=[name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    runs=[]
    for repeat in range(2):
        wire=run/f'states-{repeat}.bin';p=subprocess.run([str(exe),str(providers),str(wire)],cwd=run,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        (run/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(run/f'run-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr,str(run))
        report=json.loads(p.stdout);assert report==dict(passed=True,records=3,states=14,evictions=3,callback_states=3,pool_returns=3,model_sections_unchanged=True),report
        for path,wanted in [(wire,expected),(Path(str(wire)+'.callbacks.bin'),callback_expected)]:
            actual=path.read_bytes()
            if actual!=wanted:raise AssertionError(('independent cache-budget oracle mismatch',str(path),len(actual),len(wanted),next((i for i,(a,b) in enumerate(zip(actual,wanted)) if a!=b),None)))
        runs.append(dict(repeat=repeat,result=report,states_sha256=sha(wire),callbacks_sha256=sha(str(wire)+'.callbacks.bin')));print(f'PASS original budget repeat{repeat}:occupied/touched/held eviction,14states,3actual consuming callbacks/storage returns',flush=True)
    for path,digest in protected.items():assert sha(path)==digest,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest,path
    assert sha(exe)==executable_digest
    result=dict(status='VERIFIED_BOUNDED_ORIGINAL_OCCUPIED_CACHE_BUDGET_NATIVE_PENDING',verified_utc=datetime.now(timezone.utc).isoformat(),executable=str(exe),executable_sha256=executable_digest,warnings=0,direct_imports=dlls,runs=runs,guarded_inputs=protected,evidence=evidence,expected=dict(states=dict(bytes=len(expected),sha256=hashlib.sha256(expected).hexdigest()),callbacks=dict(bytes=len(callback_expected),sha256=hashlib.sha256(callback_expected).hexdigest())),editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['normally initialized private actual tier0/vstdlib/datacache providers,real VDataCache003/MDLCache004/console Connect/Init,actual authored section and3genuine record allocations with distinct caller-owned payloads;real datacachesize default32 and Connect-derived32MiB limit','complete public size setter and real consuming manager loop execute intact with live records;explicit lock/final unlock changes actual eligibility order,nested holds retained,size shrink evicts2then1 and actual final public unlock automatically evicts3;reason1 notifications and exact pool returns','all14states match independent Python prediction for real manager capacity/used bytes,legacy backing/section statistics,slot generations/holds/live payloads,complete eligible/held/free lists and notification history','3actual callback-boundary snapshots independently match;manager handle invalidation/generation increment/free-list insertion and used-byte decrement precede callback,while original record/payload/pool and legacy stats remain live until successful client return;pool free follows callback','all authored payload bytes/redzones and retirement poison checked,3actual model-owned empty sections unchanged,full section/provider cleanup and original executable sections unchanged','fresh strict x86 zero warnings,PE32/asInvoker/8MiB/directKERNEL32only,two complete runs;protected source/original/provider/artifact hashes and543editor dependencies unchanged'],
      limitations=['original occupied size-enforcement reference only;native budget policy and editor integration remain unimplemented','one serialized authored section,3fixed records,successful noexcept retirement clients;insertion under constrained capacity,client refusal/reentrancy/concurrency/other policies,overflow/arbitrary input behavior not established','actual normal provider empty model sections are present;no model loading/material/physics providers or assets used;this is not whole-world loading or production cache initialization','existing native unlimited-capacity class remove order is insufficient for observed pre-callback slot invalidation and reason1 retirement;do not hide it with a shadow scalar or mapped removal reason alone','whole engine map-memory/cache setup101E5170/101E5150,total-memory input lifetime,edict allocation/free,full entity destruction/world/editor workflow remain incomplete;prior original/native OS memory gate remains separately verified'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),executable=str(exe),executable_sha256=executable_digest,guarded=len(protected),native_policy='NOT IMPLEMENTED'),indent=2))

if __name__=='__main__':main(sys.argv[1])
