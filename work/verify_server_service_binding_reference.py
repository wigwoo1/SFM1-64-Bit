"""Empty plugin discovery during genuinely acquired game-module lifetime.

An independently derived complete CRT interface list resolves duplicate names.
No game Init/Shutdown, external plugin callbacks, whole-map or native service claim.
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
from verify_game_module_acquisition_reference import authenticate_registry

PARENT = TEST/'20261203-factory-query1/verify-rsmos0r4/results.json'
PIN = '9e3429eb7f86a3e8fe10c99d4526c33e010db0c4eb96ae0d2439858313db7704'
FILES = ('server_service_binding_reference_fixture.h', 'probe_server_service_binding_reference.cpp',
         'build_server_service_binding_reference.cmd', 'verify_server_service_binding_reference.py')
QUERIES = ('ServerGameDLL005', 'ServerGameEnts001', 'ServerGameClients004',
           'HLTVDirector001', 'ReplayDirector001', 'ServerGameTags001')


def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve())
    assert 'game' not in str(directory.relative_to(TEST)).lower(), 'avoid earlier game token in the original CONTENTROOT path selector'
    directory.mkdir(parents=True,exist_ok=True)
    out=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(out,flush=True)
    assert sha(PARENT)==PIN;prior=json.loads(PARENT.read_text());guard=dict(prior['guarded_inputs']);assert len(guard)==8658
    guard[str(PARENT)]=PIN
    for name in FILES:include_closure(ROOT/'work'/name,guard)
    verify_guards(guard)
    oracle,queries,server_spans=authenticate_registry(out)
    si=Image(SERVER)
    query_names=[si.string(si.word(at)) for at in range(0x105f1d00,0x105f1ec0,8)]+['SFM64_Owned_Absent_Interface_20261203']
    assert len(query_names)==57 and query_names[:2]==['VEngineCvar007']*2
    alias_cells=[si.word(at+4)-si.base for at in range(0x105f1d00,0x105f1ec0,8)]
    assert len(set(alias_cells))==56 and all(0x6de1b0<=c<=0x6de290 for c in alias_cells)
    binding_oracle=out/'binding-oracle.bin';binding_oracle.write_bytes(v.u(56)+b''.join(v.text(n)+v.u(c) for n,c in zip(query_names,alias_cells)))
    guard[str(binding_oracle)]=sha(binding_oracle)
    _,binding_spans=verify_installed_ranges(SERVER,out/'server-binding.local.txt',[
        ('whole binding trampoline',0x1038ba50,0x1038ba59),
        ('whole service binding',0x103608c0,0x10360a09),
        ('whole service disconnect',0x10360a10,0x10360a4d)])
    present=[int(a['present']) for a in prior['runs'][0]['availability'][:56]]
    assert sum(present)==29
    records=b''.join(struct.pack('<2I',c,0) for c,exists in zip(alias_cells,present) if exists)
    binding_expected=v.u(3)
    for stage,depth,count,mask in [(0,0,0,[0]*56),(1,1,29,present),(2,0,29,[0]*56)]:
        binding_expected+=struct.pack('<3I',stage,depth,count)+struct.pack('<56I',*mask)+(records if count else b'')
    binding_expected+=struct.pack('<4I',1,1,1,56)
    (out/'expected-binding.bin').write_bytes(binding_expected);guard[str(out/'expected-binding.bin')]=sha(out/'expected-binding.bin')

    query_oracle=out/'query-names.bin';query_oracle.write_bytes(v.u(57)+b''.join(v.text(n) for n in query_names));guard[str(query_oracle)]=sha(query_oracle)
    _,query_spans=verify_installed_ranges(ENGINE,out/'query-paths.local.txt',[
        ('whole compiled engine game-facing factory',0x101caa70,0x101caae8),
        ('whole actual optional-factory getter',0x10060b10,0x10060b16),
        ('whole actual manager accessor',0x101ebd20,0x101ebd26),
        ('whole actual manager factory getter',0x102d9cc0,0x102d9cc4)])

    _,engine_spans=verify_installed_ranges(ENGINE,out/'engine-game-module.local.txt',[
        ('whole real game module acquisition',0x101caca0,0x101caee2),
        ('whole real game module unload',0x101cb4a0,0x101cb4d5),
        ('whole module unload trampoline',0x101705c0,0x101705c9),
        ('whole OS unload wrapper',0x10252180,0x10252193),
        ('whole factory resolver',0x102521a0,0x102521ba),
        ('whole plugin list purge',0x10122da0,0x10122e62),
        ('whole plugin discovery',0x10122fe0,0x10123111),
        ('whole enumeration first wrapper',0x101cb600,0x101cb667),
        ('whole enumeration next wrapper',0x101ca4b0,0x101ca4e8),
        ('whole enumeration end wrapper',0x101ca4f0,0x101ca516)])
    fs=TEST/'20261203-path-id-crc1/verify-zsf66ybc/providers/filesystem_stdio.dll'
    fsimage,fs_spans=verify_installed_ranges(fs,out/'filesystem-enumeration.local.txt',[
        ('whole public search paths',0x1000b6a0,0x1000b97b),
        ('whole search-path iterator initializer',0x1000b5e0,0x1000b69e),
        ('whole search-path iterator advance',0x1000a2c0,0x1000a356),
        ('whole path-ID exclusion predicate',0x10001210,0x1000126e),
        ('whole FindFirst wrapper',0x10001ac0,0x10001adb),
        ('whole FindFirstEx wrapper',0x10010ff0,0x1001100a),
        ('whole actual FindFirst core',0x100103d0,0x10010bdf),
        ('whole actual FindNext',0x1000fb90,0x1000fc43),
        ('whole actual FindClose',0x10010be0,0x10010c9e)])
    assert [fsimage.word(0x10048074+off) for off in (0x40,0x78,0x7c,0x84,0x88)]==[0x1000b6a0,0x10001ac0,0x1000fb90,0x10010be0,0x10010ff0]
    ei=Image(ENGINE);assert ei.word(0x104025fc)==0x10402604 and ei.word(0x10402604)==0x10349b34 and ei.word(0x1040b7e8)==0xffffffff
    assert all(ei.word(at)==0 for at in range(0x10402608,0x10402620,4))
    assert ei.string(0x10349bec)=='addons/*.vdf' and ei.string(0x10349bac)=='PluginHelpersCheck001'
    si,helper_spans=verify_installed_ranges(SERVER,out/'helper-factory.local.txt',[
        ('whole genuine helper factory',0x101d8200,0x101d8206)])
    metadata=json.loads((out/'registration-oracle.local.json').read_text())
    helper=[row for row in metadata['registrations'] if row['name']=='PluginHelpersCheck001'];assert len(helper)==1 and helper[0]['factory']==0x101d8200
    assert si.b[si.offset(0x101d8200)]==0xb8 and si.word(0x101d8201)==0x105c9754 and si.word(0x105c9754)==0x104bec00
    ins={row['address']:row['instruction'] for span in engine_spans+fs_spans for row in span['instructions']}
    for at,wanted in {
        0x10123008:'je          101230EC',0x10123109:'mov         dword ptr [esi+18h],eax',
        0x101ca4f8:'je          101CA515',0x10001ad2:'push        0',
        0x1001048f:'je          100104C7',0x1001094b:'call        10007640',
        0x10010bb8:'mov         dword ptr [eax],0FFFFFFFFh',
    }.items():assert ins[at]==wanted,(hex(at),ins.get(at),wanted)
    plugin_expected=struct.pack('<12I',1,*([1]*8),0x5c9754,0x4bec00,0xffffffff)
    (out/'expected-plugin-prefix.bin').write_bytes(plugin_expected);guard[str(out/'expected-plugin-prefix.bin')]=sha(out/'expected-plugin-prefix.bin')
    guard[str(oracle)]=sha(oracle)
    providers=out/'providers';shutil.copytree(TEST/'20261203-path-id-crc1/verify-zsf66ybc/providers',providers)
    for path in providers.glob('*.dll'):guard[str(path)]=sha(path)
    build=subprocess.run(['cmd','/c',str(ROOT/'work/build_server_service_binding_reference.cmd'),str(out)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (out/'build-console.local.txt').write_text(build.stdout+build.stderr);assert build.returncode==0,(build.returncode,build.stdout,build.stderr)
    content=(out/'build.log').read_text();assert not re.search(r'\b(?:warning|error)\b',content,re.I),content
    exe=out/'server_service_binding_reference_x86.exe';digest=verify_pe(exe,0x14c,0x10b)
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
        report=current/'actual.local.json';args=list(execution['args']);args[0]=str(exe);args[1:5]=[str(providers/'engine.dll'),str(providers),str(report),str(root)];args[6:8]=[str(current/'parser.bin'),str(current/'env.bin')];args[8]='1';args[10]=str(current/'combined.bin');args.append(str(oracle));args.append(str(query_oracle));args.append(str(binding_oracle))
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
        plugin_wire=Path(str(module_wire)+'.plugin.bin');payload=plugin_wire.read_bytes();assert payload[:48]==plugin_expected
        n=struct.unpack_from('<I',payload,48)[0];assert len(payload)==52+n and n>0
        mounts=payload[52:].decode('utf-8').split(';');assert mounts and all(mounts)
        for value in mounts:assert Path(value).resolve().is_relative_to(root.resolve()),value
        assert not any(Path(value).suffix.lower()=='.vdf' for value in tree)
        query_wire=Path(str(report)+'.queries.bin');reader=v.Reader(query_wire);assert reader.u()==57
        availability=[];misses=0
        for name in query_names:
            assert reader.text()==name
            present,provider,status,optional,accessors,getters=[reader.u() for _ in range(6)]
            assert present in (0,1) and status==(0 if present else 1)
            assert provider<12 if present else provider==0xffffffff
            assert (optional,accessors,getters)==((0,0,0) if present else (2,2,2))
            if not present:misses+=1
            availability.append(dict(name=name,present=bool(present),provider_index=provider if present else None))
        assert [reader.u() for _ in range(4)]==[114,misses*2,misses*2,misses*2]
        assert availability[0]['present'] and availability[1]['present'] and not availability[-1]['present']
        assert reader.at==len(reader.b)
        if runs:assert availability==runs[0]['availability']
        binding_wire=Path(str(module_wire)+'.binding.bin');assert binding_wire.read_bytes()==binding_expected,('actual binder history/retirement differs from independent prediction',binding_wire)
        for path in (report,wire,map_wire,fps,module_wire,plugin_wire,query_wire,binding_wire,invocation):guard[str(path)]=sha(path)
        runs.append(dict(binding_wire=str(binding_wire),binding_sha256=sha(binding_wire),query_wire=str(query_wire),query_sha256=sha(query_wire),availability=availability,plugin_wire=str(plugin_wire),plugin_sha256=sha(plugin_wire),discovery_roots=mounts,report=str(report),sha256=sha(report),game_wire=str(module_wire),game_wire_sha256=sha(module_wire),startup_wire=str(wire),startup_sha256=sha(wire),map_wire=str(map_wire),map_sha256=sha(map_wire),fps_wire=str(fps),fps_sha256=sha(fps),states=summary))
        print('PASS genuine server56row binding/29alias history/retirement,114factoryqueries and all previous checks',repeat,flush=True)
    for name in ('server-registration.local.txt','engine-game-module.local.txt','query-paths.local.txt','server-binding.local.txt','filesystem-enumeration.local.txt','helper-factory.local.txt','registration-oracle.local.json','build.log','imports.local.txt'):
        path=out/name;guard[str(path)]=sha(path)
    verify_guards(guard)
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,wanted in deps.items():assert sha(ROOT/path)==wanted,path
    result=dict(status='VERIFIED_ORIGINAL_SERVER_SERVICE_BINDING_HISTORY_AND_RETIREMENT',verified_utc=datetime.now(timezone.utc).isoformat(),
                parent_receipt=str(PARENT),parent_sha256=PIN,guarded_inputs=guard,protected_count=len(guard),
                build=dict(executable=str(exe),sha256=digest,warnings=0,direct_imports=dlls),original_runs=2,runs=runs,
                registration_oracle=str(oracle),registration_oracle_sha256=sha(oracle),registrations=24,queries=queries,
                server_ranges=server_spans,engine_ranges=engine_spans,filesystem_ranges=fs_spans,helper_ranges=helper_spans,query_ranges=query_spans,query_names=query_names,binding_ranges=binding_spans,binding_alias_cells=alias_cells,expected=str(expected_path),expected_sha256=sha(expected_path),
                editor_dependencies_unchanged=543,editor_rebuilt=False,
                verified=['Actual server1038BA50/103608C0 binds56table rows through real101CAA70 while genuinely acquired server module lives.29successful aliases/history records,depth1;actual10360A10 clears borrowed aliases/depth while retaining29history records. Whole admitted history/alias window independently predicted from provider inputs before mutation. One real module lifetime;no manual alias/history seeding.',
                          'All56independently parsed service names plus absent sentinel queried through whole101CAA70 with actual providers and both status forms;114calls per child. Exact live null-fallback state asserted before/everyquery,actual getter path counts and provider pointer identities checked. Manager window unchanged;full retired image independently unchanged.',
                          'Whole10122FE0 executes empty-vector purge and genuine unrestricted FindFirst(no matches),then actual game factory helper acquisition and original store; no matched/next-file branch. Shared handle returns invalid. All discoverable ordinary roots owned;fixtures have no VDF descriptors.',
                          'Borrowed helper remains a numeric stale alias after original module unload;never dereferenced then. Full independent retired-image prediction includes this exact original store.',
                          'Actual filesystem loads owned server.dll via GAMEBIN and whole101CACA0 publishes the genuine module/factory/interfaces. Whole101CB4A0 retires module and clears selected aliases.',
                          'All24 actual linked interface records agree with independently decoded CRT registration order. DuplicateTags selection, absentReplay and queried singleton/vptr identities checked without substituted factory answers.',
                          'Owned filename unchanged, actual provider executable sections preserved from pre-factory snapshot to retirement. Entire retired private engine image independently predicted, private unmap and disposable registry retirement checked.'],
                limitations=['Original x86 reference only; no native game module services or application/editor runtime equivalence claim.',
                             'Single factory and initial zero-history binding/one disconnect only;no full game Init/Shutdown or repeat/nonzero rebinding. Populated optional factories excluded by real live checks. Successful installed004 path only;003/failure branches not exercised. BSS HLTV object identity checked without a file-backed vptr claim.',
                             'Empty-discovery path only;no third-party plugin callbacks/whole-map invocation or disabled-tracking repair. Constructor table and complete observed registry chain are this provider context,not exhaustive indirect-call proof.'])
    receipt=out/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),build=result['build'],original_runs=2,protected_count=len(guard),editor_dependencies=543),indent=2))


if __name__=='__main__':main(sys.argv[1])
