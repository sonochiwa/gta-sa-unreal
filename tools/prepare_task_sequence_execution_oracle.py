"""Task sequence pool and UseSequence bodies on synthetic task objects.

Only synthetic leaf task interfaces and allocation are serviced. Pool flushing,
repeat/index arithmetic, reference counting, nested progress and fatal aborts run
in the original executable, without replacing their gameplay callees.
"""
import itertools
import random
from exe_oracle import ExeOracle, Fixture, oracle_arguments, s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX

POOL, OPEN, ACTIVE = 0xC178F0,0xC17898,0x8D2E98
TASK, ALLOC, CHILD, LEAVES, VT, EVENT, EVT = 0x2010000,0x2011000,0x2020000,0x2040000,0x2070000,0x2080000,0x2081000
ACTOR=0x2090000


def pointer(handle): return LEAVES+handle*64 if handle else 0

def handle(ptr):
    if not ptr: return 0
    if ptr in [CHILD,ALLOC]: return 999
    assert LEAVES<=ptr<LEAVES+701*64
    return (ptr-LEAVES)//64


def main():
    args=oracle_arguments(__doc__)
    o=ExeOracle(args.exe)
    events=[]
    clone_success=True
    clone_type=77
    abort_result=False
    def leaf_clone(oracle,arg):
        events.extend([1,handle(oracle.uc.reg_read(UC_X86_REG_ECX))])
        oracle.zero(CHILD,64)
        oracle.write(CHILD,'<I',VT)
        oracle.write(CHILD+0x10,'<3i',4,5,9)
        return CHILD if clone_success else 0
    def leaf_delete(oracle,arg):
        h=handle(oracle.uc.reg_read(UC_X86_REG_ECX))
        assert arg(0)==1
        if h<=512:
            index,slot=divmod(h-1,8)
            visible=handle(oracle.read(POOL+index*64+0x10+slot*4,'<I')[0])
            opened=oracle.read(OPEN+index,'<B')[0]
            flush=oracle.read(POOL+index*64+0x38,'<B')[0]
        else:
            visible=handle(oracle.read(TASK+8,'<I')[0]);opened=flush=0
        events.extend([2,h,visible,opened,flush])
    def get_type(oracle,arg):
        events.extend([5,handle(oracle.uc.reg_read(UC_X86_REG_ECX))])
        return clone_type
    def abort(oracle,arg):
        assert arg(0)==ACTOR
        events.extend([3,handle(oracle.uc.reg_read(UC_X86_REG_ECX)),s32(arg(1)),int(arg(2)!=0)])
        return int(abort_result)
    def allocate(oracle,arg):
        assert arg(0)==0x1C
        events.append(6)
        oracle.zero(ALLOC,64)
        return ALLOC
    o.write(VT,'<7I',VT+0x100,VT+0x110,0,0,VT+0x120,0,VT+0x130)
    o.service(VT+0x100,leaf_delete,pop=4)
    o.service(VT+0x110,leaf_clone)
    o.service(VT+0x120,get_type)
    o.service(VT+0x130,abort,pop=12)
    o.service(0x61A5A0,allocate)
    o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,d: events.extend([5,handle(uc.reg_read(UC_X86_REG_ECX))]),begin=0x635490,end=0x635490)
    o.write(EVT,'<2I',0,EVT+0x100)
    o.service(EVT+0x100,lambda oracle,arg: oracle.read(EVENT+4,'<i')[0])
    for i in range(1,701): o.write(pointer(i),'<I',VT)
    def sequence(index): return POOL+index*64
    def state(id=3,progress=0,nested=-1,repeat=0):
        o.zero(TASK,64)
        o.write(TASK,'<I',0x86E518)
        o.write(TASK+4,'<I',77)
        o.write(TASK+8,'<I',pointer(700))
        o.write(TASK+0xC,'<4i',id,progress,nested,repeat)
    def snap_task(address=TASK):
        return [*o.read(address+4,'<I'),handle(o.read(address+8,'<I')[0]),*o.read(address+0xC,'<4i')]
    def set_record(index,mask=255,mode=0,refs=1,flush=0):
        b=sequence(index)
        o.zero(b,64)
        for j in range(8): o.write(pointer(index*8+j+1),'<I',VT)
        o.write(b+4,'<3I',100+index,600+index,7)
        o.write(b+0x10,'<8I',*(pointer(index*8+j+1) if mask&(1<<j) else 0 for j in range(8)))
        o.write(b+0x30,'<2i',mode,5)
        o.write(b+0x38,'<B',flush)
        o.write(b+0x3C,'<I',refs)
    def snap_record(index):
        b=sequence(index)
        return [*o.read(b+4,'<3I'),*(handle(p) for p in o.read(b+0x10,'<8I')),
                *o.read(b+0x30,'<2i'),*o.read(b+0x38,'<B'),*o.read(b+0x3C,'<I')]
    def emit(f,tag,inputs,outputs):
        f.emit(tag,*inputs,*outputs,len(events),*events)
    with Fixture(args.fixture) as f:
        for init,seed in itertools.product([0,1],[0,1,2]):
            for i in range(64):
                set_record(i,mask=(0x81 if (i+seed)%3 else 0),mode=(i%4),refs=[0,1,0xFFFFFFFF][i%3],flush=i%2)
                o.write(OPEN+i,'<B',1)
            o.write(ACTIVE,'<i',37)
            events.clear();o.call(0x632D90 if init else 0x632DD0)
            result=[*o.read(ACTIVE,'<i'),*o.read(OPEN,'<64B')]
            for i in range(64): result+=snap_record(i)
            emit(f,'I',[init,seed],result)
        rng=random.Random(args.seed)
        cases=[(0,0),(0xFFFFFFFFFFFFFFFF,0),(0,0xFFFFFFFFFFFFFFFF)]
        for slot in [0,1,31,32,33,63]: cases.append((0,0xFFFFFFFFFFFFFFFF^(1<<slot)))
        cases += [(rng.getrandbits(64),rng.getrandbits(64)) for _ in range(100)]
        for opened,occupied in cases:
            for mission in [0,1,255]:
                for i in range(64):
                    o.write(OPEN+i,'<B',(opened>>i)&1)
                    o.write(sequence(i)+0x10,'<2I',pointer(i*8+1) if occupied&(1<<i) else 0,pointer(i*8+2))
                events.clear()
                emit(f,'S',[mission,opened&0xFFFFFFFF,opened>>32,occupied&0xFFFFFFFF,occupied>>32],
                     [s32(o.call(0x632E00,mission))])
        for refs,p,nested,repeat in itertools.product([0,1,0xFFFFFFFF],[0,7],[-2,-1,3],[0,9]):
            set_record(3,refs=refs)
            events.clear();o.zero(TASK,64)
            o.call(0x635450,3,this=TASK)
            initial=snap_task()
            state(progress=p,nested=nested,repeat=repeat)
            result=o.call(0x637100,this=TASK)
            assert result==ALLOC
            emit(f,'K',[refs,p,nested,repeat],initial+snap_task(ALLOC)+snap_task()+[o.read(sequence(3)+0x3C,'<I')[0]])
        for id,p,mask,nested,clone_type,clone_success in itertools.product([-1,3],[0,3,7],[0,1,255,133],[-2,-1,0,5],[77,0x113],[False,True]):
            if clone_type==0x113 and not clone_success: continue
            set_record(3,mask=mask)
            set_record(4,mask=0,refs=1)
            if clone_type==0x113:
                payload=pointer(3*8+p+1)
                o.write(payload,'<I',0x86E518)
                o.write(payload+0xC,'<4i',4,4,5,9)
            state(id,p,nested,6)
            events.clear();result=o.call(0x6354D0,ACTOR,this=TASK)
            child=o.read(result+0x10,'<3i') if result else (4,5,9)
            emit(f,'F',[id,p,mask,nested,clone_type,int(clone_success)],[handle(result),*snap_task(),*child,o.read(sequence(4)+0x3C,'<I')[0]])
        clone_type=77
        for mode,p,mask,repeat,clone_success in itertools.product([-2,0,1,2,3],[-1,0,3,7],[1,15,255,133],[-1,0,1,2,0x7FFFFFFF],[False,True]):
            set_record(3,mask=mask,mode=mode)
            state(3,p,-1,repeat)
            events.clear();result=o.call(0x6354A0,ACTOR,this=TASK)
            emit(f,'N',[mode,p,mask,repeat,int(clone_success)],[handle(result),*snap_task(),*snap_record(3)])
        state(-1,7,-1,9);events.clear()
        emit(f,'Z',[],[handle(o.call(0x6354A0,ACTOR,this=TASK)),handle(o.call(0x635530,ACTOR,this=TASK)),*snap_task()])
        for refs,flush,abort_result,present,event_type,zero,add in itertools.product([0,1,2,0xFFFFFFFF],[0,1],[False,True],[0,1],[9,10],[0,1],[0,1]):
            set_record(3,refs=refs,flush=flush)
            o.write(OPEN+3,'<B',1)
            state(3,4,5,6)
            o.zero(EVENT,0x80);o.write(EVENT,'<Ii',EVT,event_type)
            o.write(EVENT+0x40,'<B',zero);o.write(EVENT+0xC,'<B',add)
            events.clear();result=o.call(0x639730,ACTOR,2,EVENT if present else 0,this=TASK)&255
            emit(f,'A',[refs,flush,int(abort_result),present,event_type,zero,add],[result,*snap_task(),*snap_record(3)])
        for id,refs,flush,child in itertools.product([-1,3],[0,1,2,0xFFFFFFFF],[0,1],[0,700]):
            set_record(3,refs=refs,flush=flush);o.write(OPEN+3,'<B',1)
            state(id,4,5,6);o.write(TASK+8,'<I',pointer(child))
            events.clear();o.call(0x6396C0,this=TASK)
            emit(f,'D',[id,refs,flush,child],[*snap_task(),*snap_record(3)])

if __name__=='__main__':
    main()
