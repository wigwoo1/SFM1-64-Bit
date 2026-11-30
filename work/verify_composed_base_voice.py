"""Reproducible x86-reference/native-x64 base-plus-voice composition check."""
import argparse, hashlib, json, os, re, shutil, struct, subprocess, tempfile
from pathlib import Path

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
VOICE=TEST/'20261129-voice-conversion/prereq-recheck/verify-skfahix3/results.json'
BASE=TEST/'20261129-base-rules-resumed/prereq-recheck/verify-f0nk_g7x/results.json'
PINS={VOICE:'6586d896987ec5c260cef0f190fe0c0721e61d2badd7090bd1a9a72c5eddad5e',
      BASE:'2135c165d0067f37146b2cc0053ebb24653c0f51d127b29bf784d9111795d0f6'}
SOURCE_DEPENDENCIES=ROOT.parent/'publication/stage/docs/build-status.json'

def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def verify_receipt(path,pin):
    assert sha(path)==pin,(str(path),'receipt hash')
    data=json.loads(path.read_text())
    for p,h in data['guards'].items(): assert sha(p)==h,(p,'protected input changed')
    return data

def bounds(initial):
    b=bytearray(b'\xa5'*84)
    if initial: struct.pack_into('<I',b,68,0x5a7c9012)
    else:
        for i in range(9): struct.pack_into('<I',b,i*4,0)
        for i in (9,10,11,18,20):struct.pack_into('<I',b,i*4,0xffffffff)
        for i in (12,13,15,16,19):struct.pack_into('<I',b,i*4,0)
        struct.pack_into('<I',b,56,0x7f7fffff)
        struct.pack_into('<I',b,68,0x5a7c9012)
    return bytes(b)

def base_record(phase,live=False,retired=False,loaded=False,final=False):
    out=bytearray(struct.pack('<6I',phase,int(live or retired),1 if live else 2 if retired else 0,0,int(live or retired),int(live)))
    out+=struct.pack('<4I',1,0,int(loaded),1 if loaded else 0)
    out+=bounds(phase==0)
    for _ in range(2):
        if final: out+=struct.pack('<9I',0,0,0,0,0,0,0,0,0)
        else:
            count=int(live)
            stale=int(retired)
            first=1 if count or stale else 0xa5a5a5a5
            out+=struct.pack('<9I',1,4,0,count,1,first,0xa5a5a5a5,0xa5a5a5a5,0xa5a5a5a5)
    out+=struct.pack('<BII I',1,0,0,int(not final))
    assert len(out)==209
    return bytes(out)

def expected_base_voice(loads):
    out=bytearray(base_record(0))
    for count in loads:
        out+=base_record(1,live=True,loaded=True)
        for _ in range(count):out+=base_record(2,live=True,loaded=True)
        out+=base_record(3,live=True,loaded=True)
        out+=base_record(4,retired=True,loaded=True)
    out+=base_record(5,final=True,loaded=True)
    assert len(out)==51*209
    return bytes(out)

def verify_pe(path,machine,magic):
    raw=Path(path).read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
    assert raw[pe:pe+4]==b'PE\0\0'
    assert struct.unpack_from('<H',raw,pe+4)[0]==machine
    assert struct.unpack_from('<H',raw,pe+24)[0]==magic
    assert b'asInvoker' in raw and struct.unpack_from('<I' if machine==0x14c else '<Q',raw,pe+96)[0]==8388608
    return hashlib.sha256(raw).hexdigest()

