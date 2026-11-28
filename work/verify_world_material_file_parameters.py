"""Real benchmark VMT files -> original loader/parameter loop vs owned x64."""
import argparse, ast, collections, hashlib, json, os, re, shutil, struct, subprocess, tempfile
from pathlib import Path
from verify_material_patch_files import decode as decode_files, request, text
from verify_material_parameter_orchestration import packet, node, decode as decode_parameters

ROOT=Path(__file__).resolve().parent
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
TEST=Path('D:/SFM64-development-tests')
ACCEPTED=TEST/'20261128-world-hull-effective-materials/verify-7844okqr/results.json'
ACCEPTED_SHA='bb170aea8044892677f56e01a3c8de7c41ad51b30bb163fdffbf73e8afbd3b54'
OLD=ROOT.parent/'outputs/material-file-parameters-20261026/verification-iwwp4k_b/results.json'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def load(p):return json.loads(Path(p).read_text())
def closure():
    files={}
    def visit(p):
        p=p.resolve();n=p.relative_to(ROOT).as_posix()
        if n in files:return
        files[n]=sha(p);source=p.read_text(encoding='utf-8-sig')
        for inc in re.findall(r'^\s*#include\s*"([^"\r\n]+)"',source,re.M):visit(p.parent/inc)
        if p.suffix=='.py':
            for item in ast.walk(ast.parse(source)):
                if isinstance(item,ast.ImportFrom) and item.module:
                    candidate=ROOT/(item.module+'.py')
                    if candidate.is_file():visit(candidate)
    for n in ['verify_world_material_file_parameters.py','derive_world_material_file_parameters.py','build_world_material_file_parameters.cmd','probe_world_material_file_parameters.cpp','probe_material_patch_files_native.cpp','probe_material_patch_files_owned.cpp','probe_world_material_parameters_native.cpp','lightmapped_parameters_native_fixture.h','material_trig_x87_candidate.inc']:visit(ROOT/n)
    return files
def execute(exe,args,directory,label):
    proc=subprocess.run([str(exe),*map(str,args)],cwd=directory,capture_output=True,text=True,errors='replace',timeout=120)
    (directory/(label+'.local.log')).write_text(proc.stdout+proc.stderr)
    assert proc.returncode==0,(label,proc.returncode,proc.stdout,proc.stderr)
    return proc.stdout+proc.stderr
