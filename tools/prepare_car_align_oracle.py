"""CarAlign: native lifecycle, real refs, FixHeading and StartAnim geometry, x87 PC=24."""
import random
from exe_oracle import ExeOracle,Fixture,oracle_arguments,bits,from_bits
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP
A=ExeOracle.DATA
TASK,CLONE,CAR,HANDLING,PED,ANIM,CMAT,PMAT,UTILITY,REFS,POS,MODEL,STRUCT=[A+x for x in (0x1000,0x2000,0x3000,0x4000,0x5000,0x6000,0x7000,0x7100,0x8000,0x8100,0x9000,0xA000,0xA100)]


def main():
    args=oracle_arguments(__doc__,seed=220);o=ExeOracle(args.exe);rng=random.Random(args.seed)
    events=[];active=TASK;allow=True;wrote=False;boundaries=set()
    def state(at):
        return [int(o.read(at+0x10,'<I')[0]!=0),*o.read(at+0x14,'<III'),o.read(at+0x20,'<i')[0],int(o.read(at+0x24,'<I')[0]!=0),o.read(at+8,'<B')[0],int(o.read(at+0xC,'<I')[0]!=0)]
    def observe(uc,at,size,data):
        nonlocal wrote
        sp=uc.reg_read(UC_X86_REG_ESP);arg=lambda n:o.read(sp+4+n*4,'<I')[0]
        if at in (0x571B70,0x571A00):
            snapshot=state(arg(0)-0x10);snapshot[-1]|=2 if o.read(ANIM+0x34,'<I')[0]!=0x4D1390 else 0
            events.extend([1 if at==0x571B70 else 2,*snapshot])
        elif at==0x645E17:
            wrote=True
        elif at==0x4CEBE0:
            events.extend([5,int(arg(0)!=0x4D1390),int(arg(1)!=0),*o.read(PED+0x558,'<II'),*state(active)[-2:],0,0])
    def alloc(oracle,arg):
        assert arg(0)==40;events.extend([3,int(allow),0,0,0,0,0,0,0]);return CLONE if allow else 0
    def blend(oracle,arg):
        events.extend([4,arg(1),arg(2),arg(3),*o.read(PED+0x558,'<II'),0,0,0]);return ANIM
    o.service(0x61A5A0,alloc);o.service(0x4D4610,blend)
    for address in (0x571B70,0x571A00,0x4CEBE0,0x645E17):o.uc.hook_add(UC_HOOK_CODE,observe,begin=address,end=address)
    def setup(target,door,finished,anim,utility,position,right,forward,base,old):
        for at,size in ((CAR,0x1000),(HANDLING,0x100),(PED,0x1000),(ANIM,0x100),(CMAT,0x100),(PMAT,0x100)):
            o.zero(at,size)
        o.write(CAR+0x14,'<I',CMAT);o.write(CAR+0x36,'<B',2);o.write(CAR+0x590,'<i',base)
        o.write(CAR+0x384,'<I',HANDLING);o.write(CAR+0x22,'<h',400)
        o.write(CMAT,'<3I',*right);o.write(CMAT+0x10,'<fff',0,1,0);o.write(CMAT+0x20,'<fff',0,0,1)
        o.write(PED+0x14,'<I',PMAT);o.write(PMAT+0x10,'<3I',*forward)
        o.write(PED+0x558,'<II',*old)
        o.write(TASK,'<II',0x86EC78,PED);o.write(TASK+8,'<B',int(finished))
        o.write(TASK+0xC,'<II',ANIM if anim else 0,CAR if target else 0)
        o.write(TASK+0x14,'<IIIiI',*position,door,UTILITY if utility else 0)
        o.write(ANIM+0x34,'<II',0x645E40,TASK)
        for k in range(4):o.write(REFS+k*8,'<II',REFS+(k+1)*8 if k<3 else 0,0)
        o.write(0xBA1768,'<I',REFS)
    with Fixture(args.fixture) as f:
        for i in range(1536):
            op=i%6;n=i//6;target,utility,anim,finished,allow=bool(n&1),bool(n&2),bool(n&4),bool(n&8),bool(n&16)
            door=rng.choice([8,9,10,11]) if op==5 else rng.choice([8,11,-1,-2147483648,2147483647])
            position=[rng.getrandbits(32) for _ in range(3)];old=[rng.getrandbits(32) for _ in range(2)]
            right=[bits(x) for x in (1,0,0)];forward=[bits(x) for x in (0.05,1,0)]
            base=rng.choice([0,5]);priority=rng.choice([-2147483648,-1,0,1,2,2147483647]);delta=rng.getrandbits(32)
            first,second,flags=rng.randrange(256),rng.randrange(256),rng.getrandbits(32)
            height=rng.choice([0,-1,4.4,from_bits(0x408CCCCC),from_bits(0x408CCCCE),8])
            setup(target,door,finished,anim,utility,position,right,forward,base,old)
            o.write(0xA9B0C8+400*4,'<I',MODEL);o.zero(MODEL,0x100);o.write(MODEL+0x5C,'<I',STRUCT)
            for off in (0x30,0x3C):o.write(STRUCT+off,'<fff',1,2,height+0.75)
            o.write(0xC1CDC0,'<BBHI',first,second,0,flags)
            for k in range(3):o.write(0xC1CDC0+0x40+k*12,'<fff',0.25,0.5,0.75)
            o.write(ANIM+0x1C,'<I',delta);o.write(POS,'<III',*position)
            for at in (CLONE,):o.uc.mem_write(at,rng.randbytes(64))
            if target and op!=0:o.call(0x571B70,TASK+0x10,this=CAR)
            before=bytes(o.uc.mem_read(TASK,40));events.clear();active=TASK;out=TASK
            result=0
            if op==0:result=o.call(0x645B40,CAR if target else 0,POS,door,UTILITY if utility else 0,this=TASK)
            elif op==1:
                active=CLONE;out=CLONE;result=o.call(0x649930,this=TASK)
                assert bytes(o.uc.mem_read(TASK,40))==before
            elif op==2:o.call(0x645BE0,this=TASK)
            elif op==3:result=o.call(0x645C50,PED,priority,0,this=TASK)&255
            elif op==4:o.call(0x645E40,UTILITY,TASK)
            else:result=o.call(0x64D6D0,PED,this=TASK)&255
            present=int(result!=0) if op<2 else 1
            fields=state(out) if present else [0]*8
            callback=int(o.read(ANIM+0x34,'<I')[0]!=0x4D1390)
            resolve=n%7==0
            if resolve:o.call(0x571A40,this=CAR)
            head=o.read(CAR+0x24,'<I')[0];refs=0
            while head:refs+=1;assert refs<=2;head=o.read(head,'<I')[0]
            head=o.read(0xBA1768,'<I')[0];free=0
            while head:free+=1;assert free<=4;head=o.read(head,'<I')[0]
            assert free+refs==4
            f.emit('L',op,int(target),door,int(utility),int(anim),int(finished),int(allow),priority,delta,base,first,second,flags,bits(height+0.75),*position,*old,
                int(result!=0) if op<2 else result,o.call(0x645BD0,this=TASK),*fields,*o.read(PED+0x558,'<II'),o.read(ANIM+0x1C,'<I')[0],callback,
                int(resolve),int(o.read(TASK+0x10,'<I')[0]!=0),int(o.read(CLONE+0x10,'<I')[0]!=0) if op==1 and present else 0,refs,len(events)//9,*events)
        edges=[0,0x80000000,1,0x80000001,0x3DCCCCCC,0x3DCCCCCD,0x3DCCCCCE,0xBDCCCCCD,0x7FC00001]
        changed=skipped=0
        for i in range(4096):
            target=(i%11)!=0;base=0 if i%7 else 5;door=[8,9,10,11,-1][i%5]
            if i<128:
                right=[bits(-1 if door in (10,11) else 1),0,0]
                forward=[edges[i%len(edges)],bits(1),0]
            elif i<512:
                # Subnormal products, full-3D and cancellation at the x87 exponent boundary.
                special=[(1e-30,1e-20,0),(1e10,1e10,1),(1,-1,1)]
                side=special[i%3];right=[bits(x*(-1 if door in (10,11) else 1)) for x in side]
                forward=[bits(x) for x in ((1e-20,0,1) if i%3==0 else (-1e10,1e10,0.05) if i%3==1 else (1e-5,0.01,0.05))]
            else:
                right=[bits(rng.uniform(-2,2)) for _ in range(3)]
                forward=[bits(rng.uniform(-2,2)) for _ in range(3)]
            old=[rng.getrandbits(32) for _ in range(2)]
            setup(target,door,False,False,False,[0,0,0],right,forward,base,old)
            wrote=False
            o.call(0x645CB0,PED,this=TASK)
            if i<128 and target and base==0:boundaries.add((forward[0],wrote))
            result=list(o.read(PED+0x558,'<II'))
            changed+=result!=old;skipped+=result==old
            f.emit('H',int(target),base,door,*right,*forward,*old,*result)
        assert changed>100 and skipped>100
        assert {(0,False),(0x80000000,False),(1,True),(0x80000001,False),
                (0x3DCCCCCC,True),(0x3DCCCCCD,False),(0x3DCCCCCE,False),(0x7FC00001,False)} <= boundaries,boundaries
    print('car_align: 5632 cases, 8 functions; native FixHeading/StartAnim/door geometry/references retained')

if __name__=='__main__':main()
