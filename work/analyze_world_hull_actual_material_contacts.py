"""Summarize actual material IDs observed by the accepted trace receipt."""
import hashlib,json,re,struct,sys
from pathlib import Path

def sha(p): return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def decode_table(raw):
    at=0
    def u32():
        nonlocal at
        v=struct.unpack_from('<I',raw,at)[0];at+=4;return v
    def u16():
        nonlocal at
        v=struct.unpack_from('<H',raw,at)[0];at+=2;return v
    entries=[]
    for _ in range(u32()):
        n=u32();name=raw[at:at+n].decode('ascii');at+=n;entries.append({'name':name,'property':u16(),'flags':u16()})
    mapping=[u32() for _ in range(u32())]
    pairs=[[u16(),u16()] for _ in range(u32())]
    if at!=len(raw):raise ValueError('table wire trailing bytes')
    return entries,mapping,pairs
def main(outer_path):
    outer_path=Path(outer_path);outer=json.loads(outer_path.read_text())
    line=next(x for x in outer['trace_receipt_output'].splitlines() if x.startswith('{"status"'))
    inner_path=Path(json.loads(line)['receipt']);inner=json.loads(inner_path.read_text())
    if inner['trace_profiles']!=[0,3] or len(inner['runs'])!=16:raise ValueError('trace run matrix')
    profile_meta={x['name']:x for x in outer['profiles']};out=[]
    for name in ('dx100-hdr','dx100-ldr'):
        meta=profile_meta[name];table_path=Path(meta['native_table'])
        if sha(table_path)!=meta['native_table_sha256']:raise ValueError('native table changed')
        entries,mapping,pairs=decode_table(table_path.read_bytes())
        entry_by_id={}
        for e in entries:entry_by_id.setdefault(e['property'],[]).append(e['name'])
        modes=[]
        for mode in (0,3):
            run=next(r for r in inner['runs'] if r['scenario']==name and r['trace_mode']==mode and r['architecture']=='x86' and r['repeat']==1)
            path=Path(run['output']);stream=Path(str(path)+'.owned-physics').read_bytes()
            if hashlib.sha256(stream).hexdigest()!=run['streams']['physics'] or len(stream)!=9632*92:raise ValueError('trace stream hash or size')
            counts={};surfaces={};world_hits=0;hit_records=0
            for at in range(0,len(stream),92):
                frac=struct.unpack_from('<f',stream,at+44)[0];solid=stream[at+54] or stream[at+55]
                if frac<1 or solid:hit_records+=1
                entity=struct.unpack_from('<Q',stream,at+80)[0];box=struct.unpack_from('<I',stream,at+88)[0]
                if not entity or box:continue
                world_hits+=1;prop=struct.unpack_from('<H',stream,at+68)[0]
                sid=struct.unpack_from('<Q',stream,at+60)[0]
                counts[prop]=counts.get(prop,0)+1;surfaces[sid]=surfaces.get(sid,0)+1
            modes.append({'trace_mode':mode,'trace_selector':0 if mode==0 else 1,'hit_records_all':hit_records,'world_contact_records':world_hits,'world_contact_property_ids':[{'id':k,'contacts':v,'material_names':entry_by_id.get(k,[])} for k,v in sorted(counts.items())],'world_surface_ids':[{'id':str(k),'contacts':v} for k,v in sorted(surfaces.items())]})
        out.append({'material_profile':name,'field_sha256_original':meta['original_fields_sha256'],'field_sha256_owned':meta['owned_fields_sha256'],'native_table_sha256':meta['native_table_sha256'],'material_count':len(entries),'texinfo_mapping_count':len(mapping),'displacement_pair_count':len(pairs),'entry_property_ids':sorted(set(e['property'] for e in entries)),'displacement_property_pairs':sorted({tuple(x) for x in pairs}),'trace_modes':modes})
    result={'status':'VERIFIED CONTACT COVERAGE DERIVED FROM HASHED TRACE STREAMS','outer_receipt':str(outer_path),'trace_receipt':str(inner_path),'trace_receipt_sha256':sha(inner_path),'profiles':out}
    target=outer_path.parent/'material-contact-coverage.local.json';target.write_text(json.dumps(result,indent=2)+'\n')
    outer['contact_coverage']={'path':str(target),'sha256':sha(target),'analyzer_sha256':sha(Path(__file__))}
    outer_path.write_text(json.dumps(outer,indent=2)+'\n')
    print(json.dumps({'status':result['status'],'coverage':str(target),'sha256':sha(target),'profiles':len(out)}))
if __name__=='__main__':main(sys.argv[1])
