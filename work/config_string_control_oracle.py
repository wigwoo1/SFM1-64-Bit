import re,struct

def f32(x):return struct.unpack('<f',struct.pack('<f',x))[0]
def config_oracle():
 defaults=['server.cfg','listenserver.cfg',''];controls=[None,None,None];out=bytearray();frames=[];step=0
 def convert(text):
  at=0;parts=[]
  for _ in range(4):
   m=re.match(r'\s*([+-]?(?:0[xX][0-9a-fA-F]+|0[0-7]*|[1-9][0-9]*))',text[at:])
   if not m:break
   token=m.group(1);at+=m.end();negative=token.startswith('-');digits=token.lstrip('+-');base=16 if digits.lower().startswith('0x') else 8 if digits.startswith('0') else 10
   parts.append((-1 if negative else 1)*int(digits,base))
  if len(parts)>=3 and all(0<=x<=255 for x in parts):
   if len(parts)==3:parts.append(255)
   packed=sum(x<<(8*i) for i,x in enumerate(parts));value=packed if packed<0x80000000 else packed-0x100000000
   return value,f32(value)
  prefix=re.match(r'\s*[+-]?(?:(?:[0-9]+(?:\.[0-9]*)?)|(?:\.[0-9]+))(?:[eE][+-]?[0-9]+)?',text)
  number=f32(float(prefix.group()) if prefix else 0.)
  value=int(number) if -2147483648<=number<2147483648 else -2147483648
  return value,number
 def snapshot():
  nonlocal out,step
  out+=struct.pack('<I',step);frames.append(dict(step=step,controls=[]));step+=1
  for i,c in enumerate(controls):
   b=bytearray(88)
   if c:
    for offset,x in {0:c['stage'],4:i or 0xe301,12:0xf100+i,16:0xf202 if i==2 else 0xf200,20:0x104 if i==2 else 0,24:0xe201,28:i+1,32:0xf300+i,36:0xf400+i if c['stage']==1 else 0,40:len(c['storage'])}.items():struct.pack_into('<I',b,offset,x)
    struct.pack_into('<fi',b,44,c['number'],c['value'])
   out+=b
   if c and c['stage']==1:out+=c['storage']
   frames[-1]['controls'].append(dict(stage=c['stage'],integer=c['value'],number=c['number'],capacity=len(c['storage']),storage_hex=c['storage'].hex()) if c else None)
 for i,d in enumerate(defaults):
  v,f=convert(d);controls[i]=dict(stage=1,value=v,number=f,storage=bytearray(d.encode()+b'\0'));snapshot()
 for i,d in enumerate(defaults):
  for text in ['',d,d,'cp_test','cp_test','workshop/maps/this_is_a_long_owned_test_name_that_only_lives_in_disposable_memory','x','0','-0','12.5','-3.75','2147483647','-2147483648','1 2 3','1 2 3 4','0x10 020 3 4','256 2 3','-1 2 3','1 2','1 2 3 4 5','0 0 0 255','']:
   c=controls[i];c['value'],c['number']=convert(text);data=text.encode()+b'\0'
   if len(data)>len(c['storage']):c['storage']=bytearray(b'\xa5'*len(data))
   c['storage'][:len(data)]=data;snapshot()
 out+=struct.pack('<4I',66,33,66,51)
 for i in (2,1,0):controls[i]['stage']=2;snapshot()
 assert step==72
 return bytes(out),frames
