"""Whole voice helper, ownership and public concept-identifier provenance."""
from pathlib import Path
import re,hashlib
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
SDK=Path('D:/SFM64-development-tests/20261129-voice-conversion')
PINS={'cpp':'901fc3e32ce01ccaec0fd5fc8c7c7c6a58c4a15f693e1b6f4fa47814a9e84504','h':'31e5e79b5f594c7c1cec10b11fa2ec485b1b8a1e268575cd6f3f672bd549411b'}

def catalog():
 for suffix,pin in PINS.items():assert hashlib.sha256((SDK/('public-sdk-'+suffix+'.txt')).read_bytes()).hexdigest()==pin
 source=(SDK/'public-sdk-cpp.txt').read_text();names=re.findall(r'"(TLK_[^"]+)"',source[source.index('g_pszMPConcepts'):].split('};')[0])[:63];assert len(names)==63;return names

def audit_commands(run):
 image,spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'voice-command-reference.local.txt',[
 ('whole voice loader',0x1017a8a0,0x1017aaaf),('whole concept lookup',0x10178f10,0x10178f48),
 ('whole menu append/insertion',0x1017a470,0x1017a4e5),('whole menu storage growth',0x10199bb0,0x10199c43),('whole item storage growth',0x101798c0,0x10179955),
 ('whole nested clear',0x1019d510,0x1019d5a4),('whole nested storage retirement',0x1019d7e0,0x1019d83f),
 ('whole first-child getter',0x10383020,0x10383027),('whole next-peer getter',0x10383030,0x10383037),('whole integer getter',0x10383c40,0x10383ca0),('whole named lookup',0x10383a90,0x10383bf7),
 ('whole string getter',0x10384990,0x10384bbe),('whole bounded activity copy',0x10381bc0,0x10381be6),('whole actual CRT strncpy',0x103f1da0,0x103f1ec4)])
 tier,tier_spans=verify_installed_ranges(GAME/'bin/tier0.dll',run/'voice-warning-reference.local.txt',[('whole actual Warning',0x100043e0,0x100044a3)])
 names=catalog();installed=[image.string(image.word(0x105bbf88+4*i)) for i in range(63)];assert names==installed
 owned=(Path(__file__).parent/'source_voice_concepts_candidate.h').read_text();assert re.findall(r'"(TLK_[^"]+)"',owned)==names
 warning=imported_service(image,0x1043c234);assert warning['module'].lower()=='tier0.dll' and warning['symbol']=='Warning'
 assert image.string(0x104ab558)=='VoiceCommands' and image.string(0x104ab53c)=='scripts/voicecommands.txt' and image.string(0x10466374)=='GAME'
 inventory=dict(official_commit='3e957b70b167929f120360115d359d1ecb4c1699',official_path='src/game/shared/mp_shareddefs.cpp',official_source_sha256=PINS,installed_catalog_prefix_exact=True,concepts=names,warning_import=warning,
  warnings={'unknown':image.string(0x104ab488),'excess':image.string(0x104ab4f0)},item_meaningful_bytes=70,item_opaque_padding_bytes=2,outer_zero_capacity_growth=2,inner_zero_capacity_growth=1,object='explicit zero vector input;NOT constructed inherited rules')
 return spans,tier_spans,inventory
