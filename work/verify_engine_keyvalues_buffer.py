"""Actual engine buffer parser vs existing owned parser; independent input trees."""
import argparse,collections,json,random,re,shutil,struct,subprocess,tempfile
from pathlib import Path
from audit_event_definition_loader import sha
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-engine-crt-lifetime/verify-zqyyk8no/results.json'
PIN='c13bc18d0ed59b9c60353c8cb0b9295f75fb27e4fdd6874a5253a1158f3f9a10'
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
RESOURCE=GAME/'tf/resource/modevents.res'
TOKEN=re.compile(r'//[^\r\n]*|"([^"\r\n]*)"|([^\s{}="]+)|([{}=])')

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
    for n in ('verify_engine_keyvalues_buffer.py','probe_engine_keyvalues_buffer.cpp','build_engine_keyvalues_buffer.cmd'):visit(ROOT/n)
    return out

def string(s):
    b=s.encode('ascii');return struct.pack('<I',len(b))+b
def node(key,literal=None,kind=1,value=None,children=None):
    return dict(key=key,literal=literal,kind=0 if children is not None else kind,value=literal if value is None else value,children=children or [])
def block(key,*children):return node(key,children=list(children))
def render(n):
    if n['kind']==0:return '"'+n['key']+'" {\n'+'\n'.join(render(c) for c in n['children'])+'\n}'
    return '"'+n['key']+'" "'+n['literal']+'"'
def wire(n):
    out=string(n['key'])+struct.pack('<I',n['kind'])
    if n['kind']==1:out+=string(n['value'])
    elif n['kind'] in (2,3):out+=struct.pack('<I',n['value'])
    elif n['kind']==7:out+=struct.pack('<Q',n['value'])
    return out+struct.pack('<I',len(n['children']))+b''.join(wire(c) for c in n['children'])

def cases():
    rows=[]
    def add(name,roots,source=None,error=0):rows.append(dict(name=name,roots=roots,source=source if source is not None else '\n'.join(render(n) for n in roots),error=error))
    add('empty and nested',[block('One'),block('Two',block('Nested',block('Empty'))) ])
    add('event schema',[block('Events',block('sample',node('userid','short'),node('label','string'),node('local','1',2,1)))])
    add('ordered duplicates literal paths',[block('D',node('same','first'),node('same','second'),node('SAME','third'),node('path/key','literal'),node('empty',''),node('slashes','// still text'),node('equals','a=b'),node('braces','{}'))])
    add('unquoted tokens',[block('Events',block('sample',node('type','long'),node('local','0',2,0)))],'// comment\r\nEvents { sample { type long local 0 } } // tail\n')
    scalars=[('zero','0',2,0),('negative zero','-0',2,0),('leading','0012',2,12),('max','2147483647',2,0x7fffffff),('min','-2147483648',2,0x80000000),('half','0.5',3,0x3f000000),('signed zero','-0.0',3,0x80000000),('exponent','1e3',3,0x447a0000),('fraction','.125',3,0x3e000000),('decimal','0.1',3,0x3dcccccd),('wide integer','0x0123456789abcdef',7,0x123456789abcdef)]
    add('numeric types',[block('Numbers',*[node(k,v,t,b) for k,v,t,b in scalars])])
    rng=random.Random(20261129)
    literals=[('string',1,None),('short',1,None),('',1,None),('local',1,None),('1',2,1),('-7',2,0xfffffff9),('0.5',3,0x3f000000)]
    def generated(depth):
        children=[]
        for j in range(rng.randrange(2,6)):
            key=rng.choice(['field','Field','duplicate','path/key','entry'])+str(j%3)
            if depth<3 and rng.randrange(4)==0:children.append(block(key,*generated(depth+1)))
            else:
                literal,kind,value=rng.choice(literals);children.append(node(key,literal,kind,value))
        return children
    for i in range(16):add('generated-'+str(i),[block('Events',*generated(0))])
    # Independent stack extraction of authored quoted names/string type labels.
    # This oracle does not implement runtime numeric conversion or file grammar.
    source=RESOURCE.read_text(encoding='ascii');tokens=[]
    for m in TOKEN.finditer(source):
        if m.group(0).startswith('//'):continue
        assert m.group(2) is None and m.group(3)!='=';tokens.append(m.group(1) if m.group(1) is not None else m.group(3))
    roots=[];stack=[roots];i=0;field_types={'local','string','float','long','short','byte','bool','uint64'}
    while i<len(tokens):
        if tokens[i]=='}':assert len(stack)>1;stack.pop();i+=1;continue
        key,value=tokens[i:i+2];i+=2;assert key not in ('{','}')
        if value=='{':n=block(key);stack[-1].append(n);stack.append(n['children'])
        else:assert value in field_types;stack[-1].append(node(key,value))
    assert len(stack)==1 and len(roots)==1 and roots[0]['key']=='ModEvents'
    add('installed-modevents',roots,source)
    add('maximum token',[block('Long',node('text','x'*32767))])
    add('sticky overflow',[block('Range',node('overflow','2147483648'),node('valid max after overflow','2147483647'),node('ordinary','12',2,12))],error=34)
    add('sticky next document',[block('RangeNext',node('min','-2147483648'),node('small','17',2,17),node('float','0.5',3,0x3f000000))],error=34)
    return rows

