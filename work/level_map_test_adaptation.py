"""Named successful map ownership/shutdown profile; accepted inputs stay frozen."""
from pathlib import Path
import struct
from public_rules_creation_test_adaptation import replace_once
from combined_preentity_test_adaptation import reference_source as previous_reference,owned_source as previous_owned,REFERENCE_DISPATCH,OWNED_DISPATCH
ROOT=Path(__file__).resolve().parent
PIN_LINE=" TEST/'20261201-combined-preentity1/verify-uzpa5725/results.json':'89c85ba7f684c6b7770c66aea7adf76b9f6e2a7f7ac3fcefe1727ab7477e95ac'"

def reference_source():
    text=replace_once(previous_reference(),'#include "combined_preentity_reference_observation_fixture.h"','#include "level_map_reference_observation_fixture.h"')
    body=r'''
 {std::ofstream mapStates(std::string(argv[5])+".map-states.bin",std::ios::binary),mapCalls(std::string(argv[5])+".preentity.bin",std::ios::binary);require(bool(mapStates)&&bool(mapCalls),"actual map streams open");LevelMapReferenceObservation maps(inherited,started);maps.run(recordingObserver,mapStates,mapCalls);mapStates.close();mapCalls.close();require(bool(mapStates)&&bool(mapCalls),"actual map streams close");}
'''
    return '// TEST ONLY complete successful map-copy and genuine shutdown wrappers.\n'+replace_once(text,REFERENCE_DISPATCH,body)

def owned_source():
    text=replace_once(previous_owned(),'#include "source_initialized_final_rules_candidate.h"','#include "source_level_map_lifecycle_candidate.h"')
    text=replace_once(text,'using Services=SourceStartedFinalRulesServicesCandidate<Systems>;','using Services=SourceLevelMapServicesCandidate<Systems>;')
    text=replace_once(text,'#include "combined_preentity_owned_observation_fixture.h"','#include "level_map_owned_observation_fixture.h"')
    body=r'''
 {std::ofstream mapStates(std::string(argv[4])+".map-states.bin",std::ios::binary),mapCalls(std::string(argv[4])+".preentity.bin",std::ios::binary);require(bool(mapStates)&&bool(mapCalls),"native map streams open");LevelMapOwnedObservation maps(started,*rules,frames);maps.run(mapStates,mapCalls);mapStates.close();mapCalls.close();require(bool(mapStates)&&bool(mapCalls),"native map streams close");}
'''
    return '// TEST ONLY actual owned map lifecycle with authoritative config/root state.\n'+replace_once(text,OWNED_DISPATCH,body)

def build_reference_source():
    return (ROOT/'build_combined_preentity_reference.cmd').read_text().replace('probe_combined_preentity_reference','probe_level_map_reference').replace('combined_preentity_reference_x86','level_map_reference_x86')

def build_owned_source():
    return (ROOT/'build_combined_preentity_owned.cmd').read_text().replace('probe_combined_preentity_owned','probe_level_map_owned').replace('combined_preentity_owned_x64','level_map_owned_x64')

def dispatch_oracle():
    rows=[]
    for kind,root in [(2,1),(2,2),(2,1),(2,2),(3,2),(3,1),(4,2),(4,1)]:
        depth=[0,0,0]
        for section in range(3):rows.append((0,section+1,*depth));depth[section]+=1
        rows.append((kind,root,*depth))
        for section in range(3):rows.append((1,section+1,*depth));depth[section]-=1
        assert depth==[0,0,0]
    assert len(rows)==56
    return b''.join(struct.pack('<5I',*row) for row in rows)

def map_oracle():
    out=bytearray();names=[b'owned_map\0',b'owned_second\0'];history=[(0,1,10),(1,1,10),(0,2,13),(1,2,13)]
    def put(*values):out.extend(struct.pack('<'+'I'*len(values),*values))
    for phase in range(7):
        identity=[0,1,1,2,2,2,0][phase];owned=names[identity-1] if identity else b''
        put(phase,identity,len(owned));out.extend(owned);put(int(phase==5),0 if not phase else 1 if phase<3 else 2)
        for i in range(2):put(int(phase>=([1,3][i])),int(phase in ([1,2] if i==0 else [3,4,5])),len(names[i]) if phase>=([1,3][i]) else 0)
        count=[0,1,1,3,3,3,4][phase];put(count)
        for row in history[:count]:put(*row)
        for _ in range(3):put(0,([7,9,9,11,11,13,15][phase]<<16)|6)
        for i,name in enumerate(names):
            caller=bytearray([0xaf]*64);caller[16:16+len(name)]=name
            if phase>=([2,4][i]):caller[16]=ord('X' if i==0 else 'Y')
            out.extend(caller)
    return bytes(out)

