"""Attention events and quiet sound, original executable bodies on synthetic state.

World IK/task lookup, reference ownership and allocation are serviced. IsAlive,
IsPlayer, event history selection, sound attenuation and repeat suppression execute
in the executable. No game content is read.
"""
import itertools
import random
from exe_oracle import ExeOracle, Fixture, bits, from_bits, oracle_arguments, s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX

ROOT, OLD, COPY, ENTITY, OTHER, ACTOR, MATRIX, INTEL_A, INTEL_S, TASKS, VT, CODE, VECTOR, ENTITY_MATRIX = (
    0x2010000,0x2010100,0x2020000,0x2030000,0x2031000,0x2040000,0x2050000,0x2060000,0x2061000,
    0x2070000,0x2080000,0x2081000,0x2090000,0x20A0000)
CTOR=[0x4AEDF0,0x4AF010,0x5E05B0]
CLONE=[0x4B7280,0x4B72F0,0x5E0670]
DTOR=[0x4AEEA0,0x4AF0A0,0x5DEA00]
TYPES=[0x4AEE60,0x4AF070,0x5DEA60]
LIFE=[0x4AEE70,0x4AF080,0x5DEA70]
PRIORITY=[0x4AEE90,0x4AF090,0x5DEAD0]
PARTNERS=[0x4B2,0x4BF,0x4B3]


def pointer(h): return {0:0,1:ENTITY,2:ACTOR,3:OTHER}[h]
def handle(p): return {0:0,ENTITY:1,ACTOR:2,OTHER:3}[p]
def task_pointer(h): return TASKS+h*32


