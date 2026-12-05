"""Global event delivery and gunshot event bodies, synthetic objects only.

Constructors, editable/full clones, destructors, CVector::Normalise and the
whizzed-by predicate execute as original instructions. Only reference ownership,
event-pool allocation/free and destination event queues are host services.
"""
import itertools
import random
from exe_oracle import ExeOracle, Fixture, bits, from_bits, oracle_arguments
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ
from unicorn.x86_const import UC_X86_REG_ECX

EVENTS, COPIES, ENTITY, DRIVER, PED, MATRIX, GROUP, INTEL, GLOBAL, NORM = (
    0x2010000,0x2020000,0x2030000,0x2031000,0x2040000,0x2050000,0x2060000,0x2070000,0x2080000,0x2090000)
COPY_STRIDE=68 # CEvent pool slot size (CPool::Delete divisor)
CTOR=[0x4AC610,0x4B1FD0,0x4B1B60]
DESTRUCTOR=[0x4AC720,0x4B2070,0x4B1C10]
CLONE=[0x4B6B20,0x4B7AC0,0x4B7960]


def main():
    args=oracle_arguments(__doc__)
    o=ExeOracle(args.exe)
    vt_kind={}
    events=[]
    allocation_index=0
    allocation_success=True
    count_change=0
    queue_calls=0
    deleted_pointer=0
    def entity_handle(ptr):
        return {0:0,ENTITY:1,DRIVER:2}[ptr]
    def slot_id(address):
        if EVENTS<=address<EVENTS+16*256: return (address-EVENTS)//256
        assert COPIES<=address<COPIES+16*COPY_STRIDE
        return 100+(address-COPIES)//COPY_STRIDE
    def snapshot(address):
        kind=vt_kind[o.read(address,'<I')[0]]
        result=[kind,entity_handle(o.read(address+0x14,'<I')[0]),*o.read(address+4,'<i'),
                *o.read(address+8,'<B'),*o.read(address+0xC,'<B'),*o.read(address+0xE,'<2h')]
        if kind==2: result += [0]*7
        else: result += [*o.read(address+0x18,'<6I'),*o.read(address+0x30,'<B')]
        return result
    def register(oracle,arg):
        address=arg(0)-0x14
        events.extend([2,slot_id(address),*snapshot(address)])
    def clean(oracle,arg):
        address=arg(0)-0x14
        events.extend([3,slot_id(address),*snapshot(address)])
    def allocate(oracle,arg):
        nonlocal allocation_index
        current=allocation_index;allocation_index+=1
        events.extend([1,current])
        if not allocation_success: return 0
        address=COPIES+current*COPY_STRIDE
        oracle.zero(address,COPY_STRIDE)
        oracle.write(0x20A0000+current,'<B',current)
        return address
    def release(oracle,arg):
        events.extend([4,slot_id(arg(0))])
    def queue(oracle,arg,ped):
        nonlocal queue_calls
        copy=arg(0)
        if ped:
            assert arg(1)==0
            assert oracle.uc.reg_read(UC_X86_REG_ECX)==INTEL+0x68
        else: assert oracle.uc.reg_read(UC_X86_REG_ECX)==GROUP+0x30
        events.extend([5,int(ped),slot_id(copy),*snapshot(copy)])
        queue_calls+=1
        if queue_calls==1 and count_change: oracle.write(GLOBAL+8,'<i',count_change)
    o.service(0x571B70,register,pop=4)
    o.service(0x571A00,clean,pop=4)
    o.service(0x4B5570,allocate)
    o.service(0x4B5630,release)
    o.service(0x5F7470,lambda oracle,arg: queue(oracle,arg,False),pop=4)
    o.service(0x4AB420,lambda oracle,arg: queue(oracle,arg,True),pop=8)
    def construct(kind,address,source,origin,target,silent):
        if kind==0: o.call(CTOR[kind],ENTITY if source else 0,*origin,*target,silent,this=address)
        elif kind==1:
            o.write(NORM,'<6I',*origin,*target)
            o.call(CTOR[kind],ENTITY if source else 0,NORM,NORM+12,silent,this=address)
        else: o.call(CTOR[kind],ENTITY if source else 0,this=address)
    zero=[bits(0.0)]*3
    for kind in range(3):
        o.zero(EVENTS,256)
        construct(kind,EVENTS,0,zero,zero,0)
        vt_kind[o.read(EVENTS,'<I')[0]]=kind
    # Scalar deleting destructors inline CPool::Delete. Execute that bookkeeping on
    # a synthetic pool and trace its free-bit write rather than replacing a destructor.
    pool,flags=0x20B0000,0x20A0000
    o.write(0xB744AC,'<I',pool)
    o.write(pool,'<4I',COPIES,flags,128,127)
    o.uc.mem_write(flags,bytes([0x80])*128)
    def deleting(uc,address,size,user):
        nonlocal deleted_pointer
        deleted_pointer=uc.reg_read(UC_X86_REG_ECX)
    def freed(uc,access,address,size,value,user):
        events.extend([4,slot_id(deleted_pointer)])
    for vt in vt_kind:
        address=o.read(vt,'<I')[0]
        o.uc.hook_add(UC_HOOK_CODE,deleting,begin=address,end=address)
    o.uc.hook_add(UC_HOOK_MEM_WRITE,freed,begin=flags,end=flags+127)
    o.uc.hook_add(UC_HOOK_MEM_READ,lambda uc,a,p,z,v,u: events.extend([6,1]),begin=ENTITY+0x460,end=ENTITY+0x463)
    rng=random.Random(args.seed)
    def emit(f,tag,inputs,outputs):
        f.emit(tag,*inputs,*outputs,len(events),*events)
    with Fixture(args.fixture) as f:
        coords=[bits(1.25),bits(-0.0),0x7FC01234,bits(-9.0),bits(12.5),bits(1000.0)]
        for kind,source,silent,full,allocation_success in itertools.product(range(3),[0,1],[0,1],[0,1],[False,True]):
            if full and not allocation_success: continue
            allocation_index=0;events.clear()
            construct(kind,EVENTS,source,coords[:3],coords[3:],silent)
            initial=snapshot(EVENTS)
            o.write(EVENTS+4,'<i',123)
            o.write(EVENTS+8,'<B',1)
            o.write(EVENTS+0xC,'<B',0)
            o.write(EVENTS+0xE,'<2h',-32768,32767)
            result=o.call(0x420ED0 if full else CLONE[kind],this=EVENTS)
            output=[*initial,int(result!=0)]
            if result: output+=snapshot(result)
            output+=snapshot(EVENTS)
            if result: o.call(DESTRUCTOR[kind],this=result)
            o.call(DESTRUCTOR[kind],this=EVENTS)
            emit(f,'L',[kind,source,silent,full,int(allocation_success)],output)
        allocation_success=True
        for source,entity_type,ped_type in itertools.product([0,1],[0,1,2,3,7],[-2147483648,-1,0,1,2,4,2147483647]):
            o.write(EVENTS+0x14,'<I',ENTITY if source else 0)
            o.write(ENTITY+0x36,'<B',entity_type|0x80)
            o.write(ENTITY+0x598,'<i',ped_type)
            events.clear()
            emit(f,'C',[source,entity_type,ped_type],[o.call(0x4AC810,this=EVENTS)&255])
        for source,driver in itertools.product([0,1],[0,1]):
            o.write(EVENTS+0x14,'<I',ENTITY if source else 0)
            o.write(ENTITY+0x460,'<I',DRIVER if driver else 0)
            events.clear()
            emit(f,'K',[source,driver],[o.call(0x4B1BD0,this=EVENTS),o.call(0x4B1BE0,this=EVENTS),
                 o.call_float(0x4B1BF0,this=EVENTS),o.call(0x4B1C00,this=EVENTS),entity_handle(o.call(0x4B1CA0,this=EVENTS))])
        vectors=[[0,0x80000000,0x80000000],[bits(1),bits(1),bits(1)],
                 [bits(1e-40),bits(-1e-40),bits(1e-40)],[bits(1e38),bits(1e38),bits(-1e38)]]
        vectors += [[bits(rng.uniform(-100,100)) for _ in range(3)] for _ in range(500)]
        while len(vectors)<2000:
            vector=[rng.getrandbits(32) for _ in range(3)]
            if all((x&0x7F800000)!=0x7F800000 for x in vector): vectors.append(vector)
        for vector in vectors:
            o.write(NORM,'<3I',*vector);o.call(0x59C910,this=NORM)
            events.clear();emit(f,'V',vector,list(o.read(NORM,'<3I')))
        points=[]
        for direction in [(1,0,0),(0,0,1),(1,0,1),(0,0,0)]:
            for x,y,z in itertools.product([-1,0,1,4,100],[0,from_bits(bits(2.0)-1),2.0,from_bits(bits(2.0)+1)],[0,1,100]):
                points.append(((0,0,0),direction,(x,y,z)))
        for _ in range(2000):
            origin=tuple(rng.uniform(-10000,10000) for _ in range(3))
            target=tuple(origin[i]+rng.uniform(-2000,2000) for i in range(3))
            ped=tuple(origin[i]+rng.uniform(-4,4) for i in range(3))
            points.append((origin,target,ped))
        points += [((0,0,0),(1e38,1e38,0),(1e38,1e38,0)),
                   ((0,0,0),(1e-40,1e-40,0),(1,1,0)),
                   ((0,0,0),(3e38,-3e38,1e30),(1,1,1e38)),
                   ((-3e38,0,0),(3e38,0,0),(1,0,0)),
                   ((10000.25,10000.5,0),(10001.25,10001.5,1),(10003.25,10001.5,1))]
        construct(1,EVENTS,0,zero,zero,0)
        for i,(origin,target,ped) in enumerate(points):
            origin=list(map(bits,origin));target=list(map(bits,target));ped=list(map(bits,ped))
            player_type=[0,1,4][i%3] if i%7==0 else 4
            ped_state=[0,54,55][i%3] if i%11==0 else 0
            matrix=i%2
            o.zero(PED,0x800);o.write(PED+0x598,'<i',player_type);o.write(PED+0x530,'<i',ped_state)
            o.write(PED+0x14,'<I',MATRIX if matrix else 0)
            o.write((MATRIX+0x30) if matrix else PED+4,'<3I',*ped)
            o.write(EVENTS+0x18,'<6I',*origin,*target)
            result=o.call(0x4B5120,PED,this=EVENTS)&255
            events.clear();emit(f,'W',[player_type,ped_state,matrix,*origin,*target,*ped],[result])
        for ped,count,count_change in itertools.product([0,1],[0,1,3],[0,1,3]):
            allocation_index=0;queue_calls=0;allocation_success=True
            o.zero(GLOBAL,0x100)
            o.write(PED+0x47C,'<I',INTEL)
            for i in range(3):
                construct(i,EVENTS+i*256,1,coords[:3],coords[3:],i%2)
                o.write(EVENTS+i*256+0xE,'<2h',100+i,-10-i)
                o.write(EVENTS+i*256+0xC,'<B',i%2)
            o.write(GLOBAL+8,'<i',count)
            o.write(GLOBAL+0xC,'<3I',EVENTS,EVENTS+256,EVENTS+512)
            events.clear()
            o.call(0x4AB9C0 if ped else 0x4AB8A0,PED if ped else GROUP,this=GLOBAL)
            emit(f,'G',[ped,count,count_change],[o.read(GLOBAL+8,'<i')[0],allocation_index])

if __name__=='__main__':
    main()