def authenticate_map(run):
    from verify_sliding_door_spawn import verify_installed_ranges
    from verify_entity_list_initialize import imported_service
    image,spans=verify_installed_ranges(Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/tf/bin/server.dll'),run/'whole-map-services.local.txt',[
      ('whole level map-copy wrapper',0x101634a0,0x101634e7),('whole reverse primary callback dispatcher',0x10163440,0x1016347d),
      ('whole shutdown-pre wrapper',0x10163500,0x1016350c),('whole shutdown-post plus map retirement',0x10163510,0x1016353a),
      ('whole virtual18 adapter',0x10163310,0x10163316),('whole virtual1C adapter',0x10163350,0x10163356),
      ('whole config shutdown-pre setter',0x1015c930,0x1015c935),('whole config shutdown-post setter',0x1015c940,0x1015c945),
      ('whole allocator release wrapper',0x10173400,0x10173418),('whole allocator allocation wrapper',0x101734e0,0x101734f8),
      ('whole map length',0x10381560,0x1038157c),('whole bounded string wrapper',0x10381bc0,0x10381be7),
      ('whole bounded byte string copy',0x103f1da0,0x103f1ec4)])
    assert [image.word(0x1049c31c+i) for i in (0x10,0x18,0x1c)]==[0x1002ac90,0x1015c930,0x1015c940]
    assert [image.word(0x10506404+i) for i in (0x10,0x18,0x1c)]==[0x1002ac90]*3
    allocator=imported_service(image,0x1043c254);assert allocator['module']=='tier0.dll' and 'g_pMemAlloc' in allocator['symbol'],allocator
    return dict(spans=spans,allocator=allocator)

def common_verifier(text,kind):
    # All accepted construction/Init/lifetime checks are kept. Only named
    # sources, map-state stream and independently authored tag evolution differ.
    text=text.replace('verify_combined_preentity_reference','verify_level_map_reference').replace('verify_combined_preentity_owned','verify_level_map_owned')
    text=text.replace('probe_combined_preentity_reference','probe_level_map_reference').replace('probe_combined_preentity_owned','probe_level_map_owned')
    text=text.replace('build_combined_preentity_reference','build_level_map_reference').replace('build_combined_preentity_owned','build_level_map_owned')
    text=text.replace('combined_preentity_reference_x86','level_map_reference_x86').replace('combined_preentity_owned_x64','level_map_owned_x64')
    text=text.replace('from combined_preentity_test_adaptation import ','from level_map_test_adaptation import ')
    text=replace_once(text,'build_owned_source as build_source,dispatch_oracle' if kind=='owned' else 'build_reference_source as build_source,dispatch_oracle',
      ('build_owned_source as build_source,' if kind=='owned' else 'build_reference_source as build_source,')+'dispatch_oracle,map_oracle,authenticate_map')
    text=replace_once(text,"'preentity':dispatch_oracle()}","'preentity':dispatch_oracle(),'map-states':map_oracle()}")
    text=replace_once(text,"compare(str(wire)+'.preentity.bin',streams['preentity'])","compare(str(wire)+'.preentity.bin',streams['preentity']);compare(str(wire)+'.map-states.bin',streams['map-states'])")
    text=text.replace('8independent streams','9independent streams').replace('match8independently authored streams','match9independently authored streams')
    text=replace_once(text,"'combined_preentity_test_adaptation.py'):visit", "'combined_preentity_test_adaptation.py','level_map_test_adaptation.py','level_map_observation_test_fixture.h','level_map_"+kind+"_observation_fixture.h'):visit")
    text=replace_once(text,"verified=['", "verified=['whole map-copy wrapper twice,actual free-before-allocate,independent copied bytes/NUL/exact10and13byte owners and caller mutations;actual reverse pre/post shutdown with config flag1then0 and mapNULL;56callback/cache events plus7map states','")
    text=replace_once(text,"limitations=['", "limitations=['successful distinct nonempty caller-owned map bytes only;original allocation failure/alias/embedded-NUL/restart/mutation/concurrency behavior unverified;native rejects unsupported inputs and is not a transactional replacement contract','")
    text=text.replace('higher-level map-copy wrapper101634A0/world/standard entities/model loading are deliberately outside this gate;','whole world/standard entities/model loading remain outside this gate;')
    text=text.replace('actual systems.levelPreEntity dispatches real config/final callbacks through saved-delegated observation wrappers;14actual section/callback entries match original and independent280byte oracle;all3sections finish tag9/free6/depth0','actual levelPreEntity twice followed by actual reverse shutdown-pre/post;56section/callback entries match independent1120byte oracle;all3sections finish tag15/free6/depth0')
    text=text.replace('actual cached-count dispatcher10163360 via1039F6C0 executes both installed config/final virtual10 RETs inside real3section cache scopes;14entry280byte independent trace and post-dispatch tag9 checked','whole map wrapper reaches cached-count forward dispatcher twice;actual reverse cleanup reaches config+44set/clear and final RETs;56entry1120byte trace plus independent owned-map states checked')
    text=text.replace('no production candidates modified;temporary native callback/cache observation bindings restored before all existing state/cleanup checks','new named native level-map candidate/services extension;frozen candidates unchanged;temporary observation bindings restored before remaining state/cleanup checks')
    return text