def verify_states(data,rows):
    at=0;buffer=bytearray(32768);context=[(1,None)]*64
    def u32():
        nonlocal at
        n=struct.unpack_from('<I',data,at)[0];at+=4;return n
    def text():
        nonlocal at
        n=u32();s=data[at:at+n].decode('ascii');at+=n;return s
    for index,row in enumerate(rows):
        for m in TOKEN.finditer(row['source']):
            if m.group(0).startswith('//'):continue
            token=next(v for v in m.groups() if v is not None).encode('ascii');assert len(token)<32768;buffer[:len(token)+1]=token+b'\0'
        def frames(n,depth=0):
            k=depth*2;assert k+1<64;context[k]=(2,n['key']);context[k+1]=(0,None)
            for c in n['children']:
                context[k+1]=(2,c['key'])
                if c['kind']==0:context[k+1]=(0,None);frames(c,depth+1)
        for n in row['roots']:frames(n)
        assert u32()==index and data[at:at+32768]==buffer,('independent token buffer',row['name']);at+=32768
        assert u32()==0,'cleared diagnostic high-water'
        for expected in context:
            flag=u32();actual=(flag,text() if flag==2 else None);assert actual==expected,('independent retained diagnostic frames',row['name'],actual,expected)
        assert u32()==row['error'],('genuine sticky errno',row['name'])
    assert at==len(data)

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    for r in prior['runs']:
        guards[r['output']]=r['sha256']
        if 'record_output' in r:guards[r['record_output']]=r['record_sha256']
    for n in ('tier0.dll','vstdlib.dll'):guards[str(GAME/'bin'/n)]=sha(GAME/'bin'/n)
    guards[str(RESOURCE)]=sha(RESOURCE);assert all(sha(p)==h for p,h in guards.items())
    image,evidence=verify_installed_ranges(GAME/'bin/engine.dll',run/'reference.local.txt',[
        ('whole buffer parser',0x10255be0,0x10256056),('whole block reader',0x10254a20,0x10254efa),('whole tokenizer',0x102523e0,0x10252594),
        ('whole borrowed buffer constructor',0x10257260,0x102572d9),('whole borrowed buffer binding',0x10257370,0x10257402),
        ('whole no-escape singleton getter',0x10256360,0x10256366),('whole no-escape registered initializer',0x10312cb0,0x10312cd3),
        ('whole character conversion constructor',0x10256390,0x10256414),('whole delimited string reader',0x102576e0,0x10257847),
        ('whole raw child creation',0x10254490,0x102544ea),('whole strtol wrapper',0x102dfb18,0x102dfb43)])
    assert image.word(0x1031bc6c)==0x10312cb0 and image.word(0x10412670)==0x7f and image.word(0x10412674)==0x1031c308 and image.string(0x10351f98)=='"'
    assert imported_service(image,0x1031a4e4)['symbol']=='Warning'
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    rows=cases();input_file=run/'input.bin';input_file.write_bytes(struct.pack('<I',len(rows))+b''.join(string(r['name'])+string(r['source']) for r in rows))
    want=struct.pack('<I',len(rows))+b''.join(struct.pack('<2I',1,len(r['roots']))+b''.join(wire(n) for n in r['roots']) for r in rows)
    (run/'expected.bin').write_bytes(want)
    libs=run/'providers';libs.mkdir();copies={}
    for n in ('tier0.dll','vstdlib.dll'):
        dest=libs/n;shutil.copyfile(GAME/'bin'/n,dest);copies[str(dest)]=sha(dest);assert sha(dest)==guards[str(GAME/'bin'/n)]
    p=subprocess.run(['cmd','/c',str(ROOT/'build_engine_keyvalues_buffer.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build: '+str(run)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('engine_keyvalues_buffer_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0)
        for repeat in (1,2):
            dest=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(input_file),str(dest)],capture_output=True,text=True,timeout=60);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(cases=len(rows),passed=True)
            actual=dest.read_bytes()
            if actual!=want:
                (run/f'{arch}-{repeat}-difference.local.json').write_text(json.dumps(dict(actual_length=len(actual),expected_length=len(want),first_byte=next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None))))
                raise AssertionError('independent typed document difference: '+str(run))
            row=dict(architecture=arch,repeat=repeat,output=str(dest),sha256=sha(dest))
            if arch=='x86':
                states=Path(str(dest)+'.states');verify_states(states.read_bytes(),rows);row.update(state_output=str(states),state_sha256=sha(states))
            runs.append(row);print('PASS '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in copies.items()) and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    def walk(n):
        yield n
        for c in n['children']:yield from walk(c)
    types=collections.Counter(n['kind'] for r in rows for root in r['roots'] for n in walk(root))
    receipt=dict(status='VERIFIED ENGINE KEYVALUES BUFFER PARSER CONTROLLED AND INSTALLED EVENT DEFINITIONS',source_sha256=frozen,guards=guards,verified_spans=evidence,builds=builds,runs=runs,reference_provider_copies=copies,cases_per_run=len(rows),node_types=dict(types),input=str(input_file),input_sha256=sha(input_file),expected=str(run/'expected.bin'),expected_sha256=sha(run/'expected.bin'),case_names=[r['name'] for r in rows],editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Actual whole engine buffer parser/tokenizer/block/numeric conversions execute,with genuine CRT thread initialization/retirement and no-escape singleton initializer10312CB0. Entire2320-byte quote-conversion state independently predicted. Real symbols from private copied provider,guarded retained node/payload services,immutable borrowed source and buffer-record guards,complete reachable allocation ownership and retirement before CRT/provider cleanup. No DllMain/SFM/GUI/code patch/parsed tree injection.',
        'Controlled AST-authored expected trees cover strings,int32,float32,uint64,duplicates,literal paths,multiple roots,nesting,comments,32767-character token and genuine sticky errno across documents. Independently stacked quoted-string type declarations from read-only modevents.res are included. Existing owned sourceMaterialKeyValuesParseCandidate unchanged; no duplicate production parser or numeric policy modification.',
        'Whole32768-byte token-buffer history and retained64diagnostic-name slots predicted from input tokens/trees,not copied from oracle answers. Parser cleanup resets filename to1031C308 and depth/high-water0; observed and authenticated. Whole engine final image allows exactly prior CRT OS state plus actual quote singleton,token buffer,diagnostic array and cleared filename/high-water. All other bytes/code unchanged; actual mutex fast path uses real OS ID,unexpected contention/diagnostics fail.',
        'Initial private preflight exposed missing real quote-conversion constructor and an incorrect test assumption that diagnostic filename remained borrowed after success. Corrected from registered initializer/full constructor and actual cleanup instructions,without changing parser code or desired state injection. Full strict suite is authoritative; early partial files are not accepted receipts.',
        'Valid narrow ASCII,disabled escapes,default locale/one active parser only. Directives,conditional evaluation,malformed recovery,wide strings,source-self-alias,allocation failure,contention and arbitrary CRT history remain outside verified domain. std::vector/string owned internals lack custom redzones. This is raw document compatibility,not filesystem loading,persistent schema registration,event subscriptions/dispatch,full rules/world/editor parity. No editor rebuild/dependency change or publication.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
