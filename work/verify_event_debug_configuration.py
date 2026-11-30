"""Genuine pending event-debug ConVar default lifetime; no fake parent."""
import argparse,json,re,struct,subprocess,tempfile
from pathlib import Path
from audit_event_definition_loader import sha
from verify_sliding_door_spawn import verify_installed_ranges
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-event-schema-int32/verify-bor73pkf/results.json'
PIN='d8a5b0be01d924762975f16859cf51b5c6224deb91830fb20d3130dda94a0827'
ENGINE=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin/engine.dll')

def closure():
    out={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in out:return
        out[n]=sha(p);s=p.read_text()
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',s,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for m in re.findall(r'^from (\w+) import ',s,re.M):
                if (ROOT/(m+'.py')).is_file():visit(ROOT/(m+'.py'))
    for n in ('verify_event_debug_configuration.py','probe_event_debug_configuration.cpp','build_event_debug_configuration.cmd'):visit(ROOT/n)
    return out

def expected():
    output=b''
    for step,phases in enumerate([(0,0),(1,0),(1,1),(1,2),(2,2)]):
        output+=struct.pack('<II',step,0 if step==0 else 1 if step==1 else 2)
        for i,phase in enumerate(phases):
            a=bytearray(88)
            if phase:
                for at,value in {0:phase,4:1 if i else 0,12:0xe101+i,16:0xe201+i,24:0xe301,28:i+1,32:0xe401,36:0xe501+i if phase==1 else 0,40:2}.items():struct.pack_into('<I',a,at,value)
            output+=a
    return output

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-debug-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    def retain(rp,pin):
        assert sha(rp)==pin;guards[str(rp)]=pin;r=json.loads(Path(rp).read_text())
        for n,h in r['source_sha256'].items():guards[str(ROOT/n)]=h
        for b in r['builds'].values():guards[b['executable']]=b['sha256']
        for v in r['runs']:
            guards[v['output']]=v['sha256']
            for k,h in [('state_output','state_sha256'),('observation_output','observation_sha256'),('record_output','record_sha256')]:
                if k in v:guards[v[k]]=v[h]
        for k in ('input','expected'):
            if k in r:guards[r[k]]=r[k+'_sha256']
        for p,h in r.get('reference_provider_copies',{}).items():guards[p]=h
    retain(PRIOR,PIN);retain(prior['string_regression']['receipt'],prior['string_regression']['sha256'])
    assert all(sha(p)==h for p,h in guards.items())
    im,evidence=verify_installed_ranges(ENGINE,run/'reference.local.txt',[
        ('whole net_showevents initializer',0x1030d450,0x1030d477),('whole net_showeventlisteners initializer',0x1030d480,0x1030d4a7),
        ('whole net_showevents registered destructor',0x10317500,0x1031750a),('whole net_showeventlisteners registered destructor',0x10317510,0x1031751a),
        ('whole four-argument ConVar constructor',0x1024fce0,0x1024fd4a),('whole ConVar Create',0x1024f990,0x1024fb04),('whole ConVar destructor',0x1024f880,0x1024f8b7),
        ('whole callback-vector storage purge',0x10002120,0x10002181),('whole color parse',0x1024e9a0,0x1024ea65),
        ('whole sscanf wrapper',0x102e1194,0x102e11b6),('whole borrowed sscanf stream',0x102e1126,0x102e1194),('whole scanf worker',0x102f1cbb,0x102f2cbf),
        ('whole default locale scope',0x102df0e2,0x102df169),('whole scanf normalized character',0x102f1c5b,0x102f1c7b),('whole scanf next character',0x102f1c7b,0x102f1c91),('whole scanf skip whitespace',0x102f1c91,0x102f1cbb),
        ('whole EOF reader including string-buffer exit',0x102ef96d,0x102efa8f),('whole upper-case predicate',0x102e0901,0x102e092f),('whole lower-case predicate',0x102e0985,0x102e09b5),('whole whitespace predicate',0x102e0a06,0x102e0a34),
        ('whole unget character',0x102e61a0,0x102e6283),('whole original strlen',0x102f1bd0,0x102f1c5b),('whole atof wrapper',0x102df214,0x102df227),('whole atof locale wrapper',0x102df169,0x102df214),
        ('whole zero-decimal conversion wrapper',0x102eecb6,0x102eed5d),
        ('whole listener add-by-name',0x10174ed0,0x10174f8a),('whole listener registration worker',0x10174380,0x10174563),('whole listener removal',0x10173ee0,0x10174037)])
    assert im.word(0x1031b450)==0x1030d450 and im.word(0x1031b454)==0x1030d480
    strings={hex(a):im.string(a) for a in (0x10355610,0x10355620,0x10355654,0x1035566c,0x1031ebfc,0x10328148)}
    assert list(strings.values())==['net_showevents','Dump game events to console (1=client only, 2=all).','net_showeventlisteners','Show listening addition/removals','0','%i %i %i %i']
    # Complete caller/worker recheck demonstrates the real next precondition;
    # do not infer bool success from a private descriptor/tree index result.
    byname={s['name']:s for s in evidence};worker=[x['instruction'] for x in byname['whole listener registration worker']['instructions']]
    assert 'mov         edx,dword ptr ds:[1064438Ch]' in worker and 'cmp         dword ptr [edx+30h],0' in worker
    raw_return=['mov         eax,dword ptr [ebp+0Ch]','mov         eax,dword ptr [eax+4]']
    assert any(worker[i:i+2]==raw_return for i in range(len(worker)-1)) and worker[-1]=='ret         0Ch'
    assert 'or          eax,0FFFFFFFFh' in worker
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    p=subprocess.run(['cmd','/c',str(ROOT/'build_event_debug_configuration.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build: '+str(run)
    builds={};runs=[];want=expected();(run/'expected.bin').write_bytes(want)
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('event_debug_configuration_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        imports=subprocess.run([DUMP,'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;modules=re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I);assert [s.lower() for s in modules]==['kernel32.dll'],modules
        if arch=='x64':assert b'tier0.dll' not in b.lower() and b'vstdlib.dll' not in b.lower()
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=modules)
        for repeat in (1,2):
            dest=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(ENGINE) if arch=='x86' else '-',str(dest)],capture_output=True,text=True,timeout=45);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(snapshots=5,passed=True) and dest.read_bytes()==want,('independent full debug states',arch,repeat)
            runs.append(dict(architecture=arch,repeat=repeat,output=str(dest),sha256=sha(dest)));print('PASS '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    receipt=dict(status='VERIFIED GENUINE PENDING EVENT DEBUG CONVAR DEFAULT LIFETIME',source_sha256=frozen,guards=guards,verified_spans=evidence,strings=strings,builds=builds,runs=runs,expected=str(run/'expected.bin'),expected_sha256=sha(run/'expected.bin'),snapshots_per_run=5,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual registered initializers for net_showevents/net_showeventlisteners call complete constructor/Create,color sscanf and numeric atof before genuine cached values. Actual registered reverse destructors retire both copied strings. Atexit is the only replaced service;hardware observations resume actual scanf/color-return/atof code,checking2real calls each and actual scanf result1. Complete32byte input stream pointer/base/count1/flags49/defaultlocale predicted. No fake zero ConVar parent or constructor state injection.',
        'Five snapshots check all88bytes of each original object,including real self-parent,name/help/default pointer identities,owned string allocation/exact2byte NUL content,float/intzero,flags/padding/empty callback storage,primary/secondary vtable stages and pending list order. Exactly2real strings allocated/freed beside genuine CRT record,retained redzones/retired poison and full532byte CRT record unchanged per constructor. Whole final engine image allows only accepted exact CRT state plus independently predicted176object bytes and pending-head word. Code RX/intact.',
        'This is the genuine pending/unregistered default0 stage:registration global remains original0;no public CVar subsystem hookup/aliases/setters/callbacks/debug-enabled logging or whole module startup. Pending-list head remains address of a retired static BSS object after reverse global destruction;memory persists but object lifetime has ended,do not invoke it. Owned64 retains typed configuration metadata/parent/list identities,parses real zero text with std::from_chars and retires text;not a full ConVar ABI or original allocator implementation. Standard string internals lack custom redzones.',
        'Fresh x86/x64 two runs each and independent full canonical states;guarded owned manager/parent addresses above4GiB. No original provider DLL loading is needed for this CRT/default scope;both executables directly import KERNEL32 only,owned accepts no original paths. Actual constructor numeric default0 only,default locale/successful allocations/no file I/O/error branches/concurrency. Other defaults/colors/registration and failures unverified.',
        'Original add-by-name/registration/removal complete code reauthenticated:successful worker reads real net_showeventlisteners parent1064438C then cached integer+30. Its raw return path loads descriptor+4;positive runtime must verify raw IDs and memberships,not assume bool success. No positive/missing/duplicate/remove listener runtime executed in this prerequisite gate. Actual event file/ConVar registration,subscriptions/dispatch,whole rules/world/editor workflow remain incomplete.543editor dependencies unchanged,no editor rebuild/original writes,SFM/GUI/control or publication.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
