"""CEventGroupEvent: native lifecycle, membership and priority dispatch.

Only event-pool allocation is replaced to inject outer/inner allocation failure.
Real Death cloning/deletion, CEntity references, membership search and all priority
methods execute unchanged. 512 lifecycle sequences and all 100 pairs of seven
command and three ordinary event classes. P inputs include native base type and
priority snapshots; E inputs include generated Death payload and group membership.
Outputs are states, queries and ordered reference/allocation/deletion/delegate traces.
"""
import random
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP
from exe_oracle import ExeOracle, Fixture, oracle_arguments

EVENT=ExeOracle.DATA
BASE=EVENT+0x44
CLONE=EVENT+0x88
BASE_CLONE=EVENT+0xCC
ENTITY, GROUP, REFS, POOL, FLAGS= [EVENT+n for n in (0x1000,0x2000,0x3000,0x4000,0x5000)]


def main():
    args=oracle_arguments(__doc__,seed=286)
    o=ExeOracle(args.exe)
    rng=random.Random(args.seed)
    trace=[]
    fail=[0]
    allocations=[0]
    ped=[-1]
    lifecycle=[False]

    def allocate(oracle,arg):
        allocations[0]+=1
        n=allocations[0]
        trace.append(3 if n==1 else 6)
        assert n in (1,2)
        if fail[0]==n:
            return 0
        o.write(FLAGS+(2 if n==1 else 3),'<B',0)
        return CLONE if n==1 else BASE_CLONE

    o.service(0x4B5570,allocate)

    def observe(uc,address,size,user):
        if not lifecycle[0]:
            return
        if address==0x4B6E30:
            trace.extend([4,1])
            return
        sp=uc.reg_read(UC_X86_REG_ESP)
        slot=o.read(sp+4,'<I')[0]
        assert slot in (EVENT+12,CLONE+12)
        trace.extend([1 if address==0x571B70 else 2,int(slot==CLONE+12),ped[0]])

    for pc in (0x571B70,0x571A00,0x4B6E30):
        o.uc.hook_add(UC_HOOK_CODE,observe,begin=pc,end=pc)

    def freed(uc,access,address,size,value,user):
        if lifecycle[0] and value & 0x80:
            assert address in (FLAGS+1,FLAGS+3)
            trace.extend([5,1 if address==FLAGS+1 else 2])
    o.uc.hook_add(UC_HOOK_MEM_WRITE,freed,begin=FLAGS,end=FLAGS+3)

    def reset():
        lifecycle[0]=False
        o.zero(EVENT,0x6000)
        o.write(ENTITY+0x36,'<B',3)
        for i in range(8):
            o.write(REFS+i*8,'<II',REFS+(i+1)*8 if i<7 else 0,0)
        o.write(0xBA1768,'<I',REFS)
        o.write(POOL,'<4I',EVENT,FLAGS,4,0)
        o.write(0xB744AC,'<I',POOL)
        trace.clear()
        allocations[0]=0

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
            return [-999]*4
        owner=o.read(p+12,'<I')[0]
        base=o.read(p+16,'<I')[0]
        assert owner in (0,ENTITY) and base in (0,BASE,BASE_CLONE)
        return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],ped[0] if owner else -1,
                1 if base==BASE else 2 if base else 0]

    def payloads():
        out=[]
        for p,index in ((BASE,1),(BASE_CLONE,3)):
            alive=int(not(o.read(FLAGS+index,'<B')[0]&0x80))
            out.extend([alive,*([o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],
                               o.read(p+12,'<B')[0],o.read(p+16,'<i')[0]] if alive else [0]*4)])
        return out

    def queries(p):
        if not p:
            return [-999]*7
        return [o.call(0x4AE030,this=p),o.call(0x4AE040,this=p),o.call_float(0x4AE050,this=p),
                o.call(0x4AE060,this=p),o.call(0x4AE0D0,ENTITY,this=p)&255,
                o.call(0x4AE0E0,GROUP,this=p)&255,o.call(0x4AE0D0,0,this=p)&255]

    with Fixture(args.fixture) as f:
        for case in range(512):
            reset()
            lifecycle[0]=True
            ped[0]=rng.randrange(0,0x7FFFFFFF)
            present=case%2
            fail[0]=case//2%3
            phase=case//6%3
            order=case//18%2
            slot=case//36%9
            age=rng.randint(-0x80000000,0x7FFFFFFF)
            persistent=case//5%2
            base_age=rng.randint(-0x80000000,0x7FFFFFFF)
            base_persistent=case//7%2
            drowned=case//11%2
            death_time=rng.randint(-0x80000000,0x7FFFFFFF)
            o.write(FLAGS,'<4B',0,0,0x80,0x80)
            o.call(0x4ADE50,drowned,death_time,this=BASE)
            o.write(BASE+4,'<iB',base_age,base_persistent)
            o.write(GROUP+12,'<8I',*[ENTITY if i==slot else 0 for i in range(8)])
            o.call(0x4ADFD0,ENTITY if present else 0,BASE,this=EVENT)
            expected=[*snapshot(EVENT),active()]
            o.write(EVENT+4,'<iB',age,persistent)
            if phase==1:
                o.call(0x571A40,this=ENTITY)
            expected.extend([*snapshot(EVENT),active(),*queries(EVENT)])
            clone=o.call(0x4B6EE0,this=EVENT)
            assert clone in (0,CLONE)
            if clone:
                assert o.read(CLONE+16,'<I')[0] in (0,BASE_CLONE)
            expected.extend([int(bool(clone)),*snapshot(EVENT),*snapshot(clone),active(),*payloads(),*queries(clone)])
            if phase==2:
                o.call(0x571A40,this=ENTITY)
            expected.extend([*snapshot(EVENT),*snapshot(clone),active(),*queries(EVENT),*queries(clone)])
            for p in ((EVENT,clone) if order else (clone,EVENT)):
                if p:
                    o.call(0x4AE070,this=p)
                expected.append(active())
            expected.extend([*payloads(),len(trace),*trace])
            f.emit('E',ped[0],present,fail[0],phase,order,slot,age,persistent,base_age,base_persistent,drowned,death_time,*expected)

        constructors=[(0x48E1C0,(0,)),(0x4B8300,(0,)),(0x63A110,()),(0x5F6340,(0,)),
                      (0x609250,(0,)),(0x4AD250,(0,0,0)),(0x43E1C0,(0,)),
                      (0x4ADDF0,(0,)),(0x4B0CB0,()),(0x5FF740,())]
        for left in range(10):
            for right in range(10):
                reset()
                values=[]
                for p,kind in ((BASE,left),(BASE_CLONE,right)):
                    fn,argv=constructors[kind]
                    o.call(fn,*argv,this=p)
                    vt=o.read(p,'<I')[0]
                    values.extend([o.call(o.read(vt+4,'<I')[0],this=p),o.call(o.read(vt+8,'<I')[0],this=p)])
                o.call(0x4ADFD0,0,BASE,this=EVENT)
                o.call(0x4ADFD0,0,BASE_CLONE,this=CLONE)
                delegate=[]
                def comparison(uc,address,size,user):
                    this=uc.reg_read(UC_X86_REG_ECX)
                    other=o.read(uc.reg_read(UC_X86_REG_ESP)+4,'<I')[0]
                    delegate.extend([7,1 if this==BASE else 2,1 if other==BASE else 2])
                pcs={o.read(o.read(p,'<I')[0]+0x2C,'<I')[0] for p in (BASE,BASE_CLONE)}
                hooks=[o.uc.hook_add(UC_HOOK_CODE,comparison,begin=pc,end=pc) for pc in pcs]
                try:
                    a=o.call(0x4AE100,CLONE,this=EVENT)&255
                    b=o.call(0x4AE100,EVENT,this=CLONE)&255
                finally:
                    for h in hooks:
                        o.uc.hook_del(h)
                f.emit('P',*values,a,b,len(delegate),*delegate)


if __name__=='__main__':
    main()