def verifier_reference_source():
    text=common_verifier((ROOT/'verify_combined_preentity_reference.py').read_text(),'reference')
    text=replace_once(text,"TEST/'20261201-native-final-rules-init1/verify-125qqlrb/results.json':'ce1a385afa7064f36656ad912439aa3c692ad332d0b1df89c094da48e6090af7'}", "TEST/'20261201-native-final-rules-init1/verify-125qqlrb/results.json':'ce1a385afa7064f36656ad912439aa3c692ad332d0b1df89c094da48e6090af7',\n"+PIN_LINE+'}')
    text=replace_once(text,'((9 if phase>=3 else 7 if phase else 6)<<16)|6','((15 if phase>=3 else 7 if phase else 6)<<16)|6')
    text=replace_once(text,'    evidence=authenticate(run);dispatch_evidence=dispatch_authenticate(run)','    map_evidence=authenticate_map(run)\n    evidence=authenticate(run);dispatch_evidence=dispatch_authenticate(run)')
    text=replace_once(text,'static_evidence=evidence,','map_evidence=map_evidence,static_evidence=evidence,')
    return text.replace('VERIFIED_BOUNDED_ORIGINAL_COMBINED_PREENTITY_NATIVE_PENDING','VERIFIED_BOUNDED_ORIGINAL_LEVEL_MAP_OWNERSHIP_NATIVE_PENDING')

def verifier_owned_source():
    text=common_verifier((ROOT/'verify_combined_preentity_owned.py').read_text(),'owned')
    text=replace_once(text,"PINNED=TEST/'20261201-native-final-rules-init1/verify-125qqlrb/results.json'\nPIN='ce1a385afa7064f36656ad912439aa3c692ad332d0b1df89c094da48e6090af7'", "PINNED=TEST/'20261201-combined-preentity1/verify-uzpa5725/results.json'\nPIN='89c85ba7f684c6b7770c66aea7adf76b9f6e2a7f7ac3fcefe1727ab7477e95ac'")
    text=replace_once(text,'    image,spans=verify_installed_ranges(', '    map_evidence=authenticate_map(run)\n    image,spans=verify_installed_ranges(')
    text=replace_once(text,'static_spans=spans,','map_evidence=map_evidence,static_spans=spans,')
    return text.replace('VERIFIED_BOUNDED_NATIVE64_COMBINED_CONFIG_FINAL_PREENTITY_DISPATCH','VERIFIED_BOUNDED_NATIVE64_LEVEL_MAP_OWNERSHIP_AND_REAL_SHUTDOWN')

if __name__=='__main__':
    for name,body in [('probe_level_map_reference.cpp',reference_source()),('probe_level_map_owned.cpp',owned_source()),('build_level_map_reference.cmd',build_reference_source()),('build_level_map_owned.cmd',build_owned_source()),('verify_level_map_reference.py',verifier_reference_source()),('verify_level_map_owned.py',verifier_owned_source())]:
        p=ROOT/name;assert not p.exists(),str(p);p.write_text(body)