def project(n):return node(n['key'],[project(c) for c in n['children']],n['kind'],n['value'] if n['kind'] in [2,3] else 0,n['value'] if n['kind']==1 else '')
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(exist_ok=True,parents=True)
    run=Path(tempfile.mkdtemp(prefix='verify-',dir=directory));frozen=closure();(run/'frozen-source.local.json').write_text(json.dumps(frozen,indent=2))
    assert sha(ACCEPTED)==ACCEPTED_SHA;accepted=load(ACCEPTED);guards={str(ACCEPTED):ACCEPTED_SHA}
    for n,h in accepted['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
    for p,h in accepted['guards'].items():assert sha(p)==h,p;guards[p]=h
    assert sha(OLD)=='1c07bf2f17f1dc365aa0153dc325b5baa2498c0bb0e9d95fe95af49bf5d933b8';guards[str(OLD)]=sha(OLD)
    old=load(OLD);originals=dict(accepted['original_sha256'])
    originals.update({p:h for p,h in old['original_hashes'].items() if Path(p).name.lower() not in ('gameinfo.txt','ifm.dll')})
    for p,h in originals.items():assert sha(p)==h,p;guards[p]=h
    deps=load(ROOT.parent/'publication/stage/docs/build-status.json')['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    libs=run/'libraries';libs.mkdir()
    for name in ['tier0.dll','vstdlib.dll','materialsystem.dll','filesystem_stdio.dll','stdshader_dx9.dll']:
        source=GAME/'bin'/name;shutil.copyfile(source,libs/name);guards[str(source)]=sha(source)
        if name=='materialsystem.dll':assert sha(source)=='c78e414891b4d87e3922610a8bf937bca3efbaab95bced488522045998bc87f8'
        if name=='stdshader_dx9.dll':assert sha(source)=='fb09e2ddc8a99aff4ef31e3fddfdb1ca84d89379336abdab4e76e94adfa7e6f8'
    mountsFile=TEST/'20261128-registered-hull-resolved-surfaces/verify-_mdsghzo/mounts.local.txt';mounts=[(GAME/'tf_movies/maps/mtt_soldier.bsp','GAME',0)]+[(Path(s),'GAME',1) for s in mountsFile.read_text().splitlines() if s];guards[str(mountsFile)]=sha(mountsFile)
    bsp=GAME/'tf_movies/maps/mtt_soldier.bsp';data=bsp.read_bytes();td,tn=struct.unpack_from('<II',data,8+2*16);st=struct.unpack_from('<I',data,8+44*16)[0];sd=struct.unpack_from('<I',data,8+43*16)[0];names=[]
    for i in range(tn//32):
        index=struct.unpack_from('<I',data,td+i*32+12)[0];at=sd+struct.unpack_from('<I',data,st+index*4)[0];names.append(data[at:data.index(0,at)].decode('ascii'))
    assert len(names)==87
    control=run/'control-mount';(control/'materials/sfm64-private-world-fields').mkdir(parents=True)
    controls={
        'sfm64-private-world-fields/base':'LightmappedGeneric { "$surfaceprop" "metal" "$surfaceprop2" "wood" }',
        'sfm64-private-world-fields/empty':'LightmappedGeneric { "$surfaceprop" "" "$surfaceprop2" "" }',
        'sfm64-private-world-fields/patch':'patch { include "materials/sfm64-private-world-fields/base.vmt" replace { "$surfaceprop" "brick" } insert { "$surfaceprop2" "glass" } }',
    }
    for name,source in controls.items():(control/'materials'/(name+'.vmt')).write_text(source,encoding='ascii')
    mounts.insert(0,(control,'GAME',0));names.extend(controls)
    count=len(names);assert count==90
    # Guard lexical inventory paths; actual parsing and mount priority execute
    # independently inside the two file providers below.
    inventory=TEST/'20261128-world-hull-effective-materials/material-source-inventory.local.json'
    for item in load(inventory)['records']:
        if '::' not in item['source']:assert sha(item['source'])==item['sha256'];guards[item['source']]=item['sha256']
    build=subprocess.run(['cmd','/c',str(ROOT/'build_world_material_file_parameters.cmd'),str(run)],capture_output=True,text=True,timeout=240)
    (run/'build.local.log').write_text(build.stdout+build.stderr);assert build.returncode==0,build.stdout+build.stderr
    for tag in ['files-native','parameters-native','files-owned','pipeline-owned','asm']:
        log=(run/(tag+'-build.log')).read_text(errors='replace');assert not re.search(r'\bwarning\b|\berror\b',log,re.I),log
    builds={}
    for name,machine,magic in [('files_native_x86',0x14c,0x10b),('parameters_native_x86',0x14c,0x10b),('files_owned_x64',0x8664,0x20b),('file_parameters_owned_x64',0x8664,0x20b)]:
        exe=run/(name+'.exe');b=exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==machine and struct.unpack_from('<H',b,pe+24)[0]==magic
        builds[name]=dict(executable=str(exe),sha256=sha(exe),machine=hex(machine),magic=hex(magic),warnings=0)
    profiles=[('dx100-hdr',[0,1,0,0,0,0,0,0,1,0,100,0]),('dx100-ldr',[0,0,0,0,0,0,0,0,1,0,100,0])]
    runs=[];values=[]
    for profile,state in profiles:
        reference=None
        for repeat in [1,2]:
            case=run/(profile+'-'+str(repeat));case.mkdir();queries=[(name,0,state) for name in names]
            nativeInput=case/'file-requests.local.bin';nativeInput.write_bytes(request(mounts,[(name,0) for name in names]));ownedInput=case/'pipeline-requests.local.bin';ownedInput.write_bytes(request(mounts,[])[:-4]+struct.pack('<I',len(queries))+b''.join(text(name)+struct.pack('<I',prefix)+struct.pack('<12I',*q) for name,prefix,q in queries))
            nativeFiles=case/'native-files.local.bin';ownedFiles=case/'owned-files.local.bin';ownedParams=case/'owned-parameters.local.bin';projection=case/'owned-projection.local.bin';meta=case/'metadata.local.bin'
            execute(builds['files_native_x86']['executable'],[libs,nativeInput,nativeFiles],case,'native-files')
            execute(builds['file_parameters_owned_x64']['executable'],[ownedInput,ownedFiles,ownedParams,projection,meta,case/'nonexistent-engine.dll'],case,'owned-pipeline')
            assert nativeFiles.read_bytes()==ownedFiles.read_bytes(),'raw original/owned document mismatch'
            documents=decode_files(nativeFiles.read_bytes());assert len(documents)==count and all(d['ok'] and d['roots'] for d in documents)
            nativeProjection=case/'native-projection.local.bin';nativeProjection.write_bytes(b''.join(struct.pack('<12I',*state)+packet(project(d['roots'][0])) for d in documents));assert nativeProjection.read_bytes()==projection.read_bytes(),'projected document mismatch'
            nativeParams=case/'native-parameters.local.bin';execute(builds['parameters_native_x86']['executable'],[libs/'materialsystem.dll',libs,nativeProjection,nativeParams],case,'native-parameters')
            assert nativeParams.read_bytes()==ownedParams.read_bytes(),'complete initialized parameter mismatch'
            assert Path(str(nativeParams)+'.collision-fields').read_bytes()==Path(str(ownedParams)+'.collision-fields').read_bytes(),'original GetString collision fields mismatch'
            records=decode_parameters(nativeParams.read_bytes(),count)
            fieldsRaw=Path(str(nativeParams)+'.collision-fields').read_bytes();at=0;fieldRows=[]
            for _ in range(count):
                flags=struct.unpack_from('<I',fieldsRaw,at)[0];at+=4;row=[]
                for bit in [1,2]:
                    if flags&bit:
                        size=struct.unpack_from('<I',fieldsRaw,at)[0];at+=4;row.append(fieldsRaw[at:at+size].decode('ascii'));at+=size
                    else:row.append(None)
                fieldRows.append(row)
            # Independent original loader/loop/GetString evidence establishes
            # that authored empty leaves do not create these active variables,
            # and this patch insert selects glass over the base wood value.
            assert at==len(fieldsRaw) and fieldRows[-3:]==[['metal','wood'],[None,None],['brick','glass']]
            assert sum(row[0] is not None for row in fieldRows[:87])==37 and all(row[1] is None for row in fieldRows[:87])
            if reference is None:reference=(nativeFiles.read_bytes(),nativeParams.read_bytes());values.append(dict(profile=profile,records=records))
            else:assert reference==(nativeFiles.read_bytes(),nativeParams.read_bytes()),'repeat mismatch'
            runs.append(dict(profile=profile,repeat=repeat,path=str(case),raw_sha256=sha(nativeFiles),parameters_sha256=sha(nativeParams),collision_fields_sha256=sha(str(nativeParams)+'.collision-fields')))
            print('PASS world files/parameters '+profile+' repeat='+str(repeat),flush=True)
    assert closure()==frozen and all(sha(p)==h for p,h in guards.items()) and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    result=dict(status='VERIFIED REAL WORLD FILES, INITIALIZED PARAMETERS AND COLLISION STRING FIELDS',materials=87,controlled_materials=3,case_names=names,profiles=profiles,runs=runs,builds=builds,source_sha256=frozen,guards=guards,original_sha256=originals,editor_dependencies_unchanged=543,editor_rebuilt=False,limits=['Explicit ordered GAME loose/BSP-stored-ZIP mounts; full live SFM/archive/cache discovery not established.','Normal original file/patch loader and original parameter loop run in separate private processes. Complete original-loaded roots cross that test-only boundary.','GPU/initializer switches not supplied by user are explicit controlled profile values; DX100 and HDR/linear-read context are declared, not newly detected runtime settings.','Collision fields are extracted from unique initialized variable names; original variable GetString executes. A public IMaterial FindVar call and generic non-string collision-field conversions are not claimed.','No texture/proxy/GPU/editor integration or complete material lifecycle claim.'])
    (run/'initialized-values.local.json').write_text(json.dumps(values,indent=2))
    (run/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(status=result['status'],receipt=str(run/'results.json'))))
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);main(parser.parse_args().directory)
