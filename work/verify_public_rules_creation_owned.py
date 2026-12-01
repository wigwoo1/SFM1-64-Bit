"""Fresh original x86/native x64 public-creation comparison, private D outputs."""
import hashlib,json,re,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from public_rules_creation_owned_test_adaptation import probe_source,build_source
from verify_public_rules_creation_reference import publication_oracle,oracle,service_oracle,team_oracle,compare
from verify_composed_base_voice import verify_pe
from audit_source_inline_numbering import DUMP

ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
REFERENCES=(
 (TEST/'20261201-public-rules-creation-accepted/verify-kjixosgy/results.json','e826dca13ee76c7c9ebf38c06dee004cc5ffa1186ad8c5a9d816032726136ce7'),
 (TEST/'20261201-native-unified-final-rules/verify-2r8nmi1e/results.json','13eb0b48e636c96858c63b918b0fac6e37c9fcd32ee564db1dd8268e88851b5b'))

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def source_guards():
    protected={}
    for receipt,pin in REFERENCES:
        assert sha(receipt)==pin;protected[str(receipt)]=pin
        for path,digest in json.loads(receipt.read_text())['guarded_inputs'].items():
            assert sha(path)==digest,path
            if path in protected:assert protected[path]==digest,path
            protected[path]=digest
    def capture(path):
        path=Path(path).resolve()
        if str(path) in protected:return
        protected[str(path)]=sha(path)
        text=path.read_text()
        if path.suffix in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',text,re.M):capture(path.parent/inc)
        if path.suffix=='.py':
            for module in re.findall(r'^from (\w+) import ',text,re.M):
                sibling=path.parent/(module+'.py')
                if sibling.exists():capture(sibling)
    for name in ('source_rules_creation_table_candidate.h','source_public_rules_creation_candidate.h','public_rules_creation_owned_test_fixture.h','public_rules_creation_owned_test_adaptation.py','probe_public_rules_creation_owned.cpp','build_public_rules_creation_owned.cmd','verify_public_rules_creation_owned.py'):capture(ROOT/'work'/name)
    assert (ROOT/'work/probe_public_rules_creation_owned.cpp').read_text()==probe_source()
    assert (ROOT/'work/build_public_rules_creation_owned.cmd').read_text()==build_source()
    promoted='// TEST ONLY promoted accepted native team support; original functions unchanged.\n'+(ROOT/'work/probe_team_manager_defaults.cpp').read_text().split('int main(',1)[0]
    assert (ROOT/'work/unified_final_owned_team_test_fixture.h').read_text()==promoted
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,digest in deps.items():assert sha(ROOT/path)==digest;protected[str(ROOT/path)]=digest
    return protected

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True)
    protected=source_guards()
    reference=run/'reference-gate';reference.mkdir()
    p=subprocess.run([sys.executable,str(ROOT/'work/verify_public_rules_creation_reference.py'),str(reference)],cwd=ROOT,capture_output=True,text=True,timeout=1200)
    (run/'reference.stdout.local.txt').write_text(p.stdout);(run/'reference.stderr.local.txt').write_text(p.stderr)
    assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
    found=re.search(r'"receipt":\s*"([^"]+)"',p.stdout);assert found,p.stdout
    reference_receipt=Path(found.group(1));ref=json.loads(reference_receipt.read_text())
    assert sha(ref['executable'])==ref['executable_sha256'] and ref['warnings']==0 and len(ref['runs'])==2
    primary,primary_labels=oracle();services=service_oracle();publication,publication_labels=publication_oracle()
    whole,_=team_oracle();mark=lambda profile:struct.pack('<5I',0,0,profile,0,0xe102)
    a=whole.find(mark(1));b=whole.find(mark(2));assert a>0 and b>a and whole.count(mark(1))==whole.count(mark(2))==1;teams=whole[a:b]
    streams=[('primary',primary,'360f72f9117412d820fb46bdb98b116274ab0e29cf84fddd9d66de3bfe904102'),
             ('services',services,'92c76d772b52b8f1da6fa213e77015b733c58dac18ec9564a619c362fbc08ce3'),
             ('teams',teams,'2cfb901698ae02af913298b405c4442b1cf08061065a6e3e6c3625ec0f97e466'),
             ('publication',publication,'265aa94adf54641b3a12c849f949ff82039923045fccdc89df98dbf59aec23c4')]
    for name,data,digest in streams:
        assert hashlib.sha256(data).hexdigest()==digest;(run/f'expected-{name}.bin').write_bytes(data)
    owned=run/'owned';owned.mkdir()
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_public_rules_creation_owned.cmd'),str(owned)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (owned/'build-console.local.txt').write_text(build.stdout+build.stderr)
    log=(owned/'build.log').read_text() if (owned/'build.log').exists() else ''
    assert build.returncode==0,(build.returncode,log,build.stdout,build.stderr)
    assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=owned/'public_rules_creation_owned_x64.exe';digest=verify_pe(exe,0x8664,0x20b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout
    (owned/'imports.local.txt').write_text(imports)
    dlls=[name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    data=exe.read_bytes().lower();assert all(name not in data for name in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll',b'filesystem_stdio.dll'))
    runs=[]
    for repeat in range(2):
        wire=owned/f'states-{repeat}.bin'
        p=subprocess.run([str(exe),'-','-',str(reference_receipt.parent/'files'),str(wire)],cwd=owned,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        (owned/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(owned/f'run-{repeat}.stderr.local.txt').write_text(p.stderr)
        assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
        report=json.loads(p.stdout);owner_size=report.pop('native_owner_bytes');table_size=report.pop('native_table_bytes');assert owner_size>0 and table_size>0
        assert report==dict(passed=True,reference_owner_wire_bytes=2316,teams=4,subscriptions=5,commands_dispatched=4,config_opens=3,recorder_calls=7,unsupported_rejections=10,public_rejections=16,table_rejections=13,factory_calls=1,post_create_calls=1),report
        compare(wire,primary,primary_labels);compare(str(wire)+'.services.bin',services);compare(str(wire)+'.teams.bin',teams);compare(str(wire)+'.publication.bin',publication,publication_labels)
        outputs={name:sha(str(wire)+ext) for name,ext in (('primary',''),('services','.services.bin'),('teams','.teams.bin'),('publication','.publication.bin'))}
        runs.append(dict(repeat=repeat,result=report,native_owner_bytes=owner_size,native_table_bytes=table_size,outputs=outputs))
        print(f'PASS native x64 repeat{repeat}: all4independent streams,actual native registry/table/factory/post-create,29newrefusals,balanced lifetime',flush=True)
    changed=[path for path,digest in protected.items() if sha(path)!=digest];assert not changed,changed
    result=dict(status='VERIFIED_BOUNDED_NATIVE64_PUBLIC_RULES_CREATION_PROFILE',verified_utc=datetime.now(timezone.utc).isoformat(),
        reference=dict(receipt=str(reference_receipt),sha256=sha(reference_receipt),executable=ref['executable'],executable_sha256=ref['executable_sha256']),
        native=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls),runs=runs,guarded_inputs=protected,
        editor_dependencies_unchanged=543,editor_rebuilt=False,streams={name:dict(bytes=len(data),sha256=expected_hash) for name,data,expected_hash in streams},
        verified=['fresh original public-path x86 and independent native x64 builds,zero warnings,two runs each match4separate authored streams',
          'native rules-specific borrowed registry actually installs and finds static CTFGameRules factory by ASCII case-insensitive lookup; separate from entity registry ownership',
          'native public entry invokes the frozen actual derived final factory,checks fullwidth publication,copies original query spelling plus NUL into typed owning table and performs authenticated known empty final post-create behavior',
          'typed table service owns copied name/key/user data and actual guarded native table object; identical payload keeps storage,changed payload retires old storage,source mutation cannot change copied data',
          'all prior final/root/control/config/event/team/voice behavior and independent primary/service/team streams retained;5phasepublication stream also exact',
          'registry/node/staticname/factory/query/table/name/dictionary/payload/root/currentRules/listener identities retain native pointer width above4GiB in probe',
          '13table admission refusals and16public/registry/service refusals preserve owners/files/queue/history/publication;previous10final-profile refusals remain intact',
          'rules retired before separate table service;new guarded table allocations and existing voice/team/event owners balance;redzones/unused voice-event slots/retired poison checked',
          'PE32+,asInvoker,8MiB,directKERNEL32only;native runs with original-runtime arguments both dash and no original DLL names or imports;all protected sources and543editor dependencies unchanged'],
        limitations=['fresh pre-start one-table/capacity1/server-side/tick0/flags0/CTFquery/domain and accepted finalclock0/free-edict1/authored-map-files/default-controls/5schemas profile only',
          'native table stores logical single-entry key/data;not original C++ABI,dictionary tree/CRC/path lookup/network encoding/client/baseline implementation',
          'known final post-create no-op justified by actual installed RET;no arbitrary callback behavior is implemented or claimed',
          'unknown names,replacement,restart,premature retirement and other unsupported domains deliberately reject;this is not proof of original fatal/error or allocation-failure semantics',
          'native copied-buffer allocation uses independent safe ownership mechanics;failure/concurrency/general engine startup not reference-verified;external memory/publication services must outlive owners',
          'original table64byte padding/reserved allocation-poison bits are canonical wire-only values;native object padding/vtables/sizeof are not equated with original64byte layout',
          'existing engine-record/raw team-storage host boundaries persist;actual C++team/entity destructors/live players/full world/editor startup and full SFM workflow remain unverified'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),native_executable=str(exe),native_sha256=digest,protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
