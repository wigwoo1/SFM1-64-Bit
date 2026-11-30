"""Actual percent-d/GetString mutation against typed64 and independent values."""
import argparse,copy,hashlib,json,random,re,shutil,struct,subprocess,tempfile
from pathlib import Path
from audit_event_definition_loader import sha
from verify_sliding_door_spawn import verify_installed_ranges
from verify_engine_keyvalues_buffer import block,node,render,string,verify_states
from verify_event_schema_registration import wire
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-event-schema-registration/verify-5hvj0go3/results.json'
PIN='0f50f6348b69db763ccf8600e4058b0d40f5c6a261e8fbb575985c642f79f6cf'
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')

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
    for n in ('verify_keyvalues_int32_string.py','probe_keyvalues_int32_string.cpp','build_keyvalues_int32_string.cmd'):visit(ROOT/n)
    return out

def number(key,value,literal=None):return node(key,str(value) if literal is None else literal,2,value&0xffffffff)
def query(path,target,flags=0,bits=0,fallback='fallback'):
    return dict(key=path,target=target,flags=flags,bits=bits&0xffffffff,fallback=fallback)

def scenarios():
    rows=[]
    base=block('Document',block('Case',number('Zero',0),number('Min',-2147483648),number('Max',2147483647),number('Negative',-123456789),number('Leading',17,'00017'),number('NegZero',0,'-0')),
               number('Duplicate',17),number('Duplicate',99),node('Text','existing string'),number('literal/slash',34),block('literal',number('slash',-34)),block('Empty'),node('empty text',''),node('long text','z'*4096))
    queries=[query('missing',None),query('Empty',(6,)),query('',(),flags=1|2),query('case/zErO',(0,0)),query('CASE/MIN',(0,1)),query('Case/Max',(0,2)),query('case/negative',(0,3)),query('case/leading',(0,4)),query('case/negzero',(0,5)),query('duplicate',(1,)),query('Text',(3,)),query('literal/slash',(5,0)),query('empty text',(7,)),query('long text',(8,)),query('CASE/MIN',(0,1)),query('duplicate',(1,),flags=4,bits=-2147483648),query('duplicate',(1,)),query('Text',(3,),flags=4,bits=0),query('Text',(3,),flags=4,bits=2147483647),query('Text',(3,),flags=4,bits=-1),query('missing',None,flags=2),query('',(),flags=4|1,bits=-2147483648),query('',(),flags=1),query('Case/Zero',(0,0)),query('',(),flags=4,bits=17),query('Case/Min',(0,1),flags=4,bits=1234)]
    rows.append(dict(name='boundary path identity payload replacement root with children',roots=[base],source=render(base),queries=queries,error=0))
    rng=random.Random(20261129)
    for group in range(12):
        values=[rng.randrange(-2147483648,2147483648) for _ in range(16)]
        values[:4]=[0,-1,-2147483648,2147483647]
        root=block('Numbers'+str(group),*[number('Value'+str(j),v) for j,v in enumerate(values)])
        qs=[query('vALue'+str(j),(j,)) for j in range(16)]
        qs.extend(query('VALUE'+str(j),(j,),flags=4,bits=rng.randrange(-2147483648,2147483648)) for j in range(16))
        rows.append(dict(name='generated-int32-'+str(group),roots=[root],source=render(root),queries=qs,error=0))
    return rows

