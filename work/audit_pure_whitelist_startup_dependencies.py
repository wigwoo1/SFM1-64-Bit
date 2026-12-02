"""Read-only startup dependency evidence; this executes no original modules."""
import hashlib,json,re,sys,tempfile
from datetime import datetime,timezone
from pathlib import Path
from pe_image import Image
from verify_sliding_door_spawn import verify_installed_ranges
from audit_world_precache_dependencies import transfer

ROOT=Path(__file__).resolve().parent.parent;TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261202-whitelist-trace2/verify-imm_mt60/results.json'
PIN='b3a6f2df20af9ccf91cdb523e5949221e48448b797c688783d9b74378f83856b'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main(directory):
    directory=Path(directory).resolve();assert directory.is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix='audit-',dir=directory));print(run,flush=True)
    assert sha(PRIOR)==PIN;previous=json.loads(PRIOR.read_text());protected=dict(previous['guarded_inputs']);protected[str(PRIOR)]=PIN;protected[str(Path(__file__).resolve())]=sha(__file__)
    for b in previous['builds'].values():protected[b['executable']]=b['sha256']
    for p,h in protected.items():assert sha(p)==h,p
    engine=GAME/'bin/engine.dll';im,spans=verify_installed_ranges(engine,run/'whole-startup-dependencies.local.txt',[
      ('whole map-name whitelist helper',0x1011cf50,0x1011d1af),
      ('whole filesystem configuration startup',0x10152880,0x10152c66),
      ('whole engine interface Connect wrapper',0x101cdfc0,0x101ce0f7),
      ('whole engine Disconnect wrapper',0x101ce100,0x101ce13c)])
    for at,target in [(0x1015298a,0x10255320),(0x101529a4,0x102544f0),(0x101529aa,0x10250250),
      (0x101cdfdf,0x10261cf0),(0x101cdfea,0x10269670),(0x101cdff5,0x10043910),
      (0x101ce02a,0x100d06e0),(0x1011d167,0x101b3360)]:transfer(im,at,target)
    assert im.word(0x101ce005)==0x10643f20 and im.word(0x101cdffc)==0x10694174
    strings={hex(a):im.string(a) for a in [0x10351270,0x10351280,0x10351254,0x1035125c,0x10351220,0x103511ec]}
    assert list(strings.values())==['gameinfo.txt','ModInfo','type','singleplayer_only','Disabling whitelist file tracking in filesystem...\n','Enabling whitelist file tracking in filesystem...\n']
    installed=[]
    for folder in ['usermod','tf','tf_movies']:
        p=GAME/folder/'gameinfo.txt'
        if p.exists():
            protected[str(p)]=sha(p);values=re.findall(r'^\s*type\s+"?([^"\s]+)',p.read_text(errors='replace'),re.M|re.I)
            installed.append(dict(path=str(p),sha256=sha(p),type_entries=values))
    deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
    for p,h in deps.items():assert sha(ROOT/p)==h,p
    for p,h in protected.items():assert sha(p)==h,p
    result=dict(status='VERIFIED_STATIC_STARTUP_DEPENDENCIES_ONLY',verified_utc=datetime.now(timezone.utc).isoformat(),protected_inputs=protected,spans=spans,strings=strings,installed_gameinfo=installed,editor_dependencies_unchanged=543,editor_rebuilt=False,
      findings=['actual engine Connect calls three interface-binding stages,reads filesystem alias10694174 and assigns runtime10643F20 itself;genuine warning callback/filesystem setup and further interface requirements follow,so assigning the runtime field is not a full Connect proof',
      'actual filesystem startup loads gameinfo.txt through real KeyValues file service;only successful load reaches type query with defaultsingleplayer_only;case-insensitive equal chooses false,otherwise true for virtual178 EnableWhitelistFileTracking;failed file load does not configure tracking on this branch',
      'installed type entries are read-only observations,not proof of which search path/file the normal application selected or whether startup completed;intentional existing edits are not changed',
      'actual map-name helper consumes genuine control parent/integer,real flags190/194,two clock calls and real checksum driver;registration is now independently verified but whole wrapper still pending'],
      limitations=['static read-only instruction/string dependency audit only;no original code/modules/processes execute here;no startup success/native map/server/world/editor workflow claim'])
    receipt=run/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(receipt=str(receipt),sha256=sha(receipt),installed_gameinfo=installed,protected=len(protected),status=result['status']),indent=2))
if __name__=='__main__':main(sys.argv[1])
