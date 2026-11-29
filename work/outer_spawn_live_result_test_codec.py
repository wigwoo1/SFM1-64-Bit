"""Independent assertions for the small composed outer/cache/live fixture."""
import hashlib,struct
def selections(raw):
    at=request=0;rows=[]
    profiles=[(2,0,1,0),(2,1,1,0),(2,1,1,0),(2,2,0,0),(0,3,1,0),(1,0,1,2),(2,0,1,0),(3,5,1,4)]
    expected_selected=[79,79,94,98,98,0,79,94]
    expected_typed=[79,79,94,0,99,99,79,94]
    while at<len(raw):
        face,scenario,team,cache,present,world,selected,typed,*tail=struct.unpack_from('<13I',raw,at);at+=52;caches=tail[:4];n=tail[4]
        assert face<2 and scenario<8 and (team,cache,present,world)==profiles[scenario]
        assert selected==expected_selected[scenario] and typed==expected_typed[scenario]
        initial=0xffffffff if cache==0 else 0x70061 if cache==3 else ((8 if cache==2 else 7)<<16)|78
        expected=[0x11110000,0x22220001,0x33330002,0x44440003];expected[team]=initial
        if scenario in (0,1,7):expected[team]=0x70000|(selected-1)
        assert caches==expected
        words=struct.unpack_from('<'+'I'*n,raw,at);at+=4*n;flags=struct.unpack_from('<97I',raw,at);at+=388;assert not any(flags)
        i=lookups=types=bounds=folds=handles=warnings=worlds=outer_types=0;previous=[];geometry=[];outer_seen=False
        while i<len(words):
            kind=words[i]
            if outer_seen:assert kind in (10,11)
            if kind==3:handles+=1;assert 1<=words[i+1]<=97;i+=2
            elif kind==4:folds+=1;assert words[i+1]<128;i+=2
            elif kind==5:bounds+=1;i+=1
            elif kind==8:types+=1;assert 1<=words[i+1]<=97 and words[i+2]==1;i+=3
            elif kind==9:lookups+=1;previous.append(words[i+1]);assert words[i+1]<=97;i+=2
            elif kind==10:worlds+=1;assert words[i+1]==98;i+=2
            elif kind==11:warnings+=1;assert words[i+1]==int(team>=2);i+=2
            elif kind==12:
                outer_seen=True;outer_types+=1;identity,result=words[i+1:i+3];assert identity==result==(0 if scenario==3 else typed);i+=3
            elif kind==6:
                identity,group,mask=words[i+1:i+4];assert identity in (79,94,95) and group in (0,8) and mask==0x201400b
                trace=struct.pack('<23I',*words[i+16:i+39]);fraction,allsolid,startsolid=words[i+39:i+42]
                assert fraction==struct.unpack_from('<I',trace,44)[0] and allsolid==trace[54] and startsolid==trace[55]
                geometry.append(dict(request=request,identity=identity,group=group,query_sha256=hashlib.sha256(struct.pack('<12I',*words[i+4:i+16])).hexdigest(),trace_sha256=hashlib.sha256(trace).hexdigest(),fraction=struct.unpack_from('<f',trace,44)[0],startsolid=startsolid));request+=1;i+=42
            else:raise AssertionError(('unexpected event or missing/dirty service',kind))
        assert i==len(words)
        assert outer_types==int(team>=2) and warnings==int(scenario in (3,5)) and worlds==int(scenario in (3,4))
        if team>=2:
            assert previous and previous[0]==(79 if cache==1 else 0)
        else:assert not previous and not types and not bounds and not handles and not folds
        if scenario in (0,1,7):assert len(geometry)==1 and geometry[0]['group']==0 and geometry[0]['fraction']==1 and geometry[0]['startsolid']==0
        elif scenario==6:assert len(geometry)==4 and {g['group'] for g in geometry}=={0,8} and all(g['startsolid']==1 for g in geometry)
        else:assert not geometry
        rows.append(dict(face=face,scenario=scenario,team=team,cache_mode=cache,selected=selected,typed=typed,caches=caches,lookups=lookups,types=types,bounds=bounds,folds=folds,handles=handles,warning_calls=warnings,world_callbacks=worlds,outer_type_calls=outer_types,geometry=geometry))
    assert at==len(raw) and len(rows)==16 and {(r['face'],r['scenario']) for r in rows}=={(f,s) for f in range(2) for s in range(8)}
    assert request==14 and all(sum(r[key] for r in rows)>0 for key in ('folds','handles','lookups','types','bounds','warning_calls','world_callbacks','outer_type_calls'))
    return rows
