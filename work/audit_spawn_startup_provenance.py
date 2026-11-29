"""Read-only discovery of startup inputs; operands are candidates, not call proof."""
import argparse,hashlib,json,re,struct,subprocess,tempfile
from pathlib import Path
from pe_image import Image
from audit_source_inline_numbering import DUMP
ROOT=Path(__file__).resolve().parent
TEST=Path('D:/SFM64-development-tests')
GAME=Path('F:/SteamLibrary/steamapps/common/SourceFilmmaker/game')
PRIOR=TEST/'20261128-outer-spawn-live-geometry/verify-7qgg5l4r/results.json'
PRIOR_SHA='75c07dd296ef163490d81e7539fd2f9247a32c5686abca3c5add144fc9377dbe'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def source_closure():
    out={}
    def visit(p):
        p=p.resolve();name=p.relative_to(ROOT).as_posix()
        if name in out:return
        out[name]=sha(p)
        for m in re.findall(r'^from (\w+) import ',p.read_text(),re.M):
            if (ROOT/(m+'.py')).is_file():visit(ROOT/(m+'.py'))
    visit(Path(__file__));return out
def main(directory):
    assert directory.resolve().is_relative_to(TEST.resolve());directory.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix='audit-',dir=directory));sources=source_closure();guards={str(PRIOR):PRIOR_SHA}
    assert sha(PRIOR)==PRIOR_SHA;prior=json.loads(PRIOR.read_text())
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h;guards[str(ROOT/n)]=h
    for p,h in prior['guards'].items():assert sha(p)==h;guards[p]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    server=GAME/'tf/bin/server.dll';bsp=GAME/'tf_movies/maps/mtt_soldier.bsp';image=Image(server)
    data=bsp.read_bytes();start,size=struct.unpack_from('<2I',data,8)
    entities=[dict(re.findall(r'"([^"\r\n]*)"\s*"([^"\r\n]*)"',x)) for x in re.findall(r'\{([^{}]*)\}',data[start:start+size].decode('ascii'))]
    authored=[dict(ordinal=i,fields=e) for i,e in enumerate(entities) if e.get('classname') in ('worldspawn','info_player_teamspawn','info_player_start')]
    def va(offset):
        for rva,n,raw in image.sections:
            if raw<=offset<raw+n:return image.base+rva+offset-raw
        return None
    b=image.b;p=struct.unpack_from('<I',b,60)[0];opt=p+24;sections=[]
    for i in range(struct.unpack_from('<H',b,p+6)[0]):
        at=opt+struct.unpack_from('<H',b,p+20)[0]+40*i;rva,n,raw=struct.unpack_from('<3I',b,at+12);flags=struct.unpack_from('<I',b,at+36)[0]
        if flags&0x20000000:sections.append((rva,n,raw))
    def refs(address,code_only=False):
        result=[];needle=struct.pack('<I',address);at=0
        while (at:=b.find(needle,at))>=0:
            if not code_only or any(raw<=at<raw+n for _,n,raw in sections):
                mapped=va(at)
                if mapped is not None:result.append(mapped)
            at+=1
        return result
    strings={}
    for marker in (b'info_player_teamspawn',b'CTFTeamSpawn',b'StartDisabled',b'TeamNum',b'm_bDisabled'):
        found=[];at=0
        while (at:=b.find(marker,at))>=0:
            begin=at
            while begin>0 and 32<=b[begin-1]<127:begin-=1
            end=b.find(b'\0',at)
            if end>=0 and va(begin) is not None:found.append(dict(address=va(begin),text=b[begin:end].decode('ascii',errors='replace'),references=refs(va(begin)),code_operands=refs(va(begin),True)))
            at+=len(marker)
        strings[marker.decode()]=found
    targets={hex(a):dict(all_operands=refs(a),code_operands=refs(a,True)) for a in (0x106d6c88,0x106d6c8c,0x106d6c90,0x106d6c94,0x1060eeb8,0x105a01e0,0x10635ca0,0x10636664,0x10500354)}
    file_globals={}
    for a in (0x105a01e0,0x106d6c88,0x10635ca0,0x10636664):
        try:file_globals[hex(a)]=dict(file_value=image.word(a),runtime_value='UNVERIFIED')
        except ValueError:file_globals[hex(a)]=dict(file_value='not file backed',runtime_value='UNVERIFIED')
    deps=json.loads((ROOT.parent/'publication/stage/docs/build-status.json').read_text())['editor_source_dependencies'];assert len(deps)==543 and all(sha(ROOT.parent/p)==h for p,h in deps.items())
    assert source_closure()==sources and all(sha(p)==h for p,h in guards.items())
    result=dict(status='VERIFIED STATIC INPUT DISCOVERY ONLY',server_sha256=sha(server),bsp_sha256=sha(bsp),source_sha256=sources,guards=guards,authored=authored,strings=strings,targets=targets,file_globals=file_globals,editor_dependencies_unchanged=543,limits=['Raw operand matches are reference candidates, not proven instructions/call paths. No original DLL execution or startup values established.','BSP ordinal and authored fields do not establish creation order, runtime team, disabled state or player selection.'])
    (run/'discovery.local.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(receipt=str(run/'discovery.local.json'),authored=authored,strings={k:[dict(address=hex(x['address']),text=x['text'],references=len(x['references'])) for x in v] for k,v in strings.items()},targets={k:len(v['code_operands']) for k,v in targets.items()},file_globals=file_globals),indent=2))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);main(p.parse_args().directory)
