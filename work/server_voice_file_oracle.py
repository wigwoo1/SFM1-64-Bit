"""Independent authored plain-file trees and complete retained parser history."""
import struct
from verify_engine_keyvalues_buffer import verify_states

def text(s):
 b=s.encode('ascii');return struct.pack('<I',len(b))+b

def leaf(key,value,kind=1,bits=0):return dict(key=key,text=value,kind=kind,bits=bits,children=[])
def block(key,*children):return dict(key=key,text='',kind=0,bits=0,children=list(children))
def wire(n):return text(n['key'])+struct.pack('<II',n['kind'],n['bits'])+(text(n['text']) if n['kind']==1 else b'')+struct.pack('<I',len(n['children']))+b''.join(wire(c) for c in n['children'])

def cases():
 rows=[]
 def add(name,source,roots,loaded=True,parsed=True):rows.append(dict(name=name,path='voice-fixtures/'+name+'.kv',bytes=source,source=(source or b'').split(b'\0')[0].decode('ascii'),roots=roots,loaded=loaded,parsed=parsed,error=0))
 root=block('VoiceCommands')
 add('missing',None,[root],False,False)
 add('empty',b'',[root],False,False)
 add('zero',b'"VoiceCommands" {}',[root])
 add('bare',b'// file comment\nVoiceCommands { 0 { 0 { concept TLK_PLAYER_POSITIVE show_subtitle 1 distance_check_subtitle -1 activity ACT_TEST } } } // tail\n',[block('VoiceCommands',block('0',block('0',leaf('concept','TLK_PLAYER_POSITIVE'),leaf('show_subtitle','1',2,1),leaf('distance_check_subtitle','-1',2,0xffffffff),leaf('activity','ACT_TEST'))))])
 add('quoted',b'"VoiceCommands" { "menu" { "item" { "concept" "TLK_FIREWEAPON" "same" "one" "same" "two" "path" "a\\b" "empty" "" } } }',[block('VoiceCommands',block('menu',block('item',leaf('concept','TLK_FIREWEAPON'),leaf('same','one'),leaf('same','two'),leaf('path','a\\b'),leaf('empty',''))))])
 add('long',b'"VoiceCommands" { "menu" { "item" { "activity" "'+b'x'*4096+b'" } } }',[block('VoiceCommands',block('menu',block('item',leaf('activity','x'*4096))))])
 add('peers',b'"VoiceCommands" { "M" {"I" {"show_subtitle" "0"}} } "Other" { "text" "literal" }',[block('VoiceCommands',block('M',block('I',leaf('show_subtitle','0',2,0)))),block('Other',leaf('text','literal'))])
 add('nul',b'\0ignored',[root],True,False)
 return rows

def expected(rows):return b''.join(struct.pack('<III',i,r['loaded'],len(r['roots']))+b''.join(wire(n) for n in r['roots']) for i,r in enumerate(rows))

def verify_history(data,rows):
 # The old independent history oracle predicts every one of the 32768 token
 # bytes and all 64 retained diagnostic symbols, including stale tails.
 # Missing/zero-byte input never enters the parser; leading NUL has no tokens.
 history=[]
 for r in rows:
  def convert(n):return dict(key=n['key'],kind=n['kind'],children=[convert(c) for c in n['children']])
  history.append(dict(name=r['name'],source=r['source'],roots=[convert(n) for n in r['roots']] if r['parsed'] else [],error=0))
 verify_states(data,history)
