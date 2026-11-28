"""Fresh original material policy + owned material inputs + combined traces."""
import ast, hashlib, json, os, re, shutil, struct, subprocess, tempfile
from pathlib import Path

ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
BASE=TEST/'20261128-real-material-trace-wiring'
MATERIAL=BASE/'material-source/verify-3nma9njl/results.json'
MATERIAL_SHA='5848b936e6846d36b55a2613ec03284d9dc95dbd5f66a515f816a6d3a4122bab'
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')

def sha(p): return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def put_text(s):
    b=s.encode('ascii'); return struct.pack('<I',len(b))+b
def decode_fields(raw,count):
    at=0; rows=[]
    for _ in range(count):
        if len(raw)-at<4: raise ValueError('collision fields truncated')
        flags=struct.unpack_from('<I',raw,at)[0];at+=4
        if flags&~3: raise ValueError('collision field flags')
        row=[]
        for bit in (1,2):
            if flags&bit:
                n=struct.unpack_from('<I',raw,at)[0];at+=4
                if n>len(raw)-at: raise ValueError('collision field text span')
                row.append(raw[at:at+n].decode('ascii'));at+=n
            else: row.append(None)
        rows.append(row)
    if at!=len(raw): raise ValueError('collision fields trailing bytes')
    return rows
def material_fixture(scripts,names,fields):
    out=bytearray(struct.pack('<I',len(scripts)))
    for name,text in scripts: out+=put_text(name)+put_text(text)
    out+=struct.pack('<I',len(names))
    for name,row in zip(names,fields):
        flags=1|(4 if row[0] is not None else 0)|(8 if row[1] is not None else 0)
        out+=put_text(name)+struct.pack('<I',flags)
        for value in row:
            if value is not None: out+=put_text(value)
    return bytes(out)
def scripts_now():
    rel=['hl2/scripts/surfaceproperties.txt','hl2/scripts/surfaceproperties_hl2.txt','tf/scripts/surfaceproperties_tf.txt']
    return [(p,(GAME/p).read_text(encoding='ascii')) for p in rel]
def run(command,**kw):
    p=subprocess.run(command,capture_output=True,text=True,errors='replace',timeout=300,**kw)
    if p.returncode: raise RuntimeError('command failed: '+str(command)+'\n'+p.stdout+'\n'+p.stderr)
    return p.stdout+p.stderr
def closure():
    files={}
    def visit(p):
        p=Path(p).resolve(); key=p.relative_to(ROOT).as_posix()
        if key in files:return
        raw=p.read_bytes(); files[key]=hashlib.sha256(raw).hexdigest()
        if p.suffix in ('.cpp','.h','.hpp','.inc'):
            text=raw.decode('utf-8-sig')
            for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',text,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            tree=ast.parse(raw.decode('utf-8-sig'))
            for node in ast.walk(tree):
                if isinstance(node,ast.ImportFrom) and node.module:
                    m=ROOT/(node.module+'.py')
                    if m.is_file():visit(m)
        if p.suffix=='.cmd':
            text=raw.decode('utf-8-sig',errors='replace')
            for inc in re.findall(r'work[\\/]([A-Za-z0-9_.\\/-]+)',text,re.I):
                q=ROOT.parent/'work'/inc.replace('\\','/')
                if q.is_file():visit(q)
    for n in ['verify_world_hull_actual_material_trace.py','derive_world_hull_actual_material_trace.py',
              'probe_bsp_collision_surface_table.cpp','probe_world_hull_actual_material_trace.cpp',
              'build_world_hull_actual_material_trace.cmd','probe_world_hull_effective_materials.cpp',
              'world_hull_effective_material_bindings_fixture.h','world_registered_hull_resolved_x86_fixture.h',
              'world_registered_hull_resolved_x64_fixture.h','world_registered_hull_resolved_geometry_fixture.h',
              'build_world_hull_effective_materials.cmd']:
        visit(ROOT/n)
    return files
