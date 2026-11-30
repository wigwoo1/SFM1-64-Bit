"""Authored voice inputs and independent logical/growth/scratch oracle."""
import struct
from verify_engine_keyvalues_buffer import block,node,render,verify_states
from server_voice_file_oracle import cases as file_cases

def text(s):
 b=s.encode('ascii');return struct.pack('<I',len(b))+b

def item(concept=-1,show=0,distance=0,activity=''):return dict(concept=concept,show=show,distance=distance,activity=activity)
def row_bytes(row):return struct.pack('<iBB',row['concept'],row['show'],row['distance'])+row['activity'].encode('ascii')[:63].ljust(64,b'\0')
def controls(size,initial):
 cap=0
 if size:
  cap=initial
  while cap<size:cap*=2
 return struct.pack('<5I',bool(cap),cap,0,size,bool(cap)),cap

def cases(names):
 out=[]
 def add(roots=None,menus=None,diags=None,source=None,loads=1):
  if source is None and roots is not None:source=('\n'.join(render(n) for n in roots)).encode('ascii')
  out.append(dict(roots=roots or [],source=source,menus=menus or [],diags=diags or [],loads=loads))
 def record(name,concept,*fields):return block(name,node('concept',concept),*fields)
 add(source=None);add(source=b'');add([block('VoiceCommands')])
 add([block('VoiceCommands',block('empty-menu'),node('scalar-menu','text'))],[[],[]])
 menus=[];gold=[]
 for m in range(7):
  nodes=[];expected=[]
  for j in range(9):
   i=m*9+j;name=names[i].lower() if i%2 else names[i];nodes.append(record(str(j),name,node('show_subtitle','1',2,1),node('distance_check_subtitle','0',2,0),node('activity','ACT_'+str(i))));expected.append(item(i,1,0,'ACT_'+str(i)))
  menus.append(block(str(m),*nodes));gold.append(expected)
 add([block('VoiceCommands',*menus)],gold)
 activities=['','A','B'*63,'C'*64,'D'*80,'short']
 add([block('VoiceCommands',block('bounds',*[record(str(i),names[0],node('activity',a)) for i,a in enumerate(activities)]))],[[item(0,activity=a) for a in activities]])
 fields=[record('defaults',names[62]),block('mixed',node('CONCEPT',names[31].lower()),node('SHOW_SUBTITLE','2',2,2),node('distance_check_subtitle','-3',2,0xfffffffd),node('activity','run')),record('prefix-float',names[1],node('show_subtitle','2tail'),node('distance_check_subtitle','3.9',3,0x4079999a),node('activity','float-flags'))]
 add([block('VoiceCommands',block('flags',*fields))],[[item(62),item(31,1,0,'run'),item(1,1,1,'float-flags')]])
 add([block('VoiceCommands',block('unknown',record('unknown','SFM64_UNKNOWN_TEST'),block('missing'),record('known',names[0].lower())))],[[item(),item(),item(0)]],[(0,'SFM64_UNKNOWN_TEST'),(0,'')])
 add([block('VoiceCommands',block('overflow',*[record(str(i),names[i]) for i in range(9)],record('ignored','SFM64_UNKNOWN_IGNORED'),block('also-ignored')))],[[item(i) for i in range(9)]],[(1,''),(1,'')])
 add([block('VoiceCommands',block('one',record('item',names[31],node('activity','repeat'))),block('empty'))],[[item(31,activity='repeat')],[]],loads=2)
 add([block('VoiceCommands',*[block('empty'+str(i)) for i in range(10)])],[[] for _ in range(10)])
 add([block('Alternate',block('duplicates',record('item',names[0],node('show_subtitle','1',2,1),node('SHOW_SUBTITLE','0',2,0)))),block('Ignored',block('ignored',record('item',names[1])))],[[item(0,1)]])
 assert len(out)==12
 return out

def snapshot(menus):
 head,cap=controls(len(menus),2);out=head
 for menu in menus:
  desc,limit=controls(len(menu),1);out+=desc+b''.join(row_bytes(n)+b'\0\0' for n in menu)+b'\xa5'*((limit-len(menu))*72)
 return out+b'\xa5'*((cap-len(menus))*20)

def expected(rows):
 out=b'';frames=[]
 for selected,row in enumerate(rows):
  menus=[]
  for iteration in range(row['loads']):
   menus+=row['menus'];out+=struct.pack('<3I',selected,iteration,len(row['diags']))+b''.join(struct.pack('<I',kind)+text(value) for kind,value in row['diags'])+snapshot(menus);frames.append(dict(selected=selected,iteration=iteration,menus=len(menus),items=sum(map(len,menus)),diagnostics=row['diags']))
  out+=struct.pack('<3I',selected,0xffffffff,0)+snapshot([])
 return out,frames

def verify_scratch(data,storage,rows):
 at=0;raw=b'';calls=items=0
 for row in rows:
  retained=[]
  for _ in range(row['loads']):
   seed=data[at:at+72];assert len(seed)==72;at+=72;new=[row_bytes(n)+seed[70:72] for menu in row['menus'] for n in menu]
   assert data[at:at+len(new)*72]==b''.join(new),'all72 actual scratch bytes,opaque padding is borrowed entry input';at+=len(new)*72
   n=struct.unpack_from('<I',data,at)[0];at+=4;assert n==len(new);retained+=new;raw+=b''.join(retained);calls+=1;items+=n
 assert at==len(data) and storage==raw,'every active original row including retained raw padding'
 return dict(calls=calls,copied_rows=items,raw_storage_bytes=len(storage))

def verify_history(old,new,rows):
 histories=[]
 for r in file_cases():histories.append(dict(name=r['name'],source=r['source'],roots=r['roots'] if r['parsed'] else [],error=0))
 for i,r in enumerate(rows):
  for j in range(r['loads']):histories.append(dict(name='command-'+str(i)+'-'+str(j),source=(r['source'] or b'').decode('ascii'),roots=r['roots'],error=0))
 verify_states(old+new,histories)


def lifetime(rows):
 out=b''
 for i,row in enumerate(rows):
  menus=row['menus']*row['loads'];ids=[j+1 for j in reversed(range(len(menus))) if menus[j]]+([0xffffffff] if menus else [])
  out+=struct.pack('<II',i,len(ids))+b''.join(struct.pack('<I',n) for n in ids)
 return out
