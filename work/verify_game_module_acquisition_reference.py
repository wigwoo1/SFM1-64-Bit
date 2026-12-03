"""Real filesystem game-module acquisition/retirement in accepted startup.

An independently derived complete CRT interface list resolves duplicate names.
No game Init/Shutdown, plugin loader, whole-map or native service claim.
"""
import json, os, re, shutil, struct, subprocess, sys, tempfile
from datetime import datetime, timezone
from pathlib import Path
import verify_whole_map_whitelist_reference as v
from audit_game_service_player_limits import ROOT, TEST, ENGINE, SERVER, sha, import_at
from audit_map_plugin_owner_prerequisites import verify_guards
from verify_native_fps_value_parity import DUMPBIN, include_closure, verify_pe, expected_wire
from verify_sliding_door_spawn import verify_installed_ranges
from audit_map_whitelist_composition import decode, check_noncache, check_registry_absent
from verify_map_whitelist_mounted import check_cache
from verify_whitelist_path_id_enumeration import plan, cleanup_registry
from pe_image import Image

PARENT = TEST/'20261203-plugin-helper-provider2/verify-38645w45/results.json'
PIN = '2667e12efebd3a7b0e358e23b1c68d88ce7051df2f262d31428a59010f09bb5c'
FILES = ('game_module_acquisition_reference_fixture.h', 'probe_game_module_acquisition_reference.cpp',
         'build_game_module_acquisition_reference.cmd', 'verify_game_module_acquisition_reference.py')
QUERIES = ('ServerGameDLL005', 'ServerGameEnts001', 'ServerGameClients004',
           'HLTVDirector001', 'ReplayDirector001', 'ServerGameTags001')


def authenticate_registry(out):
    image = Image(SERVER)
    rows = []
    for cell in range(0x1043c2ac, 0x1043f560, 4):
        target = image.word(cell)
        if not target:
            continue
        try:
            start = image.offset(target)
        except ValueError:
            continue
        raw = image.b[start:start+21]
        if (len(raw)==21 and raw[0]==0x68 and raw[5]==0x68 and raw[10]==0xb9 and raw[15]==0xe8
                and target+20+struct.unpack_from('<i',raw,16)[0]==0x10389500 and raw[20]==0xc3):
            name, factory, node = (struct.unpack_from('<I',raw,at)[0] for at in (1,6,11))
            rows.append(dict(cell=cell,constructor=target,name=image.string(name),name_address=name,factory=factory,node=node))
    assert len(rows)==24 and len({row['node'] for row in rows})==24
    # Search all file-backed bytes for direct constructor calls. Check every
    # candidate against the fixed constructor grammar and the actual CRT table.
    calls = []
    for rva,size,raw in image.sections:
        block=image.b[raw:raw+size]
        for at in range(len(block)-4):
            if block[at]==0xe8 and image.base+rva+at+5+struct.unpack_from('<i',block,at+1)[0]==0x10389500:
                calls.append(image.base+rva+at)
    assert sorted(calls)==sorted(row['constructor']+15 for row in rows)
    queries=[]
    ranges=[('whole interface-list insertion',0x10389500,0x10389522),
            ('whole exact interface-list lookup',0x10389530,0x1038959e),
            ('whole exported factory trampoline',0x103895a0,0x103895a9),
            ('whole CRT initializer traversal',0x103f4bc9,0x103f4c60)]
    ranges += [(f"interface registration {i}",row['constructor'],row['constructor']+21) for i,row in enumerate(rows)]
    for name in QUERIES:
        matches=[row for row in rows if row['name']==name]
        if not matches:
            queries.append(dict(name=name,object=0,vtable=0,registrations=0))
            continue
        chosen=matches[-1] # Actual insertion prepends during forward traversal.
        at=image.offset(chosen['factory']); raw=image.b[at:at+6]
        assert raw[0]==0xb8 and raw[5]==0xc3
        obj=struct.unpack_from('<I',raw,1)[0]
        try: table=image.word(obj)
        except ValueError: table=0 # HLTV has a constructed BSS owner: no vptr claim.
        ranges.append((name+' whole factory',chosen['factory'],chosen['factory']+6))
        queries.append(dict(name=name,object=obj-image.base,vtable=table-image.base if table else 0,
                            registrations=len(matches),selected_constructor=hex(chosen['constructor'])))
    _,spans=verify_installed_ranges(SERVER,out/'server-registration.local.txt',ranges)
    instructions={row['address']:row['instruction'] for span in spans for row in span['instructions']}
    for address,wanted in {
        0x10389519:'mov         dword ptr ds:[107037C0h],eax',
        0x10389570:'mov         esi,dword ptr [esi+8]',
        0x1038959c:'jmp         eax',
        0x103f4c16:'mov         eax,1043C2ACh',
        0x103f4c1b:'mov         esi,1043F560h',
        0x103f4c2d:'call        eax',
        0x103f4c2f:'add         edi,4',
    }.items():assert instructions[address]==wanted,(hex(address),instructions.get(address),wanted)
    assert queries[4]['object']==0 and queries[5]['registrations']==12 and queries[5]['object']==0x5ec504
    wire=struct.pack('<I',len(rows))
    for row in reversed(rows):wire+=struct.pack('<3I',row['node']-image.base,row['factory']-image.base,row['name_address']-image.base)
    wire+=struct.pack('<I',len(queries))
    for item in queries:wire+=v.text(item['name'])+struct.pack('<2I',item['object'],item['vtable'])
    path=out/'registration-oracle.bin';path.write_bytes(wire)
    metadata=out/'registration-oracle.local.json';metadata.write_text(json.dumps(dict(registrations=rows,queries=queries),indent=2)+'\n')
    return path,queries,spans


