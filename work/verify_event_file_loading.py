"""Genuine public event-file loading, actual filesystem, independent x64 policy."""
import argparse,copy,json,re,shutil,struct,subprocess,tempfile
from pathlib import Path
from audit_event_definition_loader import sha
from verify_sliding_door_spawn import verify_installed_ranges
from verify_engine_keyvalues_buffer import cases as parser_cases,block,node,render,string,verify_states
from verify_event_schema_int32 import wire,typed,number
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent;TEST=Path('D:/SFM64-development-tests')
PRIOR=TEST/'20261129-event-listener-execution/verify-wbgr3f9a/results.json'
PIN='d7a76f63fd39f2d69b684a463d03cc455264591d0d564c0590b55a33b6d47ceb'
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
    for n in ('verify_event_file_loading.py','probe_event_file_loading.cpp','build_event_file_loading.cmd'):visit(ROOT/n)
    return out

def fixtures():
    rows=[]
    def add(filename,roots=None,source=None,exists=True):
        if source is None:source='\n'.join(render(n) for n in roots) if roots is not None else ''
        rows.append(dict(name=filename,roots=roots,source=source,error=0,exists=exists))
    add('missing-first.events',exists=False);add('empty.events');add('no-definitions.events',[block('Empty')])
    installed=next(v for v in parser_cases() if v['name']=='installed-modevents');add('installed.events',installed['roots'],(GAME/'tf/resource/modevents.res').read_bytes().decode('ascii'))
    add('owned.events',[block('Events',block('owned_alpha',number('local',1),number('reliable',0),node('id','long'))),block('owned_second_root',block('ignored_from_second_root',node('field','short')))])
    add('owned.events',[block('Events',node('ignored_scalar','string'),block('OWNED_ALPHA',node('replacement','bool')),block('owned_beta',node('label','string')))])
    add('OWNED.EVENTS',[block('Events',block('owned_beta',number('local',0),number('reliable',1),number('unknown',99)))])
    add('nested/path.events',[block('Events',block('owned_path',node('f','byte')))])
    add('nested\\path.events',[block('Events',block('owned_path',node('f','uint64')))])
    base=block('Embedded',block('owned_nul',node('f','short')))
    add('nul.events',[base],render(base)+'\0IGNORED INVALID TRAILING DATA')
    add('missing-after.events',exists=False);add('empty.events');add('installed.events',installed['roots'],(GAME/'tf/resource/modevents.res').read_bytes().decode('ascii'))
    # Three or more genuine symbol arenas, tree and file-list
    # reallocations; all missing paths remain inside the disposable mount.
    for i in range(42):add('missing_'+str(i).zfill(2)+'_'+'x'*88+'.events',exists=False)
    add('owned.events',[block('Events',block('owned_alpha',number('local',0),node('final','float')))])
    # Public loader ignores individual registrations refused at the512 ceiling.
    fill=[block('owned_fill_'+str(i).zfill(3),node('id','long')) for i in range(431)]
    add('capacity.events',[block('Events',*fill)])
    add('full-reload.events',[block('Events',block('owned_alpha',number('local',1)),block('owned_over_limit',node('f','bool')))])
    return rows

def oracle(rows):
    types=['local','string','float','long','short','byte','bool','uint64'];descriptors=[];lookup={};filenames=[];want=struct.pack('<I',len(rows));frames=[];loads=[]
    for i,row in enumerate(rows):
        if row['name'] not in filenames:filenames.append(row['name'])
        diagnostics=[]
        if row['exists'] and row['source']:
            source=row['source'].split('\0')[0];loads.append(dict(row,source=source))
            for schema in row['roots'][0]['children']:
                if schema['kind']!=0:continue
                name=schema['key']
                if len(descriptors)==512:diagnostics.append((2,'','',name));continue
                key=name.lower();j=lookup.get(key)
                if j is None:j=len(descriptors);lookup[key]=j;descriptors.append(dict(name=name,local=False,reliable=True,fields=[]))
                d=descriptors[j];fields=[]
                for f in schema['children']:
                    assert f['kind'] in (1,2)
                    value=f['value'] if f['kind']==1 else str(f['value'] if f['value']<0x80000000 else f['value']-0x100000000)
                    if f['key'] in ('local','reliable'):d[f['key']]=bool(int(value)) if value.lstrip('-').isdigit() else False;continue
                    t=types.index(value) if value in types else 0
                    if value not in types:diagnostics.append((1,value,f['key'],name))
                    assert '/' not in f['key'] and all(x['key'].lower()!=f['key'].lower() for x in fields)
                    fields.append(typed(f['key'],t))
                d['fields']=fields
            result=len(descriptors)
        else:result=0
        data=struct.pack('<III',i,result,len(filenames))+b''.join(string(n) for n in filenames)+struct.pack('<I',len(diagnostics))
        for kind,value,field,event in diagnostics:data+=struct.pack('<I',kind)+string(value)+string(field)+string(event)
        data+=struct.pack('<I',len(descriptors))
        for d in descriptors:data+=string(d['name'])+struct.pack('<II',d['local'],d['reliable'])+wire(block('descriptor',*d['fields']))
        want+=data;frames.append(dict(step=i,filename=row['name'],result=result,tracked_files=len(filenames),descriptors=len(descriptors),diagnostics=len(diagnostics)))
    return want,loads,frames

