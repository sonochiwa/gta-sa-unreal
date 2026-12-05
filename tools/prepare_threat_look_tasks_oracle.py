"""Threat scanner toggle and trigger-look-at tasks against GTA SA 1.0 US.

256 scanner cases and 864 look task lifecycles. Native constructors, Clone,
reference registration/cleanup/resolution and ProcessPed execute. Task allocation
is a host outcome; IK LookAt is recorded at the animation-service boundary,
not executed (no claim about IK admission, chains or rendering). T/L lines contain
inputs then native state/query outputs and reference/LookAt traces. Float fields
are raw bits; synthetic objects and fixtures stay in the build tree.
"""
import random
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP
from exe_oracle import ExeOracle, Fixture, oracle_arguments, s32

TASK=ExeOracle.DATA
CLONE,ENTITY,PED,INTELLIGENCE,REFS=[TASK+n for n in (0x1000,0x2000,0x3000,0x4000,0x5000)]


def main():
    args=oracle_arguments(__doc__,seed=264)
    o=ExeOracle(args.exe)
    rng=random.Random(args.seed)
    fail=[False]
    identity=[1]
    trace=[]
    allocations=[]

    def allocate(oracle,arg):
        allocations.append(arg(0))
        return 0 if fail[0] else CLONE
    o.service(0x61A5A0,allocate)

    def entity(pointer):
        assert pointer in (0,ENTITY)
        return identity[0] if pointer else 0

    def reference(uc,address,size,user):
        slot=o.read(uc.reg_read(UC_X86_REG_ESP)+4,'<I')[0]
        assert slot in (TASK+8,CLONE+8)
        trace.extend([1 if address==0x571B70 else 2,int(slot==CLONE+8),entity(o.read(slot,'<I')[0])])
    for pc in (0x571B70,0x571A00):
        o.uc.hook_add(UC_HOOK_CODE,reference,begin=pc,end=pc)

    def look_at(oracle,arg):
        assert oracle.uc.reg_read(UC_X86_REG_ECX)==0xC15448
        assert arg(0)==0x86E3F0 and arg(1)==PED and arg(10)==0
        trace.extend([3,entity(arg(2)),s32(arg(3)),s32(arg(4)),*oracle.read(arg(5),'<3I'),
                      arg(6),arg(7),s32(arg(8)),s32(arg(9))])
    o.service(0x618970,look_at,pop=44)

    def reset():
        o.zero(TASK,0x6000)
        o.write(ENTITY+0x36,'<B',3)
        o.write(PED+0x47C,'<I',INTELLIGENCE)
        for i in range(8):
            o.write(REFS+i*8,'<II',REFS+(i+1)*8 if i<7 else 0,0)
        o.write(0xBA1768,'<I',REFS)
        trace.clear()
        allocations.clear()

    def active():
        p=o.read(ENTITY+0x24,'<I')[0]
        n=0
        while p:
            n+=1
            assert n<=8
            p=o.read(p,'<I')[0]
        return n

    def snapshot(p):
        if not p:
            return [-999]*13
        return [entity(o.read(p+8,'<I')[0]),*o.read(p+12,'<2i'),*o.read(p+20,'<3I'),
                o.read(p+32,'<B')[0],o.read(p+36,'<I')[0],o.read(p+40,'<i')[0],
                o.read(p+44,'<B')[0],o.read(p+45,'<b')[0],o.read(p+4,'<I')[0],
                o.call(0x6344F0,this=p)]

    def process(p):
        if not p:
            return -999
        return o.call(0x634620,PED,this=p)&255

    with Fixture(args.fixture) as f:
        for case in range(256):
            reset()
            flags=[(case>>i)&1 for i in range(3)] if case<8 else [rng.randrange(256) for _ in range(3)]
            initial=[rng.randrange(256) for _ in range(3)]
            fail[0]=bool(case%2)
            priority=rng.randint(-0x80000000,0x7FFFFFFF)
            o.call(0x492D10,*flags,this=TASK)
            out=[*o.read(TASK+8,'<3B'),o.read(TASK+4,'<I')[0],o.call(0x492DD0,this=TASK),
                 o.call(0x492DE0,PED,priority,0,this=TASK)&255]
            o.write(INTELLIGENCE+0x244,'<3B',*initial)
            out.extend([o.call(0x6337A0,PED,this=TASK)&255,*o.read(INTELLIGENCE+0x244,'<3B')])
            clone=o.call(0x492D50,this=TASK)
            assert clone in (0,CLONE)
            out.append(int(bool(clone)))
            if clone:
                out.extend([*o.read(clone+8,'<3B'),o.read(clone+4,'<I')[0],o.call(0x492DD0,this=clone)])
                o.write(INTELLIGENCE+0x244,'<3B',*initial)
                out.extend([o.call(0x6337A0,PED,this=clone)&255,*o.read(INTELLIGENCE+0x244,'<3B')])
            else:
                out.extend([-999]*9)
            assert allocations==[12]
            f.emit('T',*flags,*initial,int(fail[0]),priority,*out)

        floats=[0,0x80000000,0x3F800000,0xBF800000,1,0x7F7FFFFF,0x7F800000,0xFF800000,0x7FC12345]
        priorities=[-0x80000000,-257,-129,-128,-1,0,1,127,128,255,256,0x7FFFFFFF]
        for case in range(864):
            reset()
            identity[0]=rng.randrange(1,0x100000000)
            present=case%2
            fail[0]=bool(case//2%2)
            phase=case//4%3
            order=case//12%2
            bone=[-0x80000000,-2,-1,0,5,0x7FFFFFFF][case//24%6]
            time=rng.choice([-0x80000000,-1,0,1,100,0x7FFFFFFF,rng.randint(-0x80000000,0x7FFFFFFF)])
            offset=[rng.choice(floats+[rng.getrandbits(32)]) for _ in range(3)]
            torso=rng.randrange(256)
            speed=rng.choice(floats+[rng.getrandbits(32)])
            blend=rng.randint(-0x80000000,0x7FFFFFFF)
            priority=priorities[case//72%12]
            o.call(0x634440,ENTITY if present else 0,time,bone,*offset,torso,speed,blend,priority,this=TASK)
            out=[*snapshot(TASK),active(),o.call(0x634610,PED,priority,0,this=TASK)&255,process(TASK)]
            if phase==1:
                o.call(0x571A40,this=ENTITY)
            out.extend([*snapshot(TASK),active(),process(TASK)])
            clone=o.call(0x634560,this=TASK)
            assert clone in (0,CLONE)
            out.extend([int(bool(clone)),*snapshot(clone),active(),process(clone)])
            if phase==2:
                o.call(0x571A40,this=ENTITY)
            out.extend([*snapshot(TASK),*snapshot(clone),active(),process(TASK),process(clone)])
            for p in ((TASK,clone) if order else (clone,TASK)):
                if p:
                    o.call(0x634500,this=p)
                out.append(active())
            assert allocations==[48]
            f.emit('L',identity[0],present,int(fail[0]),phase,order,time,bone,*offset,torso,speed,blend,priority,
                   *out,len(trace),*trace)


if __name__=='__main__':
    main()
