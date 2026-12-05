"""Scripted brain store, task classification and pool membership against 1.0 US.

588 store sequences with native references, native Say task deleting destructors
and native task-pool frees; no substituted callees. Q cases use real task vtables
and getters, record getter calls, and check allocated/free pool membership. S/Q
lines: generated inputs, then native results, state, allocation flags and traces.
"""
import random
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP
from exe_oracle import ExeOracle, Fixture, oracle_arguments

STORE=0xC188F0
BASE=ExeOracle.DATA
TASKS,FLAGS,POOL=BASE+0x1000,BASE+0x4000,BASE+0x5000
PEDS,REFS=BASE+0x10000,BASE+0x80000
OBJ,OUT=BASE+0x90000,BASE+0x91000


def ped(h):
    return PEDS+(h-1)*0x800 if h else 0


def task(h):
    return TASKS+(h-1)*0x80 if h else 0


def task_id(p):
    if not p:
        return 0
    assert TASKS<=p<TASKS+64*0x80 and (p-TASKS)%0x80==0
    return (p-TASKS)//0x80+1


def main():
    args=oracle_arguments(__doc__,seed=277)
    o=ExeOracle(args.exe)
    rng=random.Random(args.seed)
    trace=[]
    observe=[False]

    def reference(uc,address,size,user):
        if not observe[0]:
            return
        slot=o.read(uc.reg_read(UC_X86_REG_ESP)+4,'<I')[0]
        assert STORE<=slot<STORE+48*16 and (slot-STORE)%16==0
        p=o.read(slot,'<I')[0]
        trace.extend([1 if address==0x571B70 else 2,(slot-STORE)//16,(p-PEDS)//0x800+1 if p else 0])
    for pc in (0x571B70,0x571A00):
        o.uc.hook_add(UC_HOOK_CODE,reference,begin=pc,end=pc)

    def free(uc,access,address,size,value,user):
        if observe[0] and value&0x80:
            trace.extend([3,address-FLAGS+1])
    o.uc.hook_add(UC_HOOK_MEM_WRITE,free,begin=FLAGS,end=FLAGS+63)

    def snapshot(out):
        for i in range(48):
            p=o.read(STORE+i*16,'<I')[0]
            out.extend([(p-PEDS)//0x800+1 if p else 0,task_id(o.read(STORE+i*16+12,'<I')[0])])
        out.extend(int(not(v&0x80)) for v in o.read(FLAGS,'<64B'))

    with Fixture(args.fixture) as f:
        for case in range(588):
            observe[0]=False
            o.zero(BASE,0x92000)
            o.zero(STORE,48*16)
            o.write(POOL,'<4I',TASKS,FLAGS,64,64)
            o.write(0xB744A8,'<I',POOL)
            for i in range(64):
                o.call(0x48E360,0,0,this=task(i+1))
            for i in range(50):
                o.write(ped(i+1)+0x36,'<B',3)
            for i in range(64):
                o.write(REFS+i*8,'<II',REFS+(i+1)*8 if i<63 else 0,0)
            o.write(0xBA1768,'<I',REFS)
            count=case//6%49
            mode=case%6
            for i in range(count):
                o.call(0x62EC40,this=STORE+i*16)
                o.call(0x635720,ped(i+1),task(i+1))
            forgotten=(case%count)+1 if mode==4 and count else 0
            if forgotten:
                o.call(0x571A40,this=ped(forgotten))
            target=(case%count)+1 if mode in (0,5) and count else (0 if mode==3 else 49)
            incoming=0 if mode==2 else 49
            clear_mode=case//49%4
            trace.clear()
            observe[0]=True
            result=task_id(o.call(0x635720,ped(target),task(incoming)))
            out=[result,task_id(o.call(0x6357C0,ped(target))),task_id(o.call(0x6357C0,0))]
            snapshot(out)
            if clear_mode==0:
                o.call(0x6357F0,task(incoming))
            elif clear_mode==1:
                o.call(0x635850,ped(target))
            elif clear_mode==2:
                o.call(0x6357F0,0)
            else:
                o.call(0x635850,0)
            snapshot(out)
            out.extend([len(trace),*trace])
            f.emit('S',count,forgotten,target,incoming,clear_mode,*out)

        observe[0]=False
        vtables=[0x86D700,0x86D76C,0x86D7B4,0x86D684,0x86D790,
                 0x86FD50,0x86F964,0x85A1DC,0x86DD2C,0x87054C,0x870BC4]
        for case in range(176):
            vt=vtables[case%len(vtables)]
            o.write(OBJ,'<I',vt)
            getter=o.read(vt+16,'<I')[0]
            kind=o.call(getter,this=OBJ)
            calls=[]
            def getter_called(uc,address,size,user):
                calls.append(1)
            hook=o.uc.hook_add(UC_HOOK_CODE,getter_called,begin=getter,end=getter)
            try:
                o.write(OUT,'<2B',0xA5,0x5A)
                o.call(0x6985E0,OBJ,OUT,OUT+1)
                out=list(o.read(OUT,'<2B'))
                o.write(OUT,'<2B',0xA5,0x5A)
                o.call(0x698610,0,OUT,OUT+1)
                out.extend(o.read(OUT,'<2B'))
                out.extend([o.call(0x61A360,OBJ)&255,o.call(0x698680,OBJ)&255])
                o.call(0x421180,123,this=OBJ)
                out.append(len(calls))
            finally:
                o.uc.hook_del(hook)
            size=case//11%9
            flags=[rng.randrange(256) for _ in range(size)]
            probe=case//33%11  # 0 null; 1..size slots; others outside
            o.write(POOL,'<4I',TASKS,FLAGS,size,0)
            o.write(0xB744A8,'<I',POOL)
            if flags:
                o.write(FLAGS,'<'+'B'*size,*flags)
            valid=o.call(0x61A4B0,task(probe))&255
            interior=o.call(0x61A4B0,TASKS+1)&255
            f.emit('Q',kind,size,probe,*flags,*out,valid,interior)


if __name__=='__main__':
    main()