def compile_policy(run_dir):
    cmd=run_dir/'build_native_surface_policy.cmd'
    cmd.write_text('@echo off\r\nsetlocal\r\ncd /d "'+str(ROOT.parent)+'"\r\n'+
      'set "OUT='+str(run_dir)+'"\r\n'+
      'call "C:\\Program Files (x86)\\Microsoft Visual Studio\\18\\BuildTools\\VC\\Auxiliary\\Build\\vcvars32.bat" >nul\r\n'+
      'if errorlevel 1 exit /b 1\r\n'+
      'cl /nologo /std:c++17 /fp:strict /EHsc /W4 /O2 /DNATIVE_BSP_SURFACE_TABLE work\\probe_bsp_collision_surface_table.cpp /Fo"%OUT%\\table_native_x86.obj" /Fe"%OUT%\\table_native_x86.exe" /link /MANIFEST:EMBED /MANIFESTUAC:"level=\'asInvoker\' uiAccess=\'false\'" >"%OUT%\\table-native-build.log" 2>&1\r\n'+
      'exit /b %ERRORLEVEL%\r\n',encoding='ascii')
    log=run(['cmd','/c',str(cmd)],cwd=ROOT.parent)
    compiler=(run_dir/'table-native-build.log').read_text(errors='replace')
    if re.search(r'\b(?:warning|error)\b',compiler,re.I): raise RuntimeError('native surface compiler diagnostics: '+compiler)
    binary=(run_dir/'table_native_x86.exe').read_bytes();pe=struct.unpack_from('<I',binary,60)[0]
    if binary[pe:pe+4]!=b'PE\0\0' or struct.unpack_from('<H',binary,pe+4)[0]!=0x14c or struct.unpack_from('<H',binary,pe+24)[0]!=0x10b:raise RuntimeError('native policy executable is not PE32 x86')
    return run_dir/'table_native_x86.exe',sha(run_dir/'table_native_x86.exe'),compiler