def main(parent):
    parent=parent.resolve();assert parent.is_relative_to(TEST.resolve())
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=parent));print(run,flush=True)
    receipts={str(p):verify_receipt(p,h) for p,h in PINS.items()}
    deps=json.loads(SOURCE_DEPENDENCIES.read_text())['editor_source_dependencies']
    assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    frozen={}
    def visit(path):
        path=Path(path).resolve(); key=str(path)
        if key in frozen:return
        frozen[key]=sha(path)
        if path.suffix.lower() in ('.h','.cpp'):
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',path.read_text(),re.M):visit(path.parent/inc)
    for p in (Path(__file__),ROOT/'probe_composed_base_voice.cpp',ROOT/'composed_base_voice_execution_test_fixture.h',ROOT/'composed_base_voice_server_time_test_fixture.h',ROOT/'build_composed_base_voice.cmd'):visit(p)
    import audit_server_voice_files,audit_voice_commands
    voice_spans,_=audit_server_voice_files.audit_voice(run)
    command_spans,warning_spans,_=audit_voice_commands.audit_commands(run)
    from verify_base_game_rules import verify_installed_ranges
    server=GAME/'tf/bin/server.dll'
    _,base_spans=verify_installed_ranges(server,run/'base-reference.local.txt',[
      ('whole base constructor',0x10150b60,0x10150b9e),('whole base destructor',0x101508f0,0x10150905),
      ('whole base root destructor',0x10163640,0x101636d2),('actual empty startup',0x101637d0,0x10163927),
      ('both registration initializers',0x1041dc50,0x1041dcb0),('actual buffer getter',0x10272f50,0x10272f56),
      ('actual buffer initialization',0x10272f60,0x10272f7f),('actual bounds reset',0x102321d0,0x10232286)])
    build=subprocess.run(['cmd','/c',str(ROOT/'build_composed_base_voice.cmd'),str(run)],cwd=ROOT.parent,capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.stdout,build.stderr)
    builds={}
    for arch,machine,magic in [('x86',0x14c,0x10b),('x64',0x8664,0x20b)]:
        log=(run/(arch+'-build.log')).read_text();assert not re.search(r'\bwarning\b|\berror\b',log,re.I),(arch,log)
        exe=run/f'composed_base_voice_{arch}.exe';builds[arch]={'executable':str(exe),'sha256':verify_pe(exe,machine,magic),'warnings':0}
        dumpbin=Path(r'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe')
        imports=subprocess.run([str(dumpbin),'/nologo','/imports',str(exe)],capture_output=True,text=True,timeout=60,check=True).stdout
        dlls=[x.lower() for x in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)]
        assert dlls==['kernel32.dll'],(arch,dlls)
        if arch=='x64':assert all(n.encode() not in exe.read_bytes().lower() for n in ('tier0.dll','vstdlib.dll','filesystem_stdio.dll','engine.dll'))
        builds[arch]['direct_imports']=dlls
    source_root=TEST/'20261129-voice-conversion/verify-49i3vsrv'
    disk=run/'files';shutil.copytree(source_root/'files',disk)
    providers=run/'providers';shutil.copytree(source_root/'providers',providers)
    inp=run/'input.bin';shutil.copyfile(source_root/'input.bin',inp)
    old=source_root
    for name in ('expected.bin','expected-events.bin','expected-cross-module.bin','expected-time-events.bin','expected-config-controls.bin','expected-voice-files.bin','expected-voice-commands.bin'):
        assert (run/name).exists() is False
        shutil.copyfile(old/name,run/name)
    from voice_command_oracle import cases,expected,lifetime,verify_scratch
    from audit_voice_commands import catalog as public_catalog
    rows=cases(public_catalog());voice_expected,_=expected(rows);life_expected=lifetime(rows)
    catalog_expected=struct.pack('<130i',*(v for i in range(63) for v in (i,i)),*([-1]*4))
    assert voice_expected==(old/'expected-voice-commands.bin').read_bytes()
    loads=[2 if i==9 else 1 for i in range(12)]
    expected_wire=expected_base_voice(loads)
    outputs=[]
    for arch in ('x86','x64'):
        for repeat in (1,2):
            dest=run/f'{arch}-{repeat}.bin'
            args=[str(GAME/'bin/engine.dll') if arch=='x86' else '-',str(providers) if arch=='x86' else '-',str(inp),str(dest),str(disk),str(server) if arch=='x86' else '-']
            p=subprocess.run([str(run/f'composed_base_voice_{arch}.exe'),*args],cwd=run,capture_output=True,text=True,timeout=120)
            (run/f'{arch}-{repeat}.local.log').write_text(p.stdout+p.stderr)
            assert p.returncode==0 and p.stderr=='', (arch,repeat,p.returncode,p.stdout,p.stderr)
            if arch=='x86':assert p.stdout.count('Voicecommand script attempting')==2 and p.stdout.count('Trying to load more than 9 menu items')==2
            else:assert p.stdout=='{"snapshots":17,"passed":true}\n'
            checks={'':(old/'expected.bin').read_bytes(),'.events':(old/'expected-events.bin').read_bytes(),'.cross-module':(old/'expected-cross-module.bin').read_bytes(),'.time-events':(old/'expected-time-events.bin').read_bytes(),'.config-controls':(old/'expected-config-controls.bin').read_bytes(),'.voice-files':(old/'expected-voice-files.bin').read_bytes(),'.voice-commands':voice_expected,'.voice-lifetime':life_expected,'.voice-catalog':catalog_expected,'.base-voice':expected_wire}
            for suffix,want in checks.items():
                got=Path(str(dest)+suffix).read_bytes();assert got==want,(arch,repeat,suffix,len(got),len(want),next((i for i,(a,b) in enumerate(zip(got,want)) if a!=b),None))
            if arch=='x86':verify_scratch(Path(str(dest)+'.voice-scratch').read_bytes(),Path(str(dest)+'.voice-storage').read_bytes(),rows)
            outputs.append({'architecture':arch,'repeat':repeat,'output':str(dest),'sha256':sha(dest),'base_voice_sha256':sha(str(dest)+'.base-voice')})
    dep_now={p:sha(ROOT.parent/p) for p in deps};assert dep_now==deps
    result={'status':'VERIFIED','receipt':str(run/'results.json'),'source_sha256':frozen,'protected_inputs':{'voice_receipt_sha256':PINS[VOICE],'voice_guard_count':len(receipts[str(VOICE)]['guards']),'base_receipt_sha256':PINS[BASE],'base_guard_count':len(receipts[str(BASE)]['guards']),'editor_dependency_count':len(deps),'editor_dependencies_unchanged':True},'verified_voice_spans':voice_spans,'verified_command_spans':command_spans,'verified_warning_spans':warning_spans,'verified_base_spans':base_spans,'builds':builds,'runs':outputs,'base_voice_records':51,'base_voice_wire_sha256':hashlib.sha256(expected_wire).hexdigest(),'assertions':['independent base+voice state wire','two runs each architecture','native x64 uses no 32-bit engine/provider arguments','native x64 directly imports only KERNEL32 and has no original engine DLL imports','complete rebased x86 server image guard passed in executable','12 voice fixtures/13 loader calls','voice retirement before base destruction','both actual collection callbacks observed and retired','unchanged event/config/voice/time/cross-module outputs','543 editor dependencies unchanged']}
    result['sha256']=hashlib.sha256(json.dumps(result,sort_keys=True,separators=(',',':')).encode()).hexdigest()
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({'status':'VERIFIED','receipt':str(run/'results.json'),'receipt_sha256':sha(run/'results.json'),'builds':builds,'runs':outputs,'source_files':len(frozen),'voice_guards':len(receipts[str(VOICE)]['guards']),'base_guards':len(receipts[str(BASE)]['guards'])}))

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