def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(str(run),flush=True)
    frozen=closure();assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());guards=dict(prior['guards']);guards[str(PRIOR)]=PIN
    for n,h in prior['source_sha256'].items():guards[str(ROOT/n)]=h
    for b in prior['builds'].values():guards[b['executable']]=b['sha256']
    for r in prior['runs']:
        guards[r['output']]=r['sha256']
        for k,h in [('state_output','state_sha256'),('observation_output','observation_sha256')]:
            if k in r:guards[r[k]]=r[h]
    for k in ('input','expected'):guards[prior[k]]=prior[k+'_sha256']
    guards.update(prior['reference_provider_copies'])
    for n in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):guards[str(GAME/'bin'/n)]=sha(GAME/'bin'/n)
    assert all(sha(p)==h for p,h in guards.items())
    spans=[('whole public event file loader',0x101754c0,0x1017565d),('whole engine file parser overload',0x10255320,0x10255474),('whole filename find',0x10259c20,0x10259c75),('whole filename add',0x10259ee0,0x1025a0a5),('whole filename comparator',0x10258f40,0x10259032),('whole filename tree lookup',0x10259440,0x1025953a),('whole filename insert',0x10259e10,0x10259e6a),('whole filename tree allocation',0x1012f820,0x1012f920),('whole filename tree growth',0x10258e20,0x10258ec6),('whole filename hash',0x10261b20,0x10261b5b),('whole file list growth',0x10085e60,0x10085eee),('whole symbol clear',0x10259d00,0x10259d73),('whole symbol destructor',0x10259df0,0x10259e08)]
    image,evidence=verify_installed_ranges(GAME/'bin/engine.dll',run/'reference.local.txt',spans)
    assert image.word(0x103555b0)==0x101754c0 and image.word(0x104124e8)==0x10336ba0 and image.word(0x10412600)==0x1031e118
    # Normally loaded provider import closure; no DLL search into original F:.
    modules={}
    for n in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'):
        result=subprocess.run([DUMP,'/nologo','/dependents',str(GAME/'bin'/n)],capture_output=True,text=True,check=True).stdout
        (run/(n+'-dependents.local.txt')).write_text(result);imports=re.findall(r'^\s+([\w.-]+\.dll)\s*$',result,re.M|re.I);modules[n]=imports
        assert all(s.lower() in ('tier0.dll','vstdlib.dll','kernel32.dll','user32.dll','advapi32.dll','wsock32.dll','shell32.dll','winmm.dll','ole32.dll','ws2_32.dll') for s in imports),imports
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    rows=fixtures();want,loads,frames=oracle(rows);inp=run/'input.bin';data=struct.pack('<I',len(rows))
    for r in rows:
        contents=r['source'].encode('ascii');data+=string(r['name'])+struct.pack('<II',r['exists'],len(contents))+contents
    inp.write_bytes(data);(run/'expected.bin').write_bytes(want);(run/'frames.local.json').write_text(json.dumps(frames,indent=2)+'\n')
    libs=run/'providers';libs.mkdir();copies={}
    for n in modules:
        dest=libs/n;shutil.copyfile(GAME/'bin'/n,dest);copies[str(dest)]=sha(dest);assert sha(dest)==guards[str(GAME/'bin'/n)]
    p=subprocess.run(['cmd','/c',str(ROOT/'build_event_file_loading.cmd'),str(run)],capture_output=True,text=True,timeout=240);(run/'build.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,'build: '+str(run)
    builds={};runs=[]
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
        exe=run/('event_file_loading_'+arch+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        assert b'asInvoker' in b and struct.unpack_from('<I' if arch=='x86' else '<Q',b,pe+96)[0]==8388608
        imports=subprocess.run([DUMP,'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;imp=re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I);assert [s.lower() for s in imp]==['kernel32.dll'],imp
        if arch=='x64':assert all(n.encode() not in b.lower() for n in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll'))
        builds[arch]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),optional_magic=hex(magic),warnings=0,direct_imports=imp)
        for repeat in (1,2):
            dest=run/f'{arch}-{repeat}.bin';disk=run/f'{arch}-{repeat}-files';p=subprocess.run([str(exe),str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(libs) if arch=='x86' else '-',str(inp),str(dest),str(disk)],cwd=run,capture_output=True,text=True,timeout=120);(run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr);assert p.returncode==0,(arch,repeat,p.returncode,p.stdout,p.stderr)
            assert json.loads(p.stdout)==dict(cases=len(rows),passed=True);actual=dest.read_bytes();assert actual==want,('independent filename/diagnostic/schema/total count',arch,repeat,len(actual),len(want),next((i for i,(a,b) in enumerate(zip(actual,want)) if a!=b),None))
            row=dict(architecture=arch,repeat=repeat,output=str(dest),sha256=sha(dest))
            if arch=='x86':
                states=Path(str(dest)+'.states');verify_states(states.read_bytes(),loads);obs=Path(str(dest)+'.observations');record=obs.read_bytes();assert len(record)==len(rows)*28
                for i,r in enumerate(rows):
                    step,size,aligned,alignment,cap,read,phase=struct.unpack_from('<7I',record,i*28);assert step==i
                    if not r['exists']:assert (size,aligned,alignment,cap,read,phase)==(0,0,0,0,0,8)
                    else:
                        assert size==read==len(r['source'].encode()) and phase==7
                        assert aligned in (0,1)
                        if aligned:assert alignment>0 and alignment&(alignment-1)==0
                        assert cap==((size+2+alignment-1)&~(alignment-1) if aligned else size+2)
                row.update(state_output=str(states),state_sha256=sha(states),observation_output=str(obs),observation_sha256=sha(obs))
            assert (disk/'installed.events').read_bytes()==(GAME/'tf/resource/modevents.res').read_bytes(), 'unchanged byte-for-byte installed resource copy'
            row['disposable_files']={str(f):sha(f) for f in disk.rglob('*') if f.is_file()}
            runs.append(row);print('PASS '+arch+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(p)==h for p,h in copies.items()) and all(sha(ROOT.parent/n)==h for n,h in deps.items())
    receipt=dict(status='VERIFIED GENUINE PUBLIC PLAIN EVENT FILE LOADING',source_sha256=frozen,guards=guards,verified_spans=evidence,builds=builds,runs=runs,reference_provider_copies=copies,provider_dependencies=modules,cases=len(rows),parsed_loads=len(loads),tracked_filenames=frames[-1]['tracked_files'],descriptors=frames[-1]['descriptors'],input=str(inp),input_sha256=sha(inp),expected=str(run/'expected.bin'),expected_sha256=sha(run/'expected.bin'),frames=str(run/'frames.local.json'),frames_sha256=sha(run/'frames.local.json'),editor_dependencies_unchanged=543,editor_rebuilt=False,limits=[
      'Whole public loader and engine LoadFromFile execute unchanged with real primary/secondary VFileSystem017 object from normally initialized private filesystem_stdio and genuine manager/CRT/KeyValues/debug/quote lifetimes. Hardware observations resume actual I/O; no fake reads/handles/buffer/free answers.',
      'Independent oracle covers missing/empty,original installed definitions,changed same file,case and slash path lookup,filtered scalar children,first-root-only registration,numeric flags,unknown types,512 ceiling and ignored individual refusals,embedded NUL strlen truncation,total-count success and0 failure. Filename tracking precedes read and is case-sensitive even on the case-insensitive filesystem. Forty-two long missing filenames exercise arena/tree/list growth.',
      'All filename tree links/parent/color/blackheight/order/tokens,all tree/list/vector controls and tails,whole independently packed symbol arena bytes and exclusivity,all168manager/52descriptor bytes,original dictionary/schema ownership and retained allocation redzones/poison checked. Original filesystem buffer allocator is distinct;observations check actual read bytes/size/alignment/capacity/handle close and returned buffer free,not custom redzones on filesystem heap.',
      'Whole final engine image permits only independently checked manager/debug/parser/CRT/quote/sentinels and retained borrowed filename. Parser token/context histories independently predicted. Whole executable sections of engine/three real providers unchanged. Owned64 uses existing parser/schema/int32 helpers with read-only std filesystem provider and no original DLLs/process. Logical filenames/schemas,not original64ABI or matching standard-container internal redzones.',
      'Plain checked ASCII files only;no directives/conditions/malformed grammar,file I/O failures other than missing/empty,concurrency/allocation failures,post-reset IDs,enabled console logging/full public CVar registry,event dispatch/rules/world or complete editor workflow. Startup-default parser/filename globals are checked separately before any successful read;private preflight corrected fixture assumptions from original initialized image words,not parser or loader semantics. Newly reconstructed file policy not yet integrated into editor.543editor dependencies unchanged/no complete editor rebuild. No original writes,SFM/GUI/control,dependencies installed or GitHub publication.'])
    (run/'results.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(dict(receipt=str(run/'results.json'),sha256=sha(run/'results.json'))))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