def main():
    args=oracle_arguments(__doc__)
    o=ExeOracle(args.exe)
    events=[]
    vt_kind={}
    current_init=ROOT
    allocation_success=True
    looking=0;look_target=0;actor_mask=0;source_mask=0
    def snapshot(address):
        kind=vt_kind[o.read(address,'<I')[0]]
        source_offset=0xC if kind==1 else 0x14
        result=[kind,handle(o.read(address+source_offset,'<I')[0]),*o.read(address+4,'<i'),*o.read(address+8,'<B')]
        if kind==1: result += [0,0,0]
        else: result += [*o.read(address+0xC,'<B'),*o.read(address+0xE,'<2h')]
        if kind==2: result += [*o.read(address+0x18,'<I'),*o.read(address+0x1C,'<i'),*o.read(address+0x20,'<3I')]
        else: result += [0]*5
        return result
    def slot(address):
        if COPY<=address<COPY+68: return 100,COPY
        assert ROOT<=address<ROOT+512
        i=(address-ROOT)//256
        return i,ROOT+i*256
    def register(oracle,arg):
        nonlocal current_init
        index,address=slot(arg(0));current_init=address
        kind=vt_kind[o.read(address,'<I')[0]]
        assert arg(0)==address+(0xC if kind==1 else 0x14)
        events.extend([1,index,*snapshot(address)])
    def clean(oracle,arg):
        index,address=slot(arg(0));events.extend([2,index,*snapshot(address)])
    def allocate(oracle,arg):
        nonlocal current_init
        events.append(3);current_init=COPY
        oracle.zero(COPY,68)
        return COPY if allocation_success else 0
    def is_looking(oracle,arg):
        assert arg(0)==ACTOR
        events.extend([7,2]);return looking
    def look_at(oracle,arg):
        assert arg(0)==ACTOR
        events.extend([8,2]);return pointer(look_target)
    def active(oracle,arg):
        who=2 if oracle.uc.reg_read(UC_X86_REG_ECX)==INTEL_A+4 else 1
        assert oracle.uc.reg_read(UC_X86_REG_ECX) in [INTEL_A+4,INTEL_S+4]
        i=PARTNERS.index(arg(0));events.extend([9,who,arg(0)])
        mask=actor_mask if who==2 else source_mask
        return task_pointer((10 if who==2 else 20)+i) if mask&(1<<i) else 0
    o.service(0x571B70,register,pop=4)
    o.service(0x571A00,clean,pop=4)
    o.service(0x4B5570,allocate)
    o.service(0x6181A0,is_looking,pop=4)
    o.service(0x6181D0,look_at,pop=4)
    o.service(0x681740,active,pop=4)
    o.write(VT+0x10,'<I',CODE)
    o.uc.mem_write(CODE,b'\x8b\x41\x04\xc3') # synthetic task: GetTaskType returns its stored type
    for who in [10,20]:
        for i,t in enumerate(PARTNERS): o.write(task_pointer(who+i),'<Ii',VT,t)
    o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u: events.extend([10,(uc.reg_read(UC_X86_REG_ECX)-TASKS)//32]),begin=CODE,end=CODE)
    o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u: events.extend([5,handle(uc.reg_read(UC_X86_REG_ECX))]),begin=0x5E0170,end=0x5E0170)
    o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u: events.extend([6,handle(uc.reg_read(UC_X86_REG_ECX))]),begin=0x5DF8F0,end=0x5DF8F0)
    o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u: events.extend([4,1,*snapshot(current_init)]),begin=0x5E062E,end=0x5E062E)
    for address in [0x4B526C,0x4B5314]:
        o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u: events.extend([4,2]),begin=address,end=address)
    o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u: events.extend([11,2]),begin=0x4B8CA0,end=0x4B8CA0)
    def construct(kind,address,source=0,volume=60.0,time=0,pos=(1,2,3)):
        o.zero(address,68)
        if kind==2:
            o.write(VECTOR,'<3I',*map(bits,pos))
            o.call(CTOR[kind],pointer(source),bits(volume),time,VECTOR,this=address)
        else: o.call(CTOR[kind],pointer(source),this=address)
    for kind in range(3):
        construct(kind,ROOT)
        vt_kind[o.read(ROOT,'<I')[0]]=kind
    def positions(source_pos,actor_pos,matrix=False):
        o.write(ENTITY+0x14,'<I',ENTITY_MATRIX if matrix else 0)
        o.write((ENTITY_MATRIX+0x30) if matrix else ENTITY+4,'<3I',*map(bits,source_pos))
        o.write(ACTOR+0x14,'<I',MATRIX if matrix else 0)
        o.write((MATRIX+0x30) if matrix else ACTOR+4,'<3I',*map(bits,actor_pos))
    def actors(actor_state=0,source_state=0,player_type=4):
        o.write(ACTOR+0x47C,'<I',INTEL_A);o.write(ENTITY+0x47C,'<I',INTEL_S)
        o.write(ACTOR+0x530,'<i',actor_state);o.write(ENTITY+0x530,'<i',source_state)
        o.write(ACTOR+0x598,'<i',player_type)
    def emit(f,tag,inputs,outputs): f.emit(tag,*inputs,*outputs,len(events),*events)
    rng=random.Random(args.seed)
    with Fixture(args.fixture) as f:
        for kind in range(3):
            times=[-1,0,123,-2147483648] if kind==2 else [0]
            for source,time,now,allocation_success in itertools.product([0,1],times,[0,0xFFFFFFFF] if kind==2 else [0],[False,True]):
                if kind==2 and time==-1 and not source: continue
                positions((12,13,-14.5),(0,0,0),now!=0)
                o.write(0xB7CB84,'<I',now)
                events.clear();construct(kind,ROOT,source,time=time)
                initial=snapshot(ROOT)
                o.write(ROOT+4,'<i',123);o.write(ROOT+8,'<B',1)
                if kind!=1: o.write(ROOT+0xC,'<B',0);o.write(ROOT+0xE,'<2h',-32768,32767)
                o.write(0xB7CB84,'<I',(now+5)&0xFFFFFFFF)
                positions((22,23,24),(0,0,0),now!=0)
                result=o.call(CLONE[kind],this=ROOT)
                output=[*initial,int(result!=0)]
                if result: output+=snapshot(result)
                output+=snapshot(ROOT)
                if result: o.call(DTOR[kind],this=result)
                o.call(DTOR[kind],this=ROOT)
                emit(f,'L',[kind,source,time,now,int(allocation_success)],output)
        allocation_success=True
        for kind,source in itertools.product(range(3),[0,1]):
            construct(kind,ROOT,source)
            events.clear()
            emit(f,'P',[kind,source],[o.call(TYPES[kind],this=ROOT),o.call(LIFE[kind],this=ROOT),
                 o.call(PRIORITY[kind],this=ROOT),handle(o.call(0x4AEE80,this=ROOT)) if kind==0 else 0])
        sex_cases=[(1,0,0,l,t,a,b) for l,t,a,b in itertools.product([0,1],[0,1,3],range(8),range(8))]
        sex_cases += [(s,a,b,l,t,7,7) for s,a,b in [(0,0,0),(1,54,0),(1,55,0),(1,0,54),(1,0,55)] for l,t in itertools.product([0,1],[0,1])]
        sex_cases += [(2,0,0,l,t,a,0) for l,t,a in itertools.product([0,1],[0,2],range(8))]
        for source,a,b,looking,look_target,actor_mask,source_mask in sex_cases:
            actors(a,b)
            construct(0,ROOT,source)
            events.clear();result=o.call(0x4AEF00,ACTOR,this=ROOT)&255
            emit(f,'A',[source,a,b,looking,look_target,actor_mask,source_mask],[result])
        for source,state,player in itertools.product([0,1],[0,54,55],[0,1,4]):
            actors(state,0,player);construct(1,ROOT,source)
            events.clear();emit(f,'B',[source,state,player],[o.call(0x4AF100,ACTOR,this=ROOT)&255])
        construct(2,ROOT,1)
        sound_cases=[(v,(0,0,0),(x,0,0)) for v,x in itertools.product([0,-0.0,30,30.01,55,1e38,-1e38],[0,0.5,1,10,100,1e38])]
        sound_cases += [(rng.uniform(-100,150),tuple(rng.uniform(-10000,10000) for _ in range(3)),tuple(rng.uniform(-10000,10000) for _ in range(3))) for _ in range(2000)]
        for volume,pos,mic in sound_cases:
            v=bits(volume);p=list(map(bits,pos));m=list(map(bits,mic))
            o.write(ROOT+0x18,'<I',v);o.write(ROOT+0x20,'<3I',*p);o.write(VECTOR,'<3I',*m)
            events.clear();emit(f,'S',[v,*p,*m],[o.call_float(0x4B2850,0,VECTOR,this=ROOT)])
        quiet_cases=[]
        for dt,shift,old_level in itertools.product([0,1999,2000,2001,0x7FFFFFFF,0x80000000,0xFFFFFFFF],
                                               [0,from_bits(bits(1.0)-1),1.0,from_bits(bits(1.0)+1),2],
                                               [from_bits(bits(52.0)-1),52.0,from_bits(bits(52.0)+1)]):
            quiet_cases.append((1,4,0,2,1,dt,0,55.0,old_level,(shift,0,0),(0,0,0),(0,0,0)))
        quiet_cases += [(1,4,0,-1,0,0,0,v,0,(0,0,0),(0,0,0),(0,0,0))
                        for v in [from_bits(bits(30.01)-1),from_bits(bits(30.01)),from_bits(bits(30.01)+1)]]
        for _ in range(800):
            source=rng.choice([0,1,1,1]);player=rng.choice([0,1,4,4,4,4]);state=rng.choice([0,0,0,54,55])
            old_kind=rng.choice([-1,1,2,2,2]);old_source=rng.choice([0,1,1,1,3])
            time=rng.choice([0,1999,2000,2001,0x7FFFFFFF,0x80000000,0xFFFFFFF0,0xFFFFFFFF]);old_time=rng.choice([0,0xFFFFFFF0])
            pos=tuple(rng.uniform(-2,2) for _ in range(3));old_pos=tuple(rng.uniform(-2,2) for _ in range(3));mic=tuple(rng.uniform(-5,5) for _ in range(3))
            quiet_cases.append((source,player,state,old_kind,old_source,time,old_time,rng.choice([0,30,30.01,55,58,80]),rng.choice([30,52,55,58,80]),pos,old_pos,mic))
        for i,(source,player,state,old_kind,old_source,time,old_time,volume,old_volume,pos,old_pos,mic) in enumerate(quiet_cases):
            actors(state,0,player);positions((0,0,0),mic,i%2!=0)
            construct(2,ROOT,source);o.write(ROOT+0x18,'<I',bits(volume));o.write(ROOT+0x1C,'<I',time);o.write(ROOT+0x20,'<3I',*map(bits,pos))
            if old_kind!=-1:
                construct(old_kind,OLD,old_source)
                if old_kind==2: o.write(OLD+0x18,'<I',bits(old_volume));o.write(OLD+0x1C,'<I',old_time);o.write(OLD+0x20,'<3I',*map(bits,old_pos))
            o.write(INTEL_A+0x3C,'<2I',OLD if old_kind!=-1 and i%2==0 else 0,OLD if old_kind!=-1 and i%2 else 0)
            events.clear();result=o.call(0x4B5240,ACTOR,this=ROOT)&255
            emit(f,'Q',[source,player,state,old_kind,old_source,time,old_time,bits(volume),bits(old_volume),
                        *map(bits,pos),*map(bits,old_pos),*map(bits,mic)],[result])

if __name__=='__main__':
    main()
