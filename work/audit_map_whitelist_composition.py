"""Record the known incomplete mounted-filesystem composition,never a pass gate.

Reuses explicitly named private test executables; no SFM process interaction.
The complete verifier remains strict and must not accept this partial audit.
"""
import hashlib,json,math,os,re,struct,subprocess,sys,zlib,winreg
from pathlib import Path
from fractions import Fraction
from datetime import datetime,timezone
import verify_whole_map_whitelist_reference as v
from audit_source_inline_numbering import DUMP
ROOT=v.ROOT;TEST=v.TEST
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def decode(path):
 r=v.Reader(path);count=r.u();assert count==len(v.STEPS);rows=[];replay=bytearray(v.u(count))
 for _ in range(count):
  record=dict(header=[r.u() for _ in range(5)],loads=[(r.text(),r.text(),r.u()) for _ in range(r.u())]);record['sequence']=r.u();record['mode']=r.u();record['rules']=[(r.u(),r.text(),r.u(),r.u(),r.u()) for _ in range(r.u())]
  record['queries']={name:(r.u(),r.u()) for name in v.QUERIES};record['calls']=[(r.text(),r.u()) for _ in range(r.u())];record['candidates']=[r.text() for _ in range(r.u())];record['hashes']=r.u();record['events']=[(r.u(),r.u()) for _ in range(r.u())]
  begin,end=struct.unpack_from('<dd',r.b,r.at);r.at+=16;raw=r.b[r.at:r.at+10];r.at+=10;record['begin']=begin;record['end']=end;record['end80']=raw.hex();replay.extend(struct.pack('<dd',begin,end)+raw);rows.append(record)
 assert r.at==len(r.b);return rows,bytes(replay)
def check_noncache(rows):
 prior=False
 for i,((clients,mode,trace,flags,name),r) in enumerate(zip(v.STEPS,rows)):
  enabled=clients>1 and mode!=0;assert r['header']==[i,int(enabled),int(prior),flags,(flags|(trace>0)) if enabled else 0];prior=enabled;loads=[];rules=[]
  if enabled and mode==1:
   for filename,pathid in [('pure_server_whitelist.txt','game'),('maps\\'+name+'_whitelist.txt','')]:
    key=filename.replace('\\','/');loads.append((filename,pathid,int(key in v.RULES)))
    for path,value in v.RULES.get(key,[]):
     category=1 if path.endswith('...') else 2 if path.endswith('*.*') else 0;key0=(path[:-3] if category else path).replace('/','\\');rules.append((category,key0,len(rules),int('allow_from_disk' in value),int('check_crc' in value)))
  assert r['loads']==loads and r['sequence']==len(rules) and r['mode']==int(enabled and mode==2) and r['rules']==sorted(rules)
  calls=[(row[1],{0:0,2:1,1:2}[row[0]]) for row in sorted(rules,key=lambda row:({0:0,2:1,1:2}[row[0]],row[1])) if row[4]];assert r['calls']==calls
  if enabled:
   begin,end=r['begin'],r['end'];mantissa,exp=struct.unpack('<QH',bytes.fromhex(r['end80']));exact=Fraction(mantissa)*Fraction(2)**((exp&0x7fff)-16383-63);assert exact==Fraction.from_float(end) and math.isfinite(begin) and end>=begin>=0
   stored=struct.unpack('<f',struct.pack('<f',begin))[0];seconds=int(exact-Fraction.from_float(stored));assert r['events']==([(0,0)] if mode==2 else [])+[(1,0),(2,seconds)]
  else:assert r['events']==[] and r['begin']==r['end']==0 and r['end80']=='00'*10
  for file,(found,crc) in r['queries'].items():
   if found:assert file in v.DATA and crc==zlib.crc32(v.DATA[file])
   else:assert crc==0x9e3779b9
