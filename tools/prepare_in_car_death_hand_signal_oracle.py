"""In-car death and hand signal tasks against GTA SA 1.0 US.

Only task/event allocation and renderer visibility are host services. Native task
manager, hand signal/standstill constructors, statistics, death events and event
queue execute. D cases test DieInCar construction/Clone and its finished-animation
ProcessPed path; W drowning; H hand signal lifecycle. Fixtures remain local.
"""
import random
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
from exe_oracle import ExeOracle,Fixture,oracle_arguments

TASK=ExeOracle.DATA
CLONE,OTHER,PED,INTELLIGENCE,VEHICLE,HEAP=[TASK+n for n in (0x1000,0x2000,0x4000,0x5000,0x6000,0x10000)]
GROUP=INTELLIGENCE+0x68
MANAGER=INTELLIGENCE+4


def main():
    args=oracle_arguments(__doc__,seed=261)
    o=ExeOracle(args.exe)
    rng=random.Random(args.seed)
    visible=[1];fail=[False];phase=[''];allocated=[0];trace=[]
    kind=[0];dying=[0]
    def allocate(oracle,arg):
        n=allocated[0];allocated[0]+=1
        if phase[0]=='clone':
            return 0 if fail[0] else CLONE
        if phase[0]=='hand' and n==0:
            trace.append(5)
            if fail[0]:
                return 0
        return HEAP+n*0x100
    o.service(0x61A5A0,allocate)
    o.service(0x4B5570,allocate)
    def onscreen(oracle,arg):
        trace.append(1)
        return visible[0]
    o.service(0x534540,onscreen)

    def observe(uc,pc,size,user):
        if pc==0x5E4500 and phase[0]=='drown':
            dying[0]+=1
        if phase[0]!='hand':
            return
        if pc==0x681810:
            slot=o.read(uc.reg_read(UC_X86_REG_ESP)+4,'<I')[0]
            if slot==4: # exclude the child scheduler's IK-slot lookup
                trace.append(2)
        elif pc in (0x48E420,0x492DD0,0x61B2E0):
            trace.extend([3,{0x48E420:301,0x492DD0:1301,0x61B2E0:426}[pc]])
        elif pc in (0x48E430,0x492DE0):
            trace.append(4)
        elif pc==0x681B60:
            ptr=o.read(uc.reg_read(UC_X86_REG_ESP)+4,'<I')[0]
            trace.extend([6,int(bool(ptr))])
    for pc in (0x681810,0x48E420,0x492DD0,0x61B2E0,0x48E430,0x492DE0,0x681B60,0x5E4500):
        o.uc.hook_add(UC_HOOK_CODE,observe,begin=pc,end=pc)

    def reset():
        phase[0]='';allocated[0]=0;trace.clear()
        o.zero(TASK,0x20000)
        o.write(PED+0x47C,'<I',INTELLIGENCE)
        o.write(PED+0x598,'<i',7) # gang1: native hand signal selection needs no model data
        o.write(MANAGER+0x2C,'<I',PED)
        o.call(0x4AB340,0,this=GROUP)
        o.write(0xB7CD74,'<B',0)
        o.write(0xB7CD98,'<I',0)

    def die_state(p):
        if not p:
            return [-999]*9
        flags=o.read(p+0x20,'<B')[0]
        return [*o.read(p+8,'<2i'),o.read(p+0x10,'<I')[0],o.read(p+0x14,'<I')[0],
                o.read(p+0x18,'<I')[0],o.read(p+0x24,'<I')[0],int(bool(o.read(p+0x1C,'<I')[0])),flags&1,(flags>>1)&1]

    def event():
        count=o.read(GROUP+8,'<i')[0]
        if not count:
            return [0,0,0]
        assert count==1
        ptr=o.read(GROUP+12,'<I')[0]
        return [count,o.read(ptr+12,'<B')[0],o.read(ptr+16,'<I')[0]]

    with Fixture(args.fixture) as f:
        for case in range(64):
            reset()
            group=rng.randint(-0x80000000,0x7FFFFFFF)
            anim=140 if case%2 else 191
            fail[0]=bool(case//2%2)
            already=case//4%2
            now=rng.getrandbits(32)
            flags=rng.getrandbits(32)
            o.call(0x62FC20,group,anim,this=TASK)
            out=[o.call(0x62FC60,this=TASK),*die_state(TASK)]
            o.write(TASK+0x20,'<B',1|(already<<1))
            o.write(TASK+0x18,'<I',0x3FC00000)
            o.write(TASK+0x24,'<I',0x40000000)
            phase[0]='clone'
            clone=o.call(0x635EF0,this=TASK)
            out.extend([int(bool(clone)),*die_state(clone)])
            phase[0]='die';allocated[0]=0
            o.write(PED+0x478,'<I',flags)
            o.write(0xB7CB84,'<I',now)
            out.extend([o.call(0x6398F0,PED,this=TASK)&255,o.read(PED+0x528,'<I')[0]&8,
                        o.read(PED+0x478,'<I')[0],*die_state(TASK),*event()])
            out.extend([o.call(0x6398F0,PED,this=TASK)&255,*event()])
            f.emit('D',group,anim,int(fail[0]),already,now,flags,*out)

        for case in range(64):
            reset()
            focus=case%2
            flags=rng.getrandbits(32)
            status=rng.randrange(256)
            now=rng.getrandbits(32)
            o.write(PED+0x46C,'<I',flags)
            o.write(PED+0x58C,'<I',VEHICLE)
            o.write(VEHICLE+0x36,'<B',status)
            o.write(0xB7CD98,'<I',PED if focus else 0)
            o.write(0xB7CB84,'<I',now)
            stat=0xB78E20+170*4
            o.write(stat,'<i',case)
            phase[0]='drown';dying[0]=0
            result=o.call(0x62FF70,PED,this=TASK)&255
            f.emit('W',focus,flags,status,now,case,result,o.read(PED+0x530,'<I')[0],
                   o.read(PED+0x46C,'<I')[0],o.read(VEHICLE+0x36,'<B')[0],o.read(stat,'<i')[0],*event(),dying[0])

        for case in range(128):
            reset()
            visible[0]=case%2
            initial=[0,1,128,255][case//2%4]
            kind[0]=case//8%4 # empty / existing signal / abortable Say / nonabortable scanner
            fail[0]=bool(case//32%2)
            clone_fail=case//64%2
            o.call(0x660880,this=TASK)
            out=[o.call(0x6608A0,this=TASK),o.read(TASK+8,'<B')[0],o.call(0x660930,PED,case,0,this=TASK)&255]
            if kind[0]==1:
                o.call(0x61B2B0,0,0x40800000,this=OTHER)
            elif kind[0]==2:
                o.call(0x48E360,0,0,this=OTHER)
            elif kind[0]==3:
                o.call(0x492D10,0,0,0,this=OTHER)
            o.write(MANAGER+0x24,'<I',OTHER if kind[0] else 0)
            o.write(TASK+8,'<B',initial)
            trace.clear();phase[0]='hand'
            result=o.call(0x660940,PED,this=TASK)&255
            partial=o.read(MANAGER+0x24,'<I')[0]
            out.extend([result,o.read(TASK+8,'<B')[0],0 if not partial else 1 if partial==OTHER else 2,len(trace),*trace])
            phase[0]='clone';fail[0]=bool(clone_fail)
            clone=o.call(0x6608C0,this=TASK)
            out.extend([int(bool(clone)),o.read(clone+8,'<B')[0] if clone else -999])
            o.call(0x6608B0,this=TASK)
            if clone:
                o.call(0x6608B0,this=clone)
            f.emit('H',visible[0],initial,kind[0],case//32%2,clone_fail,*out)


if __name__=='__main__':
    main()
