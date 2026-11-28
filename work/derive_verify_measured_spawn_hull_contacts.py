from pathlib import Path
root=Path(__file__).resolve().parent
text=(root/'verify_registered_hull_resolved_surfaces.py').read_text()
text=text.replace('verify_registered_hull_resolved_surfaces.py','verify_measured_spawn_hull_contacts.py').replace('probe_registered_hull_resolved_surfaces.cpp','probe_measured_spawn_hull_contacts.cpp').replace('build_registered_hull_resolved_surfaces.cmd','build_measured_spawn_hull_contacts.cmd').replace('registered_hull_resolved_surfaces_'+"'+arch+'",'measured_spawn_hull_contacts_'+"'+arch+'")
text=text.replace("'pe_image.py',", "'pe_image.py','derive_measured_spawn_hull_contacts.py','derive_verify_measured_spawn_hull_contacts.py',")
setup='''    accepted=TEST/'20261128-registered-hull-resolved-surfaces/verify-_mdsghzo/results.json'
    assert sha(accepted)=='c6f243e103e30a8c481c854672a17434fc35eec08690d2b4ee615862e757ddb3'
    prior=load(accepted);refs[str(accepted)]=sha(accepted)
    for n,h in prior['source_sha256'].items():assert sha(ROOT/n)==h,n;guards[str(ROOT/n)]=h
    for b in prior['builds'].values():assert sha(b['executable'])==b['sha256'];guards[b['executable']]=b['sha256']
    server=GAME/'tf/bin/server.dll';serverImage=Image(server)
    assert sha(server)==originals[str(server)]
    boundsFunction=serverImage.word(0x10506404+0x78)
    assert boundsFunction==0x102f6b50
    at=serverImage.offset(boundsFunction);assert serverImage.b[at:at+1]==b'\\xb8' and serverImage.b[at+5:at+6]==b'\\xc3'
    boundsAddress=serverImage.u32(at+1);assert boundsAddress==0x105ec6b8
    view,*bounds=struct.unpack_from('<3f6f',serverImage.b,serverImage.offset(boundsAddress))[:1], # replaced below
'''
setup=setup.replace("    view,*bounds=struct.unpack_from('<3f6f',serverImage.b,serverImage.offset(boundsAddress))[:1], # replaced below\n",'''    boundValues=struct.unpack_from('<9f',serverImage.b,serverImage.offset(boundsAddress))
    minimum=boundValues[3:6];maximum=boundValues[6:9]
    assert minimum==(-24.,-24.,0.) and maximum==(24.,24.,82.)
    bsp=GAME/'tf_movies/maps/mtt_soldier.bsp';raw=bsp.read_bytes()
    offset,length=struct.unpack_from('<II',raw,8);assert raw[:4]==b'VBSP' and offset+length<=len(raw)
    entityText=raw[offset:offset+length].decode('ascii').rstrip('\\0')
    spawns=[];queryBytes=bytearray();expectedRays=bytearray()
    f32=lambda x:struct.unpack('<f',struct.pack('<f',x))[0]
    for ordinal,block in enumerate(re.findall(r'\\{([^{}]*)\\}',entityText)):
        fields=dict(re.findall(r'"([^"\\n]*)"\\s*"([^"\\n]*)"',block))
        if fields.get('classname') not in ('info_player_start','info_player_teamspawn'):continue
        start=tuple(f32(float(x)) for x in fields['origin'].split());assert len(start)==3
        end=(*start[:2],f32(start[2]-500.))
        queryBytes.extend(struct.pack('<12f',*start,*end,*minimum,*maximum))
        middle=tuple(f32(f32(a+b)*.5) for a,b in zip(minimum,maximum))
        center=tuple(f32(a+b) for a,b in zip(start,middle));delta=tuple(f32(b-a) for a,b in zip(start,end))
        extents=tuple(f32(f32(b-a)*.5) for a,b in zip(minimum,maximum))
        ray=bytearray(80);struct.pack_into('<3f',ray,0,*center);struct.pack_into('<3f',ray,16,*delta)
        struct.pack_into('<3f',ray,32,*(-x for x in middle));struct.pack_into('<3f',ray,48,*extents);ray[69]=1
        expectedRays.extend(ray);spawns.append(dict(ordinal=ordinal,classname=fields['classname'],origin=start,angles=fields.get('angles'),team=fields.get('TeamNum'),disabled=fields.get('StartDisabled')))
    assert [s['ordinal'] for s in spawns]==[51,52,53,78]
    queryFile=run/'spawn-queries.local.bin';queryFile.write_bytes(queryBytes)
    expectedRays=bytes(expectedRays)*2;rayHash=hashlib.sha256(expectedRays).hexdigest()
''')
needle="    p=subprocess.run(['cmd','/c',str(ROOT/'build_measured_spawn_hull_contacts.cmd')"
assert needle in text
text=text.replace(needle,setup+needle)
text=text.replace('for profile in [0,1]:','for profile in [0]:').replace('9632','8')
text=text.replace('SFM64_NATIVE_SURFACE_PROPERTIES=str(nativePropertyFile))','SFM64_NATIVE_SURFACE_PROPERTIES=str(nativePropertyFile),SFM64_SPAWN_QUERIES=str(queryFile))')
text=text.replace("assert sha(str(output)+'.rays')==RAY_SHA", "assert Path(str(output)+'.rays').read_bytes()==expectedRays")
text=text.replace("    assert totals['prop_winners']>0 and totals['world_winners']>0 and totals['misses']>0 and totals['leaf_hits']>0", "    assert totals['queries']==8")
text=text.replace("assert at==len(events) and event_counts[1]>0 and event_counts[3]>0", "assert at==len(events)")
text=text.replace('VERIFIED REGISTERED HULL TRACE WITH CONFIGURED SURFACE NAMES','VERIFIED MEASURED BENCHMARK SPAWN HULL CONTACTS')
text=text.replace('profiles=2','profiles=1')
text=text.replace("result=dict(surface_reference=", "result=dict(spawns=spawns,hull_minimum=minimum,hull_maximum=maximum,bounds_function=hex(boundsFunction),bounds_address=hex(boundsAddress),query_sha256=sha(queryFile),ray_sha256=rayHash,surface_reference=")
text=text.replace("limits=['Actual benchmark poses", "limits=['All four map spawn origins are explicit inputs; no live team/spawn selection, placement routine, transform setter or server trace-filter wrapper executes in this contact gate. Mode0, static world/props only; dynamic entities and full placement remain unverified.','Actual benchmark poses")
(root/'verify_measured_spawn_hull_contacts.py').write_text(text)