def oracle(rows):
    output=struct.pack('<I',len(rows));calls=digits=queries=0
    for row in rows:
        root=copy.deepcopy(row['roots'][0]);output+=struct.pack('<I',len(row['queries']))
        for q in row['queries']:
            queries+=1;target=root if q['target'] is not None else None
            if target is not None:
                for index in q['target']:target=target['children'][index]
            if q['flags']&4:
                assert target is not None;target['kind']=2;target['bits']=q['bits'];target['value']=q['bits']
            old=target['kind'] if target is not None else 0
            owned=target is not None and old!=0
            if owned:
                if old==2:
                    bits=target.get('bits',target['value']);value=bits if bits<0x80000000 else bits-0x100000000
                    text=str(value);target.update(kind=1,value=text,bits=bits);calls+=1;digits+=len(text.lstrip('-'))
                else:assert old==1;text=target['value']
                present=1
            else:text='' if q['flags']&2 else q['fallback'];present=not(q['flags']&2)
            output+=struct.pack('<III',old,owned,present)+string(text)+wire(root)
    return output+struct.pack('<I',calls),dict(queries=queries,conversions=calls,decimal_digit_divisions=digits)

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    for r in prior['runs']:
        guards[r['output']]=r['sha256']
        for key,hash_key in [('state_output','state_sha256'),('record_output','record_sha256')]:
            if key in r:guards[r[key]]=r[hash_key]
    for key in ('input','expected'):
        if key in prior:guards[prior[key]]=prior[key+'_sha256']
    for p,h in prior.get('reference_provider_copies',{}).items():guards[p]=h
    assert all(sha(p)==h for p,h in guards.items())
    im,evidence=verify_installed_ranges(GAME/'bin/engine.dll',run/'reference.local.txt',[
        ('whole GetString',0x102544f0,0x1025471e),('whole fixed-size format wrapper',0x10250800,0x1025082c),
        ('whole vsnprintf',0x102e1919,0x102e1936),('whole locale vsnprintf',0x102e186d,0x102e1919),('whole output formatter',0x102eacc2,0x102eb8a9),
        ('whole default locale scope',0x102df0e2,0x102df169),('whole unsigned digit quotient remainder',0x102f8880,0x102f8915),
        ('whole single-byte stream output',0x102eac2d,0x102eac60),('whole byte sequence output',0x102eac60,0x102eacc2)])
    assert im.string(0x10321ee0)=='%d' and im.string(0x10324a04)=='%f' and im.string(0x10353efc)=='%lld'
    getstring=[im.word(0x10254720+i*4) for i in range(7)];assert getstring==[0x102546f2,0x102545bf,0x10254532,0x102545bf,0x102546c7,0x10254708,0x10254640]
    format_switch=[im.word(0x102eb8aa+i*4) for i in range(8)];assert format_switch==[0x102eb044,0x102eae43,0x102eae73,0x102eaed1,0x102eaf1d,0x102eaf28,0x102eaf6e,0x102eb09e]
    state=0;route=[]
    for c in '%d':
        kind=im.b[im.offset(0x103de828+ord(c))]&15;b=im.b[im.offset(0x103de848+kind*8+state)];state=(b if b<128 else b-256)>>4;route.append((c,kind,state))
    assert route==[('%',1,1),('d',8,7)]
    assert im.word(0x10416998)==0x104168c0 and im.word(0x10416658)==0x10416230 and im.word(0x10416750)==0xfffffffe
    table_sha=hashlib.sha256(im.b[im.offset(0x103de848):im.offset(0x103de848)+128]).hexdigest()
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    rows=scenarios();want,stats=oracle(rows);inp=run/'input.bin';payload=struct.pack('<I',len(rows))
    for row in rows:
        payload+=string(row['name'])+string(row['source'])+struct.pack('<I',len(row['queries']))
        for q in row['queries']:payload+=struct.pack('<II',q['flags'],q['bits'])+string(q['key'])+string(q['fallback'])
    inp.write_bytes(payload);gold=run/'expected.bin';gold.write_bytes(want)
    libs=run/'providers';libs.mkdir();copies={}
    for n in ('tier0.dll','vstdlib.dll'):
        dest=libs/n;shutil.copyfile(GAME/'bin'/n,dest);copies[str(dest)]=sha(dest);assert sha(dest)==sha(GAME/'bin'/n)
    p=subprocess.run(['cmd','/c',str(ROOT/'build_keyvalues_int32_string.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build: '+str(run)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('keyvalues_int32_string_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        imports=subprocess.run([DUMP,'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;modules=re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I);assert [s.lower() for s in modules]==['kernel32.dll'],modules
        if arch=='x64':assert b'tier0.dll' not in b.lower() and b'vstdlib.dll' not in b.lower()
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=modules)
        for repeat in (1,2):
            dest=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(inp),str(dest)],capture_output=True,text=True,timeout=90);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(cases=len(rows),queries=stats['queries'],conversions=stats['conversions'],passed=True);actual=dest.read_bytes();assert actual==want,('independent GetString mutation/result',arch,repeat,len(actual),len(want),next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None))
            row=dict(architecture=arch,repeat=repeat,output=str(dest),sha256=sha(dest))
            if arch=='x86':
                states=Path(str(dest)+'.states');verify_states(states.read_bytes(),rows);observations=Path(str(dest)+'.observations');assert struct.unpack('<4I',observations.read_bytes())==(stats['conversions'],stats['conversions'],stats['conversions'],stats['decimal_digit_divisions'])
                row.update(state_output=str(states),state_sha256=sha(states),observation_output=str(observations),observation_sha256=sha(observations))
            runs.append(row);print('PASS '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in copies.items()) and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    receipt=dict(status='VERIFIED PARSED SIGNED INT32 GETSTRING MUTATION AND OWNERSHIP',source_sha256=frozen,guards=guards,verified_spans=evidence,format_state_table_sha256=table_sha,getstring_dispatch=getstring,format_dispatch=format_switch,decimal_state_route=route,builds=builds,runs=runs,reference_provider_copies=copies,cases_per_run=len(rows),statistics=stats,input=str(inp),input_sha256=sha(inp),expected=str(gold),expected_sha256=sha(gold),editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual GetString/fixed64byte percent-d wrapper/vsnprintf/whole CRT formatter/default locale scope/unsigned digit division/output routines execute with genuine CRT and real symbols. Hardware observer only observes/resumes4real entries;complete32byte borrowed stream independently predicted,format size/string/defaultlocale enforced,all numeric layers and exact decimal digit calls match independent values. Normal short signed int32 decimal route only,not arbitrary printf.',
        'Actual parsed int32/string/block nodes;independent expected mutation includes kind1,new narrow text,retained32bit union,children/order/duplicates,CI paths,literal slash distinction,default/null returns and root scalar retaining children. Real integer setter full36byte transition checked;old narrow payload retained through int write,then genuinely freed/replaced once by GetString. Repeated GetString preserves same allocation identity without another allocation. Every tree/payload guarded,exclusive reachable and retired before CRT/provider unload.',
        'Owned64 uses existing parsed carrier/path lookup and locale-independent std::to_chars for signed int32;no duplicate parser/CRT implementation. Whole logical document after every query compared to independent authored targets/values,not an owned lookup oracle. Guarded root and all reachable typed nodes above4GiB;std::vector/string internals lack custom redzones. Unsupported float type rejection without mutation tested;other numeric/wide/pointer types excluded.',
        'Whole genuine532byte thread record unchanged across each conversion,including errno and locale refs. Existing real initialized defaultlocale identities equal global refs;locale refresh branches/file I/O/truncation/format errors/allocator failure/concurrent formatting untested. Original engine/provider executable bytes intact and whole final image matches exact accepted CRT/parser/quote storage only;parser token/context history independently predicted.',
        'This closes signed int32 GetString prerequisite,not integration into persistent schema policy,arbitrary numeric strings/float/uint64 formatting,file loading/ConVar/subscriptions,whole rules/world/editor parity. All prior accepted source hashes retained;543editor dependencies unchanged,no editor rebuild/original write,SFM/GUI/control or publication.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