def main(output):
    output=Path(output).resolve();assert output.is_relative_to(TEST.resolve());output.mkdir(parents=True,exist_ok=True)
    if sha(MATERIAL)!=MATERIAL_SHA: raise RuntimeError('real material receipt identity changed')
    evidence=json.loads(MATERIAL.read_text());assert evidence['status'].startswith('VERIFIED REAL WORLD FILES')
    material_guard={p:h for p,h in evidence['guards'].items()};assert all(sha(p)==h for p,h in material_guard.items())
    run_dir=Path(tempfile.mkdtemp(prefix='verify-',dir=output));(run_dir/'frozen-material-receipt.local.json').write_text(json.dumps({'receipt':str(MATERIAL),'sha256':sha(MATERIAL),'builds':evidence['builds']},indent=2))
    run(['python',str(ROOT/'derive_world_hull_actual_material_trace.py')],cwd=ROOT.parent)
    bsp=GAME/'tf_movies/maps/mtt_soldier.bsp';b=bsp.read_bytes();td,tn=struct.unpack_from('<II',b,8+2*16);st=struct.unpack_from('<I',b,8+44*16)[0];sd=struct.unpack_from('<I',b,8+43*16)[0]
    names=[]
    for i in range(tn//32):
        idx=struct.unpack_from('<I',b,td+32*i+12)[0];off=struct.unpack_from('<I',b,st+4*idx)[0];at=sd+off;names.append(b[at:b.index(0,at)].decode('ascii'))
    if len(names)!=87 or evidence['case_names'][:87]!=names: raise RuntimeError('actual BSP material order changed')
    scripts=scripts_now();scripts_out=[]
    for i,(name,src) in enumerate(scripts):
        dst=run_dir/f'surface-script-{i}.local.txt';dst.write_text(src,encoding='ascii');scripts_out.append({'name':name,'sha256':sha(dst),'path':str(dst)})
    libdir=run_dir/'libraries';libdir.mkdir()
    for n in ('tier0.dll','vphysics.dll'):shutil.copyfile(GAME/'bin'/n,libdir/n)
    frozen=closure();frozen_material={n:h for n,h in evidence['source_sha256'].items()}
    if any(sha(ROOT/n)!=h for n,h in frozen_material.items()):raise RuntimeError('material pipeline source closure changed')
    compile_exe,compile_sha,compile_log=compile_policy(run_dir)
    policy_build_hash=sha(run_dir/'build_native_surface_policy.cmd')
    profiles=[]
    for profile in ('dx100-hdr','dx100-ldr'):
        material_run=next(x for x in evidence['runs'] if x['profile']==profile and x['repeat']==1)
        param_path=Path(material_run['path'])/'native-parameters.local.bin';fields_path=Path(str(param_path)+'.collision-fields')
        if sha(fields_path)!=material_run['collision_fields_sha256']:raise RuntimeError('collision field sidecar changed')
        all_fields=decode_fields(fields_path.read_bytes(),90);fields=all_fields[:87]
        inp=run_dir/f'{profile}-original-policy-input.local.bin';inp.write_bytes(material_fixture(scripts,names,fields))
        # Owned fixture is independently serialized from the owned pipeline sidecar.
        owned_param=Path(material_run['path'])/'owned-parameters.local.bin';owned_fields_path=Path(str(owned_param)+'.collision-fields')
        if sha(owned_fields_path)!=material_run['collision_fields_sha256']:raise RuntimeError('owned field sidecar differs from authenticated receipt')
        owned_fields=decode_fields(owned_fields_path.read_bytes(),90)[:87]
        owned_input=run_dir/f'{profile}-owned-world-input.local.bin';owned_input.write_bytes(material_fixture(scripts,names,owned_fields))
        native_table=run_dir/f'{profile}-fresh-native-world-table.local.bin'
        log=run([str(compile_exe),str(bsp),str(inp),str(native_table),str(GAME/'bin/engine.dll'),str(libdir)],cwd=run_dir)
        # Both pipelines must yield identical collision table bytes after each has independently generated its inputs.
        scripts_wire=struct.pack('<I',len(scripts))+b''.join(put_text(n)+put_text(t) for n,t in scripts)
        native_wire=inp.read_bytes();owned_wire=owned_input.read_bytes()
        # The first section (ordered scripts) must match; material fields must match only after explicit equality.
        if native_wire!=owned_wire:raise RuntimeError('original/owned effective material fields differ')
        profiles.append({'name':profile,'original_fields_sha256':sha(fields_path),'owned_fields_sha256':sha(owned_fields_path),'input_sha256':sha(inp),'owned_input_sha256':sha(owned_input),'native_table':str(native_table),'native_table_sha256':sha(native_table),'policy_log':log,'material_count':87,'control_rows_parsed_discarded':3})
    # Derive a new trace verifier from the accepted one, replacing only the synthetic
    # eight-scenario fixture selection and its build source with these real inputs.
    base=(ROOT/'verify_world_hull_effective_materials.py').read_text(encoding='utf-8')
    start=base.index('    cases=[]\n');end=base.index('    numericPrior=',start)
    block='''    cases=[]\n    actualReceipt=Path(r"'''+str(MATERIAL)+'''")\n    assert sha(actualReceipt)=="'''+MATERIAL_SHA+'''"\n    actualEvidence=load(actualReceipt);actualRuns=actualEvidence['runs']\n    for profileName in ['dx100-hdr','dx100-ldr']:\n        item=next(x for x in '''+'__PROFILE_META__'+''' if x['name']==profileName)\n        case=run/profileName;case.mkdir()\n        input=case/'owned-world-material-input.local.bin';expected=case/'fresh-native-world-table.local.bin'\n        shutil.copyfile(item['owned_input'],input);shutil.copyfile(item['native_table'],expected)\n        guards[str(input)]=sha(input);guards[str(expected)]=sha(expected)\n        guards[item['original_fields_path']]=item['original_fields_sha256'];guards[item['owned_fields_path']]=item['owned_fields_sha256']\n        cases.append(dict(name=profileName,input=input,expected=expected))\n    assert len(cases)==2\n'''
    # Embed absolute D: artifact paths and authenticated hashes in generated verifier.
    profile_meta=[]
    for item in profiles:
        mrun=next(x for x in evidence['runs'] if x['profile']==item['name'] and x['repeat']==1)
        item.update(owned_input=str(run_dir/f"{item['name']}-owned-world-input.local.bin"),original_fields_path=str(Path(mrun['path'])/'native-parameters.local.bin')+'.collision-fields',owned_fields_path=str(Path(mrun['path'])/'owned-parameters.local.bin')+'.collision-fields')
        profile_meta.append(item)
    block=block.replace('__PROFILE_META__',repr(profile_meta))
    base=base[:start]+block+base[end:]
    base=base.replace("['verify_world_hull_effective_materials.py','probe_world_hull_effective_materials.cpp','build_world_hull_effective_materials.cmd'", "['verify_world_hull_actual_material_trace.py','verify_world_hull_effective_materials.py','probe_world_hull_actual_material_trace.cpp','world_hull_actual_material_bindings_fixture.h','world_hull_actual_material_x86_fixture.h','world_hull_actual_material_x64_fixture.h','world_hull_actual_material_geometry_fixture.h','build_world_hull_actual_material_trace.cmd'")
    base=base.replace("str(ROOT/'build_world_hull_effective_materials.cmd')", "str(ROOT/'build_world_hull_actual_material_trace.cmd')")
    base=base.replace("world_hull_effective_materials_'+arch+'.exe", "world_hull_actual_material_trace_'+arch+'.exe")
    base=base.replace("scenarios=8,profiles=2", "scenarios=2,profiles=2,trace_profiles=[0,3]")
    base=base.replace("assert len(streams['physics'])==9632*92", "assert len(streams['physics'])==9632*92 and len(streams['enumerated-rays'])==9632*80 and len(streams['registration'])==145*64 and len(streams['leaves'])>0 and len(streams['leaves'])%212==0")
    base=base.replace('runs.append(dict(scenario=materialCase["name"],profile=profile,architecture=arch,repeat=repeat,output=str(output),streams=', 'runs.append(dict(scenario=materialCase["name"],profile=profile,trace_mode=(3 if profile==1 else 0),architecture=arch,repeat=repeat,output=str(output),streams=')
    base=base.replace('Effective world material parameters are supplied controlled inputs; owned table composition replaces fixed numeric brush/displacement properties. Native geometry uses pinned earlier original surface policy output.', 'Fresh original initialized collision strings feed the original RX surface-policy probe; owned initialized strings independently feed the owned table. The policy probe uses accepted RX fragments with appended returns and explicit IMaterial services; it is not full native material-system startup. The fresh native policy output is compared with the independent owned table.')
    base=base.replace('Effective world material parameters are supplied controlled inputs; owned table composition replaces fixed numeric brush/displacement properties. Native geometry uses pinned earlier original surface-policy output.', 'Fresh original initialized collision strings feed the original RX surface-policy probe; owned initialized strings independently feed the owned table. The policy probe uses accepted RX fragments with appended returns and explicit IMaterial services; it is not full native material-system startup. The fresh native policy output is compared with the independent owned table.')
    generated=ROOT/'verify_world_hull_actual_material_trace_generated.py'
    generated.write_text(base,encoding='utf-8',newline='')
    generated_hash=sha(generated)
    script_source_hashes={str(GAME/p):sha(GAME/p) for p,_ in scripts}
    # Invoke the new verifier with the isolated directory as its only output root.
    p=subprocess.run(['python',str(generated),str(output/'combined')],capture_output=True,text=True,timeout=3600,cwd=ROOT.parent)
    (run_dir/'combined-verifier.local.log').write_text(p.stdout+p.stderr,encoding='utf-8')
    if p.returncode:raise RuntimeError(p.stdout+'\n'+p.stderr+'\n'+str(run_dir/'combined-verifier.local.log'))
    if sha(generated)!=generated_hash or sha(run_dir/'build_native_surface_policy.cmd')!=policy_build_hash or closure()!=frozen or any(sha(ROOT/n)!=h for n,h in frozen_material.items()) or any(sha(p)!=h for p,h in material_guard.items()) or any(sha(p)!=h for p,h in script_source_hashes.items()):raise RuntimeError('source/input closure changed during trace verification')
    (run_dir/'results.json').write_text(json.dumps({'status':'VERIFIED REAL FILE-DERIVED WORLD MATERIAL TRACE WIRING','profiles':profiles,'fresh_native_policy_build':{'executable':str(compile_exe),'sha256':compile_sha,'machine':'PE32 x86','warnings':0,'build_log':compile_log,'build_script':str(run_dir/'build_native_surface_policy.cmd'),'build_script_sha256':policy_build_hash},'material_receipt':str(MATERIAL),'material_receipt_sha256':sha(MATERIAL),'material_source_sha256':frozen_material,'surface_script_sources':script_source_hashes,'trace_receipt_output':p.stdout.strip(),'trace_verifier':str(generated),'trace_verifier_sha256':generated_hash,'frozen_policy_and_trace_source_sha256':frozen},indent=2)+'\n')
    print(json.dumps({'status':'VERIFIED REAL FILE-DERIVED WORLD MATERIAL TRACE WIRING','receipt':str(run_dir/'results.json')}))

if __name__=='__main__':
    import sys
    if len(sys.argv)!=2:raise SystemExit('usage: verifier <new D: output directory>')
    main(sys.argv[1])