def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve())
    assert 'game' not in str(directory.relative_to(TEST)).lower(), 'avoid earlier game token in the original CONTENTROOT path selector'
    directory.mkdir(parents=True,exist_ok=True)
    out=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(out,flush=True)
    assert sha(PARENT)==PIN;prior=json.loads(PARENT.read_text());guard=dict(prior['guarded_inputs']);assert len(guard)==8494
    guard[str(PARENT)]=PIN
    for name in FILES:include_closure(ROOT/'work'/name,guard)
    verify_guards(guard)
    oracle,queries,server_spans=authenticate_registry(out)
    _,engine_spans=verify_installed_ranges(ENGINE,out/'engine-game-module.local.txt',[
        ('whole real game module acquisition',0x101caca0,0x101caee2),
        ('whole real game module unload',0x101cb4a0,0x101cb4d5),
        ('whole module unload trampoline',0x101705c0,0x101705c9),
        ('whole OS unload wrapper',0x10252180,0x10252193),
        ('whole factory resolver',0x102521a0,0x102521ba)])
    guard[str(oracle)]=sha(oracle)
    providers=out/'providers';shutil.copytree(TEST/'20261203-path-id-crc1/verify-zsf66ybc/providers',providers)
    for path in providers.glob('*.dll'):guard[str(path)]=sha(path)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_game_module_acquisition_reference.cmd'),str(out)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (out/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
    content=(out/'build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',content,re.I),content
    exe=out/'game_module_acquisition_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b)
    listing=subprocess.run([str(DUMPBIN),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout
    (out/'imports.local.txt').write_text(listing)
    dlls=sorted({name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I)});assert dlls==['advapi32.dll','kernel32.dll']
    guard[str(exe)]=digest
    objects=[item['object'] for item in queries]
    expected=struct.pack('<I',2)+struct.pack('<11I',0,1,0x3895a0,1,4,*objects)
    expected+=struct.pack('<11I',1,0,0x3895a0,1,4,0,0,0,*objects[3:])
    expected_path=out/'expected-game.bin';expected_path.write_bytes(expected);guard[str(expected_path)]=sha(expected_path)
    execution=json.loads((TEST/'20261202-map-composition8-diagnostic/profile1/execution.local.json').read_text());runs=[]
    server_bytes=SERVER.read_bytes()
    for repeat in range(2):
        current=out/f'repeat{repeat}';current.mkdir();root=current/'fixtures';tree,parser,source,game=v.fixtures(root,1)
        combined=v.map_fixtures(root,tree,parser);(current/'parser.bin').write_bytes(parser);(current/'combined.bin').write_bytes(combined)
        module=root/'game/mod/bin/server.dll';module.parent.mkdir(parents=True,exist_ok=True);module.write_bytes(server_bytes);tree['game/mod/bin/server.dll']=server_bytes;guard[str(module)]=sha(SERVER)
        env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(current),'TMP':str(current)};entries=[key+'='+value for key,value in env.items()]
        (current/'env.bin').write_bytes(v.u(len(entries))+b''.join(v.text(s) for s in entries))
        report=current/'actual.local.json';args=list(execution['args']);args[0]=str(exe);args[1:5]=[str(providers/'engine.dll'),str(providers),str(report),str(root)];args[6:8]=[str(current/'parser.bin'),str(current/'env.bin')];args[8]='1';args[10]=str(current/'combined.bin');args.append(str(oracle))
        try:actual=subprocess.run(args,cwd=current,env=env,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        finally:cleanup_registry(report)
        (current/'stdout.local.txt').write_text(actual.stdout);(current/'stderr.local.txt').write_text(actual.stderr)
        invocation=current/'execution.local.json';invocation.write_text(json.dumps(dict(args=args,returncode=actual.returncode),indent=2)+'\n')
        assert actual.returncode==0,(repeat,actual.returncode,actual.stdout,actual.stderr[-5000:])
        data=json.loads(report.read_text());assert data['full_private_image_predicted'] and data['private_image_unmapped'] and data['registry_retired']
        check_registry_absent(report);assert v.file_tree(root)==tree
        wire=Path(str(report)+'.wire.bin');v.check_wire(wire,root,1,current,source,game)
        map_wire=Path(str(report)+'.map.bin');rows,_=decode(map_wire);check_noncache(rows);summary=check_cache(rows,plan(root))
        fps=Path(str(report)+'.fps.bin');assert fps.read_bytes()==expected_wire()
        module_wire=Path(str(report)+'.game.bin');assert module_wire.read_bytes()==expected,('whole acquisition/retirement differs from independent registration oracle',module_wire)
        for path in (report,wire,map_wire,fps,module_wire,invocation):guard[str(path)]=sha(path)
        runs.append(dict(report=str(report),sha256=sha(report),game_wire=str(module_wire),game_wire_sha256=sha(module_wire),startup_wire=str(wire),startup_sha256=sha(wire),map_wire=str(map_wire),map_sha256=sha(map_wire),fps_wire=str(fps),fps_sha256=sha(fps),states=summary))
        print('PASS real filesystem/game module acquisition/retirement plus prior startup/map/FPS states',repeat,flush=True)
    for name in ('server-registration.local.txt','engine-game-module.local.txt','registration-oracle.local.json','build.log','imports.local.txt'):
        path=out/name;guard[str(path)]=sha(path)
    verify_guards(guard)
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,wanted in deps.items():assert sha(ROOT/path)==wanted,path
    result=dict(status='VERIFIED_ORIGINAL_REAL_GAME_MODULE_ACQUISITION_AND_RETIREMENT',verified_utc=datetime.now(timezone.utc).isoformat(),
                parent_receipt=str(PARENT),parent_sha256=PIN,guarded_inputs=guard,protected_count=len(guard),
                build=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls),original_runs=2,runs=runs,
                registration_oracle=str(oracle),registration_oracle_sha256=sha(oracle),registrations=24,queries=queries,
                server_ranges=server_spans,engine_ranges=engine_spans,expected=str(expected_path),expected_sha256=sha(expected_path),
                editor_dependencies_unchanged=543,editor_rebuilt=False,
                verified=['Actual filesystem loads owned server.dll via GAMEBIN and whole101CACA0 publishes the genuine module/factory/interfaces. Whole101CB4A0 retires module and clears selected aliases.',
                          'All24 actual linked interface records agree with independently decoded CRT registration order. DuplicateTags selection, absentReplay and queried singleton/vptr identities checked without substituted factory answers.',
                          'Owned filename unchanged, actual provider executable sections preserved from pre-factory snapshot to retirement. Entire retired private engine image independently predicted, private unmap and disposable registry retirement checked.'],
                limitations=['Original x86 reference only; no native game module services or application/editor runtime equivalence claim.',
                             'Successful installed004 provider path only;003/failure branches and game Init/Shutdown not exercised. BSS HLTV object identity checked without a file-backed vptr claim.',
                             'No plugin loader/third-party plugin/whole-map invocation or disabled-tracking repair. Constructor table and complete observed registry chain are this provider context,not exhaustive indirect-call proof.'])
    receipt=out/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),build=result['build'],original_runs=2,protected_count=len(guard),editor_dependencies=543),indent=2))


if __name__=='__main__':main(sys.argv[1])
