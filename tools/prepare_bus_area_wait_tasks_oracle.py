"""WaitForBus and WaitUntilAreaCodesMatch against reviewed GTA SA 1.0 US.

512 bus scanner cases and 576 area-wait lifecycles. Native scanner math, references,
StandStill timer/movement logic run unchanged. Only task allocation and animation
blend output (no assets on quick path) are substituted. B/A lines contain inputs,
then executable state, query/process results and reference traces.
"""
import random
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP
from exe_oracle import ExeOracle,Fixture,oracle_arguments,bits

TASK=ExeOracle.DATA
CLONE,PED,TARGET,INTELLIGENCE,VEHICLES,REFS=[TASK+n for n in (0x1000,0x2000,0x3000,0x4000,0x10000,0x20000)]


def vehicle(h):
    return VEHICLES+(h-1)*0x800 if h else 0


def main():
    args=oracle_arguments(__doc__,seed=265)
    o=ExeOracle(args.exe);rng=random.Random(args.seed);fail=[False];trace=[]
    o.service(0x61A5A0,lambda oracle,arg:0 if fail[0] else CLONE)
    o.service(0x4D4610,lambda oracle,arg:0,pop=0) # animation output, no native association returned
    def reference(uc,pc,size,user):
        slot=o.read(uc.reg_read(UC_X86_REG_ESP)+4,'<I')[0]
        assert slot in (TASK+32,CLONE+32)
        trace.extend([1 if pc==0x571B70 else 2,int(slot==CLONE+32),1])
    for pc in (0x571B70,0x571A00):
        o.uc.hook_add(UC_HOOK_CODE,reference,begin=pc,end=pc)
    def reset():
        o.zero(TASK,0x21000);trace.clear()
        o.write(PED+0x47C,'<I',INTELLIGENCE)
        o.write(PED+0x598,'<i',7)
        o.write(TARGET+0x36,'<B',3)
        for i in range(8):
            o.write(REFS+i*8,'<II',REFS+(i+1)*8 if i<7 else 0,0)
        o.write(0xBA1768,'<I',REFS)
    def bus(p):
        ptr=o.read(p+8,'<I')[0]
        assert ptr==0 or VEHICLES<=ptr<VEHICLES+17*0x800 and (ptr-VEHICLES)%0x800==0
        return (ptr-VEHICLES)//0x800+1 if ptr else 0
    def area_state(p):
        if not p:
            return [-999]*9
        return [int(bool(o.read(p+32,'<I')[0])),o.read(p+8,'<i')[0],*o.read(p+12,'<2I2B'),
                *o.read(p+24,'<2B'),o.read(p+28,'<I')[0]]
    def active():
        head=o.read(TARGET+0x24,'<I')[0];n=0
        while head:
            n+=1;assert n<=8;head=o.read(head,'<I')[0]
        return n
    def process(p,now):
        if not p:
            return [-999]*11
        o.write(PED+0x534,'<I',4)
        o.write(0xB7CB84,'<I',now)
        result=o.call(0x635640,PED,this=p)&255
        return [result,o.read(PED+0x534,'<I')[0],*area_state(p)]

    profiles=[(0,0,0),(0x3BA3D709,0,0),(0x3BA3D70A,0,0),(0x3BA3D70B,0,0),
              (bits(0.003),bits(0.004),0),(1,1,1),(0x7FC12345,0,0),(0x7F7FFFFF,0x7F7FFFFF,0)]
    with Fixture(args.fixture) as f:
        for case in range(512):
            reset();fail[0]=bool(case%2);old=17 if case//2%2 else 0;rows=[]
            for i in range(16):
                if case<128:
                    present,is_bus,speed,passengers,capacity=1,1,(bits(1.0),0,0),0,10
                    if i==case%16:
                        speed=profiles[case//16%8]
                else:
                    present=rng.randrange(2);is_bus=rng.randrange(2)
                    speed=rng.choice(profiles+[(rng.getrandbits(32),rng.getrandbits(32),rng.getrandbits(32))])
                    capacity=rng.choice([0,1,2,10,255]);passengers=rng.choice([0,1,9,10,254,255])
                row=[present,is_bus,*speed,passengers,capacity];rows.extend(row)
                ptr=vehicle(i+1)
                o.write(INTELLIGENCE+0xE0+i*4,'<I',ptr if present else 0)
                o.write(ptr+0x429,'<B',2 if is_bus else 0)
                o.write(ptr+0x44,'<3I',*speed)
                o.write(ptr+0x484,'<B',passengers);o.write(ptr+0x488,'<B',capacity)
            o.call(0x632A50,this=TASK)
            out=[o.call(0x632A70,this=TASK),bus(TASK),o.call(0x632A80,PED,case,0,this=TASK)&255]
            o.write(TASK+8,'<I',vehicle(old))
            out.extend([o.call(0x632AA0,PED,this=TASK)&255,bus(TASK)])
            clone=o.call(0x636AD0,this=TASK);assert clone in (0,CLONE)
            out.extend([int(bool(clone)),bus(TASK),bus(clone) if clone else -999])
            out.extend([o.call(0x632AA0,PED,this=clone)&255,bus(clone)] if clone else [-999]*2)
            o.call(0x632A90,this=TASK)
            if clone:
                o.call(0x632A90,this=clone)
            f.emit('B',int(fail[0]),old,*rows,*out)

        for case in range(576):
            reset();present=case%2;same=case//2%2;enter=[0,1,-1][case//4%3];in_vehicle=case//12%2
            phase=case//24%3;fail[0]=bool(case//72%2);started=case//144%2;stopped=case//288%2
            own=rng.randrange(256);target=own if same else (own+1)%256
            start=rng.getrandbits(32);interval=rng.getrandbits(32);now=rng.getrandbits(32);priority=[-1,0,1,2][case//2%4]
            o.write(PED+0x2F,'<B',own);o.write(TARGET+0x2F,'<B',target)
            o.write(PED+0x46C,'<I',0x100 if in_vehicle else 0);o.write(0x96A7CC,'<i',enter)
            o.call(0x635540,TARGET if present else 0,this=TASK)
            out=[o.call(0x6355C0,this=TASK),*area_state(TASK),active(),o.call(0x6355D0,PED,priority,0,this=TASK)&255]
            o.write(TASK+12,'<2I2B',start,interval,started,stopped)
            if phase==1:
                o.call(0x571A40,this=TARGET)
            out.extend(process(TASK,now))
            clone=o.call(0x637190,this=TASK);assert clone in (0,CLONE)
            out.extend([int(bool(clone)),*area_state(clone),active()])
            if phase==2:
                o.call(0x571A40,this=TARGET)
            out.extend([*process(TASK,now),*process(clone,now),active()])
            for p in (clone,TASK):
                if p:
                    o.call(0x6355E0,this=p)
            out.extend([active(),len(trace),*trace])
            f.emit('A',present,own,target,enter,in_vehicle,phase,int(fail[0]),start,interval,started,stopped,now,priority,*out)


if __name__=='__main__':
    main()
