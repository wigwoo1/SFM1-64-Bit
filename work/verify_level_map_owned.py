# New bounded actual combined pre-entity dispatch profile.
# New actual native final Init profile;prior setup and protections retained.
"""Full independently owned native64 started-public final rules lifetime gate."""
import hashlib,json,re,struct,subprocess,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from started_rules_owner_test_adaptation import candidate_source,fixture_source
from level_map_test_adaptation import owned_source as probe_source,build_owned_source as build_source,dispatch_oracle,map_oracle,authenticate_map
from verify_public_rules_creation_owned import source_guards
from verify_level_map_reference import primary_oracle,started_oracle,init_state_oracle,init_call_oracle
from verify_public_rules_creation_reference import publication_oracle
from verify_unified_final_rules_reference import service_oracle,team_oracle,compare
from verify_composed_base_voice import verify_pe
from verify_sliding_door_spawn import verify_installed_ranges
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent.parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PINNED=TEST/'20261201-combined-preentity1/verify-uzpa5725/results.json'
PIN='89c85ba7f684c6b7770c66aea7adf76b9f6e2a7f7ac3fcefe1727ab7477e95ac'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));print(run,flush=True);protected=source_guards()
    assert sha(PINNED)==PIN;protected[str(PINNED)]=PIN;pinned=json.loads(PINNED.read_text());assert sha(pinned['native']['executable'])==pinned['native']['executable_sha256']
    for path,wanted in pinned['guarded_inputs'].items():assert sha(path)==wanted,path;assert path not in protected or protected[path]==wanted,path;protected[path]=wanted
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
    for name in ('source_started_public_rules_owner_candidate.h','started_public_rules_owned_test_fixture.h','started_public_rules_owned_observation_fixture.h','started_rules_owner_test_adaptation.py','probe_level_map_owned.cpp','build_level_map_owned.cmd','verify_level_map_owned.py','source_initialized_final_rules_candidate.h','final_rules_init_owned_observation_fixture.h','final_rules_init_owned_test_adaptation.py','combined_preentity_owned_observation_fixture.h','combined_preentity_test_adaptation.py','level_map_test_adaptation.py','level_map_observation_test_fixture.h','level_map_owned_observation_fixture.h'):visit(ROOT/'work'/name)
    for name,body in [('source_started_public_rules_owner_candidate.h',candidate_source()),('started_public_rules_owned_test_fixture.h',fixture_source()),('probe_level_map_owned.cpp',probe_source()),('build_level_map_owned.cmd',build_source())]:assert (ROOT/'work'/name).read_text()==body,name
    # Whole installed methods/actual final virtual slots, no generic-callback
    # assumption and no original output promoted to expected native data.
    map_evidence=authenticate_map(run)
    image,spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'final-system-callbacks.local.txt',[
      ('whole final Init thunk',0x101505e0,0x101505f0),('whole known pre-entity/post-create RET',0x1002ac90,0x1002ac91)])
    assert image.word(0x10506404+4)==0x101505e0 and image.word(0x10506404+0x10)==image.word(0x10506404+0x204)==0x1002ac90
    reference=subprocess.run([sys.executable,str(ROOT/'work/verify_level_map_reference.py'),str(run/'reference')],cwd=ROOT,capture_output=True,text=True,timeout=360)
    (run/'reference-build-console.local.txt').write_text(reference.stdout+reference.stderr);assert reference.returncode==0,(reference.returncode,reference.stdout,reference.stderr)
    match=re.search(r'\{\s*"receipt"\s*:',reference.stdout);assert match,reference.stdout;report=json.loads(reference.stdout[match.start():]);reference_receipt=Path(report['receipt']);ref=json.loads(reference_receipt.read_text())
    assert sha(reference_receipt)==report['sha256'] and sha(ref['executable'])==ref['executable_sha256'] and ref['warnings']==0 and len(ref['runs'])==2
    primary,labels=primary_oracle();publication,publication_labels=publication_oracle();service=service_oracle();started=started_oracle();whole,_=team_oracle();marker=lambda profile:struct.pack('<5I',0,0,profile,0,0xe102)
    a=whole.find(marker(1));b=whole.find(marker(2));assert 0<a<b;teams=whole[a:b];streams={'primary':primary,'services':service,'teams':teams,'publication':publication,'started':started,'init-states':init_state_oracle(primary,labels),'init-calls':init_call_oracle(),'preentity':dispatch_oracle(),'map-states':map_oracle()}
    for name,value in streams.items():assert hashlib.sha256(value).hexdigest()==ref['expected'][name]['sha256'];(run/f'expected-{name}.bin').write_bytes(value)
    owned=run/'owned';owned.mkdir();build=subprocess.run(['cmd','/c',str(ROOT/'work/build_level_map_owned.cmd'),str(owned)],cwd=ROOT,capture_output=True,text=True,timeout=300)
    (owned/'build-console.local.txt').write_text(build.stdout+build.stderr);log=(owned/'build.log').read_text() if (owned/'build.log').exists() else '';assert build.returncode==0,(build.returncode,log);assert not re.search(r'\b(?:warning|error)\b',log,re.I),log
    exe=owned/'level_map_owned_x64.exe';executable_digest=verify_pe(exe,0x8664,0x20b)
    imports=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True,timeout=60).stdout;(owned/'imports.local.txt').write_text(imports)
    dlls=[name.lower() for name in re.findall(r'^\s+([\w.-]+\.dll)\s*$',imports,re.M|re.I)];assert dlls==['kernel32.dll'],dlls
    raw=exe.read_bytes().lower();assert all(name not in raw for name in (b'engine.dll',b'server.dll',b'tier0.dll',b'vstdlib.dll',b'datacache.dll',b'filesystem_stdio.dll'))
    runs=[]
    for repeat in range(2):
        wire=owned/f'states-{repeat}.bin';p=subprocess.run([str(exe),'-','-',str(reference_receipt.parent/'files'),str(wire)],cwd=owned,capture_output=True,text=True,timeout=120,creationflags=0x08000000)
        (owned/f'run-{repeat}.stdout.local.txt').write_text(p.stdout);(owned/f'run-{repeat}.stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr,str(run))
        actual_report=json.loads(p.stdout);owner_size=actual_report.pop('native_owner_bytes');table_size=actual_report.pop('native_table_bytes');assert owner_size>0 and table_size>0
        assert actual_report==dict(passed=True,reference_owner_wire_bytes=2316,teams=4,subscriptions=5,commands_dispatched=6,config_opens=4,recorder_calls=10,unsupported_rejections=10,public_rejections=16,table_rejections=13,factory_calls=1,post_create_calls=1,initialization_rejections=2),actual_report
        compare(wire,primary,labels);compare(str(wire)+'.services.bin',service);compare(str(wire)+'.teams.bin',teams);compare(str(wire)+'.publication.bin',publication,publication_labels);compare(str(wire)+'.started.bin',started);compare(str(wire)+'.init-states.bin',streams['init-states']);compare(str(wire)+'.init-calls.bin',streams['init-calls']);compare(str(wire)+'.preentity.bin',streams['preentity']);compare(str(wire)+'.map-states.bin',streams['map-states'])
        outputs={name:sha(wire if name=='primary' else str(wire)+'.'+name+'.bin') for name in streams};runs.append(dict(repeat=repeat,result=actual_report,native_owner_bytes=owner_size,native_table_bytes=table_size,outputs=outputs));print(f'PASS native actual started public rules repeat{repeat}:9independent streams,both actual root callbacks/cache scopes and full Init/lifecycle',flush=True)
    for path,wanted in protected.items():assert sha(path)==wanted,path
    for path,wanted in ref['guarded_inputs'].items():assert sha(path)==wanted,path
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for path,wanted in deps.items():assert sha(ROOT/path)==wanted,path
    assert sha(exe)==executable_digest;protected.update(ref['guarded_inputs']);protected[str(reference_receipt)]=sha(reference_receipt)
    result=dict(status='VERIFIED_BOUNDED_NATIVE64_LEVEL_MAP_OWNERSHIP_AND_REAL_SHUTDOWN',verified_utc=datetime.now(timezone.utc).isoformat(),native=dict(executable=str(exe),executable_sha256=executable_digest,warnings=0,direct_imports=dlls),reference=dict(receipt=str(reference_receipt),sha256=sha(reference_receipt),executable=ref['executable'],executable_sha256=ref['executable_sha256']),runs=runs,guarded_inputs=protected,map_evidence=map_evidence,static_spans=spans,streams={name:dict(bytes=len(value),sha256=hashlib.sha256(value).hexdigest()) for name,value in streams.items()},editor_dependencies_unchanged=543,editor_rebuilt=False,
      verified=['whole map-copy wrapper twice,actual free-before-allocate,independent copied bytes/NUL/exact10and13byte owners and caller mutations;actual reverse pre/post shutdown with config flag1then0 and mapNULL;56callback/cache events plus7map states','actual levelPreEntity twice followed by actual reverse shutdown-pre/post;56section/callback entries match independent1120byte oracle;all3sections finish tag15/free6/depth0','new named native level-map candidate/services extension;frozen candidates unchanged;temporary observation bindings restored before remaining state/cleanup checks','actual registered derived native Init forwards force-true through typed skill helper and returns true only after real controls/config/queue execution;full actual owner/context/root/function identities','native Init consumes pending listen/map then second skill file,6commands/4files/10recording hooks/3finalticks and unchanged processed-entry/root/whole-owner data match original','unconstructed and repeated Init refuse before side-effect replay;39prior final/public/table refusals retained','fresh strict original x86 and independent native x64 builds;zero warnings,two complete runs each match9independently authored streams','one actual native membership policy borrows configRoot and final base.root;native services contain no shadow pre-start systems or root copies','actual native config constructor defers then actual startup holds3frames and initializes config;full public/factory construction later immediately registers actual per-frame final owner','public typed registry/table/factory/post-create and whole config/voice/team/event/queue/control lifetime behavior match original;13table+16public+10final refusals preserved','actual rules destructor unregisters before owner deletion;config remains until service retirement;both collections/cache owners retire after roots;all guarded voice/table/cache/section/frame/collection/team/event storage balances','same native width above4GiB for actual owners/root/context/function/table/listener bindings;PE32+/asInvoker/8MiB/directKERNEL32only;no original-runtime inputs/imports/DLL names','prior accepted candidates/probes/receipts remain unchanged,543editor dependencies intact'],
      limitations=['successful distinct nonempty caller-owned map bytes only;original allocation failure/alias/embedded-NUL/restart/mutation/concurrency behavior unverified;native rejects unsupported inputs and is not a transactional replacement contract','whole world/standard entities/model loading remain outside this gate;full application/editor integration still pending;fresh controlled clock0/free-edict1/default controls/authored files/5schema domain,not arbitrary SFM behavior','one direct late Init after public creation and before deferred command execution verified;general repeated/restart/failed Init behavior remains outside domain and repeated native calls deliberately reject','known preEntity/post-create are installed RET leaves;general callbacks,initialization retry/replacement/failure/concurrent mutation not verified;observer callbacks are optional native test instrumentation,not original C++ABI','native3generic empty sections prove actual resource/frame forwarding,not original model-specific native clients/complete MDLCache;original uses3genuine empty model-owned sections','construction failure after side effects is not claimed transactional;partial team/entity ownership rollback and complete world/standard entities/derived Spawn remain unverified','native logical data/sizeof differ from original C++ABI;wire normalization is observation only,not object-layout equivalence;original declared raw team/engine record boundaries retained'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),native_executable=str(exe),native_sha256=sha(exe),protected=len(protected)),indent=2))

if __name__=='__main__':main(sys.argv[1])
