"""Wait condition tasks: original bodies, synthetic peds, ordered host calls.

World task queries, animations, reference ownership and allocation are boundaries.
The leader's AreaCodesMatch and specialised StandStill bodies execute unmodified.
"""
import itertools
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments
from unicorn.x86_const import UC_X86_REG_ECX

TASK, CLONE, ACTOR, TARGET = 0x2010000,0x2011000,0x2020000,0x2021000
INTEL_A, INTEL_T, DUCK, PLAYER_DATA, CLUMP = 0x2030000,0x2031000,0x2040000,0x2050000,0x2060000


def main():
    args=oracle_arguments(__doc__)
    o=ExeOracle(args.exe)
    o.skip(0xCB73F2,2)
    events=[]
    query={}
    duck_present=False
    alloc_fail=False
    kind=0
    def register(oracle,arg):
        slot=arg(0)
        assert slot in [TASK+8,TASK+0x20,CLONE+8,CLONE+0x20]
        events.extend([1,int(slot>=CLONE),int(oracle.uc.reg_read(UC_X86_REG_ECX)==TARGET)])
    def clean(oracle,arg):
        slot=arg(0)
        assert slot in [TASK+8,TASK+0x20,CLONE+8,CLONE+0x20]
        events.extend([2,int(slot>=CLONE),int(oracle.uc.reg_read(UC_X86_REG_ECX)==TARGET)])
    def allocate(oracle,arg):
        events.extend([3,arg(0)])
        return 0 if alloc_fail else CLONE
    def active(oracle,arg):
        who=int(oracle.uc.reg_read(UC_X86_REG_ECX)==INTEL_T+4)
        events.extend([4,who,arg(0)])
        return int(query.get(arg(0),False))
    def duck(oracle,arg):
        assert arg(0)==0
        events.extend([5,0])
        return DUCK if duck_present else 0
    def blend(oracle,arg):
        assert arg(0)==CLUMP and arg(2)==3
        events.extend([7,arg(1),arg(3)])
        return DUCK
    for addr,fn,pop in [(0x571B70,register,4),(0x571A00,clean,4),(0x61A5A0,allocate,0),
                        (0x681740,active,4),(0x6010A0,duck,4),(0x4D4610,blend,0)]:
        o.service(addr,fn,pop=pop)
    def reset_actor():
        o.zero(ACTOR,0x800)
        o.zero(TARGET,0x800)
        o.write(ACTOR+0x47C,'<I',INTEL_A)
        o.write(TARGET+0x47C,'<I',INTEL_T)
        o.write(ACTOR+0x18,'<I',CLUMP)
        o.write(ACTOR+0x534,'<2i',4,5)
        o.write(PLAYER_DATA+0x14,'<f',0.5)
        o.zero(DUCK,0x100)
        o.write(DUCK+0x1C,'<2f',0.4,-0.6)
        o.write(0xB7CB5C,'<f',1.0)
    def snap(address,leader):
        if leader:
            return [*o.read(address+4,'<I'),int(o.read(address+0x20,'<I')[0]!=0),
                    *o.read(address+0xC,'<I'),*o.read(address+0x14,'<B'),
                    *o.read(address+0x24,'<B'),*o.read(address+0x34,'<B')]
        return [*o.read(address+4,'<I'),int(o.read(address+8,'<I')[0]!=0),*o.read(address+0xC,'<B')]
    with Fixture(args.fixture) as f:
        for kind,target,alloc_fail in itertools.product([0,1],[0,1],[False,True]):
            leader=kind==0
            ctor=0x5F67B0 if leader else 0x649620
            clone=0x5F67F0 if leader else 0x64A520
            destroy=0x5F67E0 if leader else 0x6496A0
            get_type=0x5F6870 if leader else 0x649680
            o.zero(TASK,0x100)
            o.zero(CLONE,0x100)
            events.clear()
            o.call(ctor,TARGET if target else 0,this=TASK)
            initial=snap(TASK,leader)
            o.write(TASK+4,'<I',123)
            if leader:
                o.write(TASK+0xC,'<I',987)
                o.write(TASK+0x14,'<B',1)
                o.write(TASK+0x24,'<B',1)
                o.write(TASK+0x34,'<B',1)
            else: o.write(TASK+0xC,'<B',1)
            result=o.call(clone,this=TASK)
            cloned=snap(CLONE,leader) if result else []
            source=snap(TASK,leader)
            task_type=o.call(get_type,this=TASK)
            if result: o.call(destroy,this=CLONE)
            o.call(destroy,this=TASK)
            f.emit('N',kind,target,int(alloc_fail),task_type,*initial,int(result!=0),*cloned,*source,len(events),*events)
        alloc_fail=False
        for priority,flags in itertools.product([-2147483648,-1,0,1,2,3,2147483647],[0,1,0xA5A5A5A5]):
            reset_actor()
            o.write(ACTOR+0x1C,'<I',flags)
            result=o.call(0x6356A0,ACTOR,priority,0,this=TASK)&255
            f.emit('B',priority,flags,result,*o.read(ACTOR+0x1C,'<I'),o.call(0x649690,ACTOR,priority,0,this=TASK)&255)
        for target,walking,door,getin,player_type,stuck,vehicle in itertools.product(
                [0,1],[0,1],[0,1],[0,1],[0,1,4],[0,1],[0,1]):
            reset_actor()
            o.zero(TASK,0x100)
            o.write(TASK+8,'<I',TARGET if target else 0)
            o.write(TASK+0xC,'<B',walking)
            o.write(TARGET+0x598,'<i',player_type)
            o.write(TARGET+0x478,'<B',8 if stuck else 0)
            o.write(TARGET+0x46C,'<I',256 if vehicle else 0)
            query={0x320:door,0x327:getin}
            events.clear()
            result=o.call(0x649700,ACTOR,this=TASK)&255
            f.emit('C',target,walking,door,getin,player_type,stuck,vehicle,result,
                   *o.read(TASK+0xC,'<B'),*o.read(ACTOR+0x534,'<i'),len(events),*events)
        rng=random.Random(args.seed)
        for state in itertools.product([0,1],repeat=10):
            reset_actor()
            target,disabled,started,transition,same,vehicle,ducking,duck_present,player,active_task=state
            now=rng.choice([0,1,999,1000,0xFFFFFFFF])
            flags=rng.choice([0,1,0xA5A5A5A5])
            group=rng.choice([0,4,50])
            time_step=rng.choice([0.0,0.5,1.0,2.0,4.0])
            o.zero(TASK,0x100)
            o.write(TASK,'<I',0x86C7E8)
            o.write(TASK+8,'<i',1000)
            o.write(TASK+0xC,'<I',123)
            o.write(TASK+0x14,'<B',started)
            o.write(TASK+0x18,'<B',1)
            o.write(TASK+0x1C,'<f',8.0)
            o.write(TASK+0x20,'<I',TARGET if target else 0)
            o.write(TASK+0x34,'<B',disabled)
            o.write(ACTOR+0x1C,'<I',flags)
            o.write(ACTOR+0x2F,'<B',2)
            o.write(TARGET+0x2F,'<B',2 if same else 3)
            o.write(ACTOR+0x46C,'<I',vehicle*256+ducking*0x4000000)
            o.write(ACTOR+0x480,'<I',PLAYER_DATA if player else 0)
            o.write(ACTOR+0x4D4,'<i',group)
            o.write(0x96A7CC,'<i',transition)
            o.write(0xB7CB84,'<I',now)
            o.write(0xB7CB5C,'<f',time_step)
            query={0x116:active_task}
            events.clear()
            result=o.call(0x6356C0,ACTOR,this=TASK)&255
            f.emit('L',target,disabled,started,transition,same,vehicle,ducking,int(duck_present),player,active_task,
                   now,flags,group,bits(time_step),result,*o.read(TASK+0xC,'<I'),*o.read(TASK+0x14,'<B'),*o.read(TASK+0x34,'<B'),
                   *o.read(ACTOR+0x1C,'<I'),*o.read(ACTOR+0x534,'<2i'),*o.read(PLAYER_DATA+0x14,'<I'),*o.read(DUCK+0x1C,'<2I'),*o.read(DUCK+0x1B,'<B'),len(events),*events)

if __name__=='__main__':
    main()
