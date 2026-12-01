# Independent new forced-Init expected sequence, not reference output.
"""Independent authored unified final factory snapshot expectations."""
import struct
from verify_round_rules_reference import extra_fields as round_extra
def inherited_part():
    # Authored independent profile, not parsed from reference/native output.
    wire=bytearray();labels=[]
    def word(name,value):labels.append((len(wire),name));wire.extend(struct.pack('<I',value))
    def text(name,value):b=value.encode('ascii');word(name+'.length',len(b));labels.append((len(wire),name));wire.extend(b)
    callbacks=[['owned_observe','cfg-first'],['owned_observe','cfg-second','two words'],['owned_observe','listen-config'],['owned_observe','map-config'],['owned_observe','cfg-first'],['owned_observe','cfg-second','two words']]
    hooks=['owned_observe cfg-first','owned_observe cfg-second "two words"','owned_observe cfg-second "two words"','owned_observe listen-config','owned_observe listen-config','owned_observe map-config','owned_observe map-config','owned_observe cfg-first','owned_observe cfg-second "two words"','owned_observe cfg-second "two words"']
    defaults=[('skill','1',0x1000080),('servercfgfile','server.cfg',0),('lservercfgfile','listenserver.cfg',0),('nextlevel','',0x104)]
    bounds=[0]*21
    for i in (9,10,11,18,20):bounds[i]=0xffffffff
    bounds[14]=0x7f7fffff
    for phase in range(4):
        live=phase in (1,2);constructed=phase>0;controls_live=phase<3;tick=(0,1,3,3)[phase];pending=2 if phase==1 else 0
        prefix=f'phase{phase}.'
        w=lambda n,v:word(prefix+n,v)
        t=lambda n,v:text(prefix+n,v)
        w('phase',phase);w('owner.live',int(live))
        if live:w('owner.class',1);w('owner.next',0);t('owner.name','CGameRules');w('owner.reserved',0)
        w('current_rules',int(live));w('service.header',1);w('service.reserved',0);w('service.buffer',int(constructed));w('service.limit',int(constructed))
        for i,v in enumerate(bounds):w(f'bounds[{i}]',v)
        for name,v in [('systems.started',0),('systems.other_pending',1),('systems.per_frame_pending',int(constructed)),('systems.count',0),('systems.per_frame_count',0)]:w(name,v)
        w('global_system.stage',2 if phase==3 else 1);w('global_system.next',0);t('global_system.name','CGlobalState')
        for slot in range(5):w(f'queue[{slot}].tick',tick);w(f'queue[{slot}].pending',pending if slot==4 else 0);w(f'queue[{slot}].processing',0)
        w('pending.count',pending)
        if pending:
            w('pending.due',1);t('pending.text','exec listenserver.cfg');w('pending_map.due',1);t('pending_map.text','exec owned_map.cfg')
        w('effective_skill',int(constructed));w('entries.count',int(live))
        if live:t('entry.name','skill.cfg');t('entry.map','owned_map');w('entry.state',1)
        for index,(name,value,flags) in enumerate(defaults):
            key=f'control[{index}].';t(key+'name',name);w(key+'registered',int(controls_live));w(key+'flags',flags);w(key+'string_live',int(controls_live));w(key+'capacity',len(value)+1);w(key+'float_bits',0x3f800000 if index==0 else 0);w(key+'integer',int(index==0))
            if controls_live:t(key+'text',value)
        w('voice.capacity',2 if live else 0);w('voice.grow',0);w('voice.count',int(live))
        if live:
            w('menu.capacity',1);w('menu.grow',0);w('menu.count',1);w('item.concept',0);w('item.show_subtitle',1);w('item.distance',0);labels.append((len(wire),prefix+'item.activity64'));wire.extend(b'owned_activity'+bytes(50))
        count=(0,2,6,6)[phase];observations=(0,3,10,10)[phase];w('callbacks.count',count)
        for i,row in enumerate(callbacks[:count]):w(f'callback[{i}].argc',len(row));[t(f'callback[{i}].arg[{j}]',arg) for j,arg in enumerate(row)]
        w('hooks.count',observations)
        for i,value in enumerate(hooks[:observations]):t(f'hook[{i}]',value)
        w('config_reads',(0,1,4,4)[phase])
    return bytes(wire),labels

def extra_fields():
    data=bytearray(round_extra())
    def word(at,value):struct.pack_into('<I',data,at-36,value)
    word(0x23c,0);word(0x45c,2);word(0x460,42);data[0x464-36]=1
    for at in (0x5b8,0x5bc,0x5c4,0x5c8,0x5cc):word(at,0xffffffff)
    return bytes(data)
def oracle():
    old,labels=inherited_part();starts=[next(offset for offset,name in labels if name==f'phase{i}.phase') for i in range(4)]+[len(old)]
    wire=bytearray();outlabels=[]
    for phase in range(4):
        delta=len(wire)-starts[phase]
        outlabels.extend((offset+delta,name) for offset,name in labels if starts[phase]<=offset<starts[phase+1]);wire.extend(old[starts[phase]:starts[phase+1]])
        if phase in (1,2):outlabels.append((len(wire),f'phase{phase}.all_final_fields'));wire.extend(extra_fields())
        outlabels.append((len(wire),f'phase{phase}.team_scores128'));wire.extend(bytes(128));wire.extend(bytes(512));wire.extend(struct.pack('<2I',0,int(phase>0)))
    return bytes(wire),outlabels

def service_oracle():
    out=bytearray()
    def word(v):out.extend(struct.pack('<I',v))
    def text(s):b=s.encode('ascii');word(len(b));out.extend(b)
    names=('teamplay_point_captured','teamplay_capture_blocked','teamplay_round_win','teamplay_flag_event','player_escort_score')
    for phase in range(4):
        word(phase)
        for i in range(3):
            value=int(i==0 and phase>0);word(2 if phase==3 else 1);word(4 if i else 2);word(0x3f800000 if value else 0);word(value);text('' if phase==3 else 'RED' if i==1 else 'BLU' if i==2 else '1' if value else '0')
        word(8 if phase else 0);word(int(phase in (1,2)))
        for name in names:text(name);word(8 if phase else 0);word(int(phase in (1,2)))
    return bytes(out)