def check_registry_absent(report):
 name=Path(str(report)+'.registry-name.local.txt').read_text();assert re.fullmatch(r'Software\\SFM64DisposableOuter_\d+_\d+',name)
 try:
  with winreg.OpenKey(winreg.HKEY_CURRENT_USER,name,0,winreg.KEY_READ|winreg.KEY_WOW64_32KEY):raise AssertionError('owned disposable branch still present')
 except FileNotFoundError:pass
def main(build,directory):
 build=Path(build).resolve();directory=Path(directory).resolve();assert build.is_relative_to(TEST) and directory.is_relative_to(TEST) and not directory.exists();directory.mkdir()
 prior=TEST/'20261202-whitelist-elapsed1/verify-wfpjzwxm/results.json';assert sha(prior)=='af78b350e77c682f00267fcc5d02be5e556745114ccd17e9660ffa1aaacb3d14';guard=dict(json.loads(prior.read_text())['guarded_inputs']);guard[str(prior)]=sha(prior)
 for path,digest in guard.items():assert sha(path)==digest,path
 names=('source_map_whitelist_candidate.h','map_whitelist_composition_test_fixture.h','probe_whole_map_whitelist_reference.cpp','probe_map_whitelist_native.cpp','build_whole_map_whitelist_reference.cmd','verify_whole_map_whitelist_reference.py','audit_map_whitelist_composition.py')
 for name in names:guard[str(ROOT/'work'/name)]=sha(ROOT/'work'/name)
 builds={}
 for arch,name,log in [('x86','whole_map_whitelist_reference_x86.exe','build.log'),('x64','map_whitelist_native_x64.exe','native-build.log')]:
  exe=build/name;text=(build/log).read_text();assert not re.search(r'\b(?:warning|error)\b',text,re.I),text;v.verify_pe(exe,0x14c if arch=='x86' else 0x8664,0x10b if arch=='x86' else 0x20b)
  listing=subprocess.run([str(DUMP),'/nologo','/imports',str(exe)],capture_output=True,text=True,check=True).stdout;imports={n.lower() for n in re.findall(r'^\s+([\w.-]+\.dll)\s*$',listing,re.M|re.I)};assert imports==({'kernel32.dll','advapi32.dll'} if arch=='x86' else {'kernel32.dll'})
  builds[arch]=dict(executable=str(exe),sha256=sha(exe),warnings=0,direct_imports=sorted(imports));guard[str(exe)]=sha(exe)
 native=Path(builds['x64']['executable']);assert not any(s in native.read_bytes().lower() for s in (b'engine.dll',b'filesystem_stdio.dll',b'tier0.dll',b'vstdlib.dll'))
 execution=json.loads((build/'profile1/execution.local.json').read_text());assert execution['returncode']==0;initial=Path(execution['args'][3]);records=[];comparisons=[]
 for repeat in range(2):
  if repeat==0:report=initial
  else:
   current=directory/'original-repeat1';current.mkdir();root=current/'fixtures';expected,parser,source,game=v.fixtures(root,1);combined=v.map_fixtures(root,expected,parser);parser_file=current/'parser.bin';parser_file.write_bytes(parser);combined_file=current/'combined.bin';combined_file.write_bytes(combined);env={'SystemRoot':os.environ['SystemRoot'],'TEMP':str(current),'TMP':str(current)};env_file=current/'environment.bin';entries=[k+'='+s for k,s in env.items()];env_file.write_bytes(v.u(len(entries))+b''.join(v.text(s) for s in entries));report=current/'actual.local.json';args=list(execution['args']);args[3:5]=[str(report),str(root)];args[6:8]=[str(parser_file),str(env_file)];args[10]=str(combined_file)
   p=subprocess.run(args,cwd=current,env=env,capture_output=True,text=True,timeout=120,creationflags=0x08000000);(current/'stdout.local.txt').write_text(p.stdout);(current/'stderr.local.txt').write_text(p.stderr);assert p.returncode==0,(p.returncode,p.stderr[-2000:]);assert v.file_tree(root)==expected;v.check_wire(Path(str(report)+'.wire.bin'),root,1,current,source,game)
  data=json.loads(report.read_text());assert data['full_private_image_predicted'] and data['private_image_unmapped'] and data['registry_retired'];check_registry_absent(report);map_wire=Path(str(report)+'.map.bin');original,replay=decode(map_wire);check_noncache(original);records.append(dict(repeat=repeat,report=str(report),report_sha256=sha(report),map_wire=str(map_wire),map_wire_sha256=sha(map_wire),states=10,full_engine_image_predicted=True))
  assert any(s.startswith('.\\') for r in original for s in r['candidates'])
  root=Path(execution['args'][4]) if repeat==0 else root
  for native_repeat in range(2):
   replay_file=directory/f'clock-{repeat}-{native_repeat}.bin';replay_file.write_bytes(replay);output=directory/f'native-{repeat}-{native_repeat}.bin';p=subprocess.run([str(native),str(root/'game/mod'),'1',str(replay_file),str(output)],capture_output=True,text=True,timeout=90,creationflags=0x08000000);(directory/f'native-{repeat}-{native_repeat}.local.txt').write_text(p.stdout+p.stderr);assert p.returncode==0,(p.returncode,p.stdout,p.stderr);owned,_=decode(output);check_noncache(owned)
   differences=[]
   for i,(a,b) in enumerate(zip(original,owned)):
    fields=[field for field in a if a[field]!=b[field]]
    assert set(fields)<={'queries','candidates','hashes'},(i,fields)
    if fields:differences.append(dict(step=i,fields=fields,original=a,native=b))
   assert differences,'Unexpected equality: review the incomplete gate instead of relabeling this audit'
   comparisons.append(dict(reference_repeat=repeat,native_repeat=native_repeat,executable=str(native),output=str(output),output_sha256=sha(output),clock_replay=str(replay_file),clock_replay_sha256=sha(replay_file),differing_steps=len(differences),differences=differences))
 for path,digest in guard.items():assert sha(path)==digest,path
 deps=json.loads((ROOT/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543
 for path,digest in deps.items():assert sha(ROOT/path)==digest,path
 crash=build/'profile0/execution.local.json';crash_info=json.loads(crash.read_text());assert crash_info['returncode']==94;stderr=build/'profile0/stderr.local.txt';assert 'rva=1ba27' in stderr.read_text();check_registry_absent(Path(crash_info['args'][3]))
 result=dict(status='PARTIALLY_VERIFIED',recorded_utc=datetime.now(timezone.utc).isoformat(),builds=builds,original_runs=records,comparisons=comparisons,guarded_inputs=guard,editor_dependencies_unchanged=543,editor_rebuilt=False,known_reference_failure=dict(profile='actual startup disables tracking;constructed server then set to two clients,pure1',execution=str(crash),stderr=str(stderr),stderr_sha256=sha(stderr),returncode=94,module='filesystem_stdio.dll',rva='1ba27',classification='private reference crash during actual cache enumeration;root cause unverified;not a live SFM crash'),boundaries=['Complete comparison FAILED: real mounted-provider checksum eligibility/callback behavior differs from the standalone native single-root cache. Do not fit callback multiplicities,discard root prefixes or weaken assertions.', 'Original enabled-tracking whole startup plus10map calls repeat with full private image prediction/unmap and actual selected owner retirement. Native whole-map scheduling/rules/file paths/flags/timer reports match;CRC queries/candidates/hash counts do not.', 'No full native filesystem/server/bootstrap/editor integration;clock samples supplied from reference,not a native clock backend;original environment normal destruction remains unverified. No original SFM process launch/control or installation writes.'])
 receipt=directory/'results.json';receipt.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(status=result['status'],receipt=str(receipt),sha256=sha(receipt),builds=builds,original_repeats=2,native_runs=4,protected=len(guard),differing_steps=[row['differing_steps'] for row in comparisons]),indent=2))
if __name__=='__main__':main(sys.argv[1],sys.argv[2])
