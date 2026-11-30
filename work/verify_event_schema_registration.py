"""Genuine parsed schema ownership vs bounded owned native64 policy."""
import argparse,copy,json,re,shutil,struct,subprocess,tempfile
from pathlib import Path
from audit_event_definition_loader import sha
from verify_sliding_door_spawn import verify_installed_ranges
from verify_engine_keyvalues_buffer import block,node,render,string,cases as parser_cases,verify_states
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-engine-buffer-execution/verify-se1hro6t/results.json'
PIN='483cdb7ea697e1d56faeffa10169531cae60ebf8c3b8b07e5763c1863c07de2a'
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
    for n in ('verify_event_schema_registration.py','probe_event_schema_registration.cpp','build_event_schema_registration.cmd'):visit(ROOT/n)
    return out

def typed(key,value):return node(key,str(value),2,value)
def wire(n):
    out=string(n['key'])+struct.pack('<II',n['kind'],n.get('bits',n['value'] if n['kind']==2 else 0))
    if n['kind']==1:out+=string(n['value'])
    return out+struct.pack('<I',len(n['children']))+b''.join(wire(c) for c in n['children'])

def scenarios():
    rows=[];expected=[];lookup={};registrations=0
    def add(label,schemas,answers,source=None,reject=False,root_name="Events"):
        nonlocal registrations
        roots=[block(root_name,*schemas)]
        results=[];diagnostics=[]
        assert len(schemas)==len(answers)
        for schema,answer in zip(schemas,answers):
            registrations+=1;key=schema['key'];index=lookup.get(key.lower())
            if reject:
                results.append(0);diagnostics.append((2,'','',key));continue
            assert answer is not None;local,reliable,fields,unknown=answer
            results.append(1)
            if index is None:
                index=len(expected);lookup[key.lower()]=index;expected.append(dict(name=key,local=False,reliable=True,fields=None))
            d=expected[index]
            if local is not None:d['local']=local
            if reliable is not None:d['reliable']=reliable
            d['fields']=block('descriptor',*fields)
            diagnostics.extend((1,value,field,key) for value,field in unknown)
        snapshot=struct.pack('<I',len(expected))
        for d in expected:snapshot+=string(d['name'])+struct.pack('<II',d['local'],d['reliable'])+wire(d['fields'])
        result=struct.pack('<I',len(results))+b''.join(struct.pack('<I',v) for v in results)+struct.pack('<I',len(diagnostics))
        for kind,value,field,event in diagnostics:result+=struct.pack('<I',kind)+string(value)+string(field)+string(event)
        rows.append(dict(name=label,roots=roots,source=source if source is not None else render(roots[0]),error=0,want=result+snapshot,events=len(schemas),descriptors=len(expected)))
    types=['local','string','float','long','short','byte','bool','uint64']
    add('defaults and all field type labels',[block('Alpha',*[node('f'+str(i),t) for i,t in enumerate(types)]),block('zeta')],[(None,None,[typed('f'+str(i),i) for i in range(8)],[]),(None,None,[],[])])
    nested=block('path',typed('key',2),typed('other',6));nested['bits']=5
    add('duplicate case fields paths and flags',[block('ALPHA',node('local','1x'),node('reliable','0z'),node('n','long'),node('N','short'),node('path/key','float'),node('path','byte'),node('path/other','bool'),node('LOCAL','float'))],[(True,False,[typed('n',4),nested,typed('LOCAL',2)],[])])
    add('duplicate preserves absent flags replaces fields',[block('alpha',node('only','string'))],[(None,None,[typed('only',1)],[])])
    add('case-sensitive metadata and type diagnostics',[block('Beta',node('Local','bool'),node('Reliable','byte'),node('wrong','String'),node('empty',''),block('nested',node('ignored','long')))],[(None,None,[typed('Local',6),typed('Reliable',5),typed('wrong',0),typed('empty',0),typed('nested',0)],[('String','wrong'),('','empty'),('','nested')])])
    for i,(literal,flag) in enumerate([('-7x',True),('0z',False),(' 1x',False),('+1x',False),('9x',True)]):
        add('flag-decimal-prefix-'+str(i),[block('aLpHa',node('local',literal),node('reliable',literal))],[(flag,flag,[],[])])
    # Installed read-only authored string type declarations from earlier parser
    # oracle. Expected field IDs come from the authenticated eight-entry table.
    installed=next(r for r in parser_cases() if r['name']=='installed-modevents')
    schemas=installed['roots'][0]['children'];answers=[]
    for schema in schemas:
        fields=[];local=None;reliable=None
        for c in schema['children']:
            assert c['kind']==1 and c['value'] in types
            if c['key']=='local':local=False
            elif c['key']=='reliable':reliable=False
            else:fields.append(typed(c['key'],types.index(c['value'])))
        answers.append((local,reliable,fields,[]))
    add('installed-modevents',schemas,answers,installed['source'],root_name='ModEvents')
    # Authored names permute insertion order to force both original rotations.
    remain=512-len(expected);order=list(range(remain));order=order[::2]+list(reversed(order[1::2]))
    for start in range(0,remain,47):
        group=order[start:start+47];schemas=[block('owned_event_'+str(i).zfill(4),node('id','long'),node('label','string')) for i in group]
        add('growth-'+str(start),schemas,[(None,None,[typed('id',3),typed('label',1)],[]) for _ in group])
    assert len(expected)==512
    add('full rejects new AND existing',[block('one_too_many',node('a','short')),block('ALPHA',node('replacement','float'))],[None,None],reject=True)
    return rows,registrations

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
    for n in ('tier0.dll','vstdlib.dll'):guards[str(GAME/'bin'/n)]=sha(GAME/'bin'/n)
    assert all(sha(p)==h for p,h in guards.items())
    image,evidence=verify_installed_ranges(GAME/'bin/engine.dll',run/'reference.local.txt',[
        ('whole schema registration',0x10175180,0x101753b8),('whole descriptor append',0x101746e0,0x10174772),('whole descriptor growth',0x100c0100,0x100c018f),
        ('whole name dictionary insertion',0x1001a810,0x1001a8bc),('whole name comparator',0x1000ce30,0x1000ce60),('whole ASCII case-insensitive comparison',0x10250250,0x102502ce),('whole case-sensitive comparison',0x102501d0,0x10250207),
        ('whole dictionary lookup',0x10016c60,0x10016d4f),('whole insertion location',0x10014060,0x1001414e),('whole tree node allocation',0x10004820,0x100048dc),('whole tree growth',0x102759f0,0x10275a85),
        ('whole tree node linking',0x10018bf0,0x10018c56),('whole tree rebalance',0x10017be0,0x10018034),('whole left-child test',0x10014780,0x1001482a),('whole right-child test',0x100142f0,0x1001439c),
        ('whole left rotation',0x10014830,0x100149d9),('whole right rotation',0x100149e0,0x10014b4e),('whole tree child',0x10010910,0x10010963),('whole sentinel node helper',0x10014000,0x10014053),
        ('whole first-node accessor',0x10014250,0x100142e9),('whole next-node accessor',0x10016ed0,0x10017039),('whole descriptor vector clear',0x10174f90,0x10175028),
        ('whole tree storage purge',0x100197e0,0x10019840),('whole name cleanup',0x10019840,0x10019883),('whole descriptor storage purge',0x101753c0,0x1017541f),
        ('whole GetString',0x102544f0,0x1025471e),('whole V_atoi wrapper',0x102505b0,0x102505b9),('whole V_atoi64',0x10250410,0x102505a2),('whole integer multiply',0x102df790,0x102df7c4)])
    assert image.word(0x103555b0)==0x101754c0 and image.word(0x1031b44c)==0x1030d430
    assert image.string(0x10355518)=="CGameEventManager:: unknown type '%s' for key '%s' [%s].\n"
    assert '512' not in image.string(0x10355560) # limit is vararg, not hidden constant text
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    rows,registrations=scenarios();inp=run/'input.bin';inp.write_bytes(struct.pack('<I',len(rows))+b''.join(string(r['name'])+string(r['source']) for r in rows));want=struct.pack('<I',len(rows))+b''.join(r['want'] for r in rows)+struct.pack('<I',0);gold=run/'expected.bin';gold.write_bytes(want)
    libs=run/'providers';libs.mkdir();copies={}
    for n in ('tier0.dll','vstdlib.dll'):
        dest=libs/n;shutil.copyfile(GAME/'bin'/n,dest);copies[str(dest)]=sha(dest);assert sha(dest)==guards[str(GAME/'bin'/n)]
    p=subprocess.run(['cmd','/c',str(ROOT/'build_event_schema_registration.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build: '+str(run)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('event_schema_registration_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        imp=subprocess.run([DUMP,'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;modules=re.findall(r'^\s+([\w.-]+\.dll)\s*$',imp,re.M|re.I);assert [s.lower() for s in modules]==['kernel32.dll'],modules
        if arch=='x64':assert b'tier0.dll' not in b.lower() and b'vstdlib.dll' not in b.lower()
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=modules)
        for repeat in (1,2):
            dest=run/f'{arch}-{repeat}.bin';p=subprocess.run([str(exe),str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(inp),str(dest)],capture_output=True,text=True,timeout=150);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(cases=len(rows),passed=True);actual=dest.read_bytes()
            assert actual==want,('independent registry/diagnostic output',arch,repeat,len(actual),len(want),next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None))
            row=dict(architecture=arch,repeat=repeat,output=str(dest),sha256=sha(dest))
            if arch=='x86':
                states=Path(str(dest)+'.states');verify_states(states.read_bytes(),rows);row.update(state_output=str(states),state_sha256=sha(states))
            runs.append(row);print('PASS '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in copies.items()) and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    receipt=dict(status='VERIFIED BOUNDED STRING-VALUED PERSISTENT SCHEMA REGISTRATION',source_sha256=frozen,guards=guards,verified_spans=evidence,builds=builds,runs=runs,reference_provider_copies=copies,cases_per_run=len(rows),registration_calls_per_run=registrations+1,final_descriptors=512,input=str(inp),input_sha256=sha(inp),expected=str(gold),expected_sha256=sha(gold),case_names=[r['name'] for r in rows],editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
        'Genuine manager initializer,actual KeyValues buffer parser,registration worker,name copying,descriptor/dictionary growth and rebalance,temporary input retirement,reset and registered cleanup execute with real CRT/symbol lifetimes. No desired dictionary/subscription success injection. Native64 reuses existing parsed node/path lookup,with typed independently owned descriptors; logical parity,not exact original heap/container ABI.',
        'String-valued declarations only,including installed modevents.res,all8type IDs,case-insensitive event duplicates/field lookup,case-sensitive metadata/types,absent flag retention,field replacement,slash paths/retained parent bits,unknown type diagnostics,decimal-prefix metadata,512limit before duplicate lookup,null rejection. Original GetString numeric/wide/uint64 formatting,empty event names,non-ASCII,metadata hex/character/overflow remain unverified/excluded. Owned candidate explicitly rejects numeric nodes rather than silently treating them as strings.',
        'All168manager bytes,52descriptor bytes including unused listener fields/padding,live copied names,tree link/index/order/color/black-height/bijection/capacity/tails,whole free-list buffer after reset,exact reachability/exclusive allocation ownership and retained redzones/retired poison checked. Both temporary input and persistent output checked before/after input retirement. After manager retirement,stale dictionary cache identity is retained opaque and never dereferenced.',
        'Whole engine/provider executable bytes unchanged;final engine image permits only authenticated CRT/parser/quote/sentinel/fully checked manager state. Parser token-buffer/context history independently predicted. Owned std::vector/string internals lack custom redzones;guarded typed manager and descriptor addresses above4GiB checked. One thread,successful allocations,initial load until512 then one reset/retirement;post-reset reinsertion,allocation failure and contention excluded.',
        'Direct registration worker only. Actual filesystem loading,constructed net_showevents ConVar,subscriptions/listener removal/dispatch,whole rules/world/editor workflow remain incomplete. No original writes,SFM/GUI/control,editor dependency/build change or publication.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
