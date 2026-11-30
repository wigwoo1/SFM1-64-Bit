"""Authenticate complete server KeyValues file/parser/lifetime code (private dumps)."""
from verify_sliding_door_spawn import verify_installed_ranges
from verify_entity_list_initialize import imported_service
from pathlib import Path
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')

def audit_voice(run):
 image,spans=verify_installed_ranges(GAME/'tf/bin/server.dll',run/'voice-file-reference.local.txt',[
  ('whole node allocation',0x103831d0,0x103831e8),('whole named node constructor',0x103831f0,0x10383259),
  ('whole node destruction',0x10382ca0,0x10382d3e),('whole deleteThis',0x103842c0,0x103842de),('whole name getter',0x10382d40,0x10382d6d),
  ('whole file loader',0x103854f0,0x10385644),('whole borrowed buffer constructor',0x103884f0,0x10388569),('whole borrowed buffer binding',0x10388600,0x10388692),
  ('whole buffer parser',0x103857f0,0x10385c66),('whole recursive block reader',0x10384ec0,0x1038539a),('whole token reader',0x10382d80,0x10382f34),
  ('whole no-escape initializer',0x10430210,0x10430233),('whole no-escape getter',0x103875f0,0x103875f6),('whole conversion constructor',0x10387620,0x103876a4),
  ('whole delimited string reader',0x10388970,0x10388ad7)])
 kv=imported_service(image,0x1043c298);assert kv['module'].lower()=='vstdlib.dll' and kv['symbol']=='KeyValuesSystem'
 assert image.word(0x105f70c8)==0x10446c38 and image.string(0x10446c38)=='unknown'
 assert image.word(0x105f71e0)==0x1045bf80 and image.string(0x1045bf80)=='NULL'
 assert all(image.word(0x105f70e0+4*i)==0 for i in range(64))
 assert image.string(0x10466490)=='rb' and image.string(0x104b3900)=='"'
 assert image.word(0x105f7378)==0x7f and image.word(0x105f737c)==0x1043f620
 return spans,dict(keyvalues_import=kv,initial_filename='unknown',initial_context='NULL',filesystem_secondary_adjustment=4,
  file_slots=dict(open=8,size=28,close=12),full_filesystem_slots=dict(constraints=340,allocate=344,read=288,free=348),
  observations_per_run=dict(file=8,buffer=6,block=14,delete=8),domain='ASCII/default no-escape/single-threaded/well-formed/no directives/no conditions')
