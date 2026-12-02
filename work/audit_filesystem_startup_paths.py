"""Read-only whole search-path/startup dependency audit; no original execution."""
import hashlib,json,re,sys,tempfile
from pathlib import Path
from datetime import datetime,timezone
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from audit_world_precache_dependencies import transfer
ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
ENGINE=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game/bin/engine.dll')
PRIOR=TEST/'20261202-map-controls2/verify-1zdyndst/results.json'
PIN='8378915dcfd2fc6659005ada72c83fc3df9bdd5b0d07bc5bc1799f4252d24c8e'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='audit-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;prior=json.loads(PRIOR.read_text());protected=dict(prior['guarded_inputs']);protected[str(PRIOR)]=PIN
    for b in prior['builds'].values():protected[b['executable']]=b['sha256']
    protected[str(Path(__file__).resolve())]=sha(__file__)
    for p,h in protected.items():assert sha(p)==h,p
    im,spans=verify_installed_ranges(ENGINE,run/'whole-startup-paths.local.txt',[
      ('whole outer filesystem startup',0x10152880,0x10152c66),
      ('whole search context constructor',0x101718b0,0x101718bd),
      ('whole CRT-backed document loader',0x10171fc0,0x101720c7),
      ('whole gameinfo path and section loader',0x101720d0,0x101721f4),
      ('whole filesystem search-path setup',0x10172200,0x10172912)])
    transfers=[(0x1015289e,0x101718b0),(0x1015294b,0x10172200),(0x10172247,0x101720d0),
      (0x10172142,0x10171fc0),(0x10171fd1,0x102e0621),(0x10172095,0x10256060),
      (0x10172182,0x102531f0),(0x1017218f,0x10253a70),(0x1015298a,0x10255320),
      (0x101529a4,0x102544f0),(0x101529aa,0x10250250)]
    for at,target in transfers:transfer(im,at,target)
    strings={hex(a):im.string(a) for a in [0x1031c4c4,0x103369d8,0x103511e0,0x10351270,
      0x103511d0,0x10354ecc,0x10350fc0,0x10354d54,0x10354d7c,0x10351254,0x1035125c]}
    assert list(strings.values())==['rb','FileSystem','SearchPaths','gameinfo.txt','|gameinfo_path|',
      '|all_source_engine_paths|','-game',';symsrv*symsrv.dll*\\\\perforce\\symbols','-AdditionalPDBSearchPath','type','singleplayer_only']
    assert im.b[im.offset(0x10152950):im.offset(0x10152950)+2]==bytes([0x6a,0x24]),'outer falls through to allocation without checking setup EAX'
    assert im.word(0x10152925)==0x10643f20 and im.word(0x1015293a)==0x10645498
    symbol=imported_service(im,0x1031a60c);assert symbol['symbol']=='SetStackTranslationSymbolSearchPath'
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for p,h in deps.items():assert sha(ROOT/p)==h,p
    for p,h in protected.items():assert sha(p)==h,p
    result=dict(status='VERIFIED_STATIC_WHOLE_FILESYSTEM_SEARCH_STARTUP_DEPENDENCIES_ONLY',checked_utc=datetime.now(timezone.utc).isoformat(),guarded_inputs=protected,spans=spans,strings=strings,symbol_path_import=symbol,editor_dependencies_unchanged=543,editor_rebuilt=False,
      findings=[
       'outer10152880 constructs search context:game-directory argument or genuine10645498 fallback at+0,optional language+4,real runtime filesystem10643F20 at+8;context constructor itself does NOT initialize+8',
       'whole10172200 first validates filesystem and game-directory pointers,then whole101720D0 resolves gameinfo.txt and calls whole10171FC0;that loader passes actual rb mode to engine CRT entry102E0621,reads temporary owned buffer,and calls genuine KeyValues LoadFromBuffer10256060',
       'first parsed document must have FileSystem and SearchPaths sections;missing sections take real diagnostic/error paths and parsed-owner cleanup;search entries interpret gameinfo_path/all_source_engine_paths before actual filesystem virtual28 AddSearchPath calls',
       'outer ignores returned search-setup status and immediately allocates another ModInfo;its second gameinfo.txt load uses real filesystem service with null path ID,then selects tracking from type/defaultsingleplayer_only;test must observe successful setup and both selected files independently,not infer them from enabled tracking',
       'search setup consumes actual CommandLine options and real FS path methods;its tail composes PDB search paths and calls actual tier0 SetStackTranslationSymbolSearchPath,not a generic process PATH/environment setter;configured symbol-server suffix references network UNC,not evidence any network access occurs here'],
      next_gate='execute whole10171FC0 with disposable D-only files and genuine CRT/file OS services,real parser/symbol ownership and complete cleanup;then whole101720D0 and search setup with actual typed context/provider paths before outer tracking startup',
      limitations=['STATIC ONLY:no original modules or code executed,no new compiler/runtime test or native implementation;transitive CRT file entry/OS bindings,actual command-line/game-root selection,success/failure lifecycle and native equivalence remain unverified',
       'do not patch search status/skip helpers/filter file reads/use a conditional tail as whole startup;no full native map/server/world/editor compatibility claim'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),protected=len(protected),status=result['status']),indent=2))
if __name__=='__main__':main(sys.argv[1])
