"""Car entry animation lifecycle; real native constructors, callbacks, door/damage callees."""
import random
from exe_oracle import ExeOracle, Fixture, oracle_arguments, s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
TASK,CLONE,CAR,HANDLING,PED,ANIM,VTABLE,UTILITY=[ExeOracle.DATA+x for x in (0x1000,0x2000,0x3000,0x4000,0x5000,0x6000,0x7000,0x8000)]


def main():
    args=oracle_arguments(__doc__,seed=132)
    o,rng=ExeOracle(args.exe),random.Random(args.seed)
    events=[];active=TASK;allow=True;size=28;promotions=set()
    def state(at):
        return [int(o.read(at+0x10,'<I')[0]!=0),o.read(at+0x14,'<i')[0],int(o.read(at+0x18,'<I')[0]!=0),
                o.read(at+8,'<B')[0],int(o.read(at+0xC,'<I')[0]!=0)]
    def allocate(oracle,arg):
        assert arg(0)==size
        events.extend([3,int(allow),0,0,0,0])
        return CLONE if allow else 0
    def blend(oracle,arg):
        events.extend([4,s32(arg(1)),s32(arg(2)),arg(3),0,0])
        return ANIM
    def observe(uc,at,n,data):
        sp=uc.reg_read(UC_X86_REG_ESP)
        arg=lambda i:o.read(sp+4+4*i,'<I')[0]
        if at==0x6C21E0:
            promotions.add((arg(0),arg(1)-1))
        elif at in (0x571B70,0x571A00):
            owner=arg(0)-0x10
            snapshot=state(owner)
            snapshot[-1] |= (2 if o.read(ANIM+0x34,'<I')[0]!=0x4D1390 else 0)
            events.extend([1 if at==0x571B70 else 2,*snapshot])
        elif at==0x4CEBE0:
            events.extend([5,int(arg(0)!=0x4D1390),int(arg(1)!=0),*state(active)[3:],0])
        else:
            events.extend([6,int(arg(0)!=0),s32(arg(1)),s32(arg(2)),s32(arg(3)),arg(4)])
            events.extend([7,*state(active)])
    o.service(0x61A5A0,allocate);o.service(0x4D4610,blend)
    for address in (0x4CEBE0,0x6D56C0,0x6F0190,0x571B70,0x571A00,0x6C21E0):
        o.uc.hook_add(UC_HOOK_CODE,observe,begin=address,end=address)
    with Fixture(args.fixture) as f:
        for i in range(2816):
            op=i%11;n=i//11
            slow=op in (1,3,5,7,9)
            target,utility,anim,finished,quit=bool(n&1),bool(n&2),bool(n&4),bool(n&8),bool(n&16)
            allow=bool(n&32)
            door=rng.choice([8,9,10,11]) if op>=6 else [8,11,-2147483648,2147483647,-1][n%5]
            priority=[-2147483648,-1,0,1,2,2147483647][(n//4)%6]
            base=0 if rng.randrange(2) else 5
            status=rng.choice([0,1,2,3,4,255]) if n<192 else rng.randrange(256);delta=rng.getrandbits(32)
            first,second,flags=rng.randrange(256),rng.randrange(256),rng.getrandbits(32)
            o.zero(CAR,0x1000);o.zero(HANDLING,0x1000);o.zero(PED,0x1000);o.zero(ANIM,0x100)
            o.write(CAR+0x36,'<B',2)
            for k in range(4):o.write(UTILITY+0x100+k*8,'<II',UTILITY+0x100+(k+1)*8 if k<3 else 0,0)
            o.write(0xBA1768,'<I',UTILITY+0x100)
            o.write(CAR,'<I',VTABLE);o.write(CAR+0x384,'<I',HANDLING);o.write(CAR+0x590,'<i',base)
            o.write(VTABLE+0x70,'<I',0x6D56C0 if base==0 else 0x6F0190)
            o.write(VTABLE+0x98,'<I',0x6A2330);o.write(VTABLE+0x6C,'<I',0x6A6AE0)
            o.write(0xC1CDC0,'<BBHI',first,second,0,flags)
            o.write(CAR+0x5A9,'<6B',*[status]*6)
            o.write(ANIM+0x1C,'<I',delta)
            o.write(ANIM+0x34,'<II',0x646970,TASK)
            for at in (TASK,CLONE):o.uc.mem_write(at,rng.randbytes(64))
            o.write(TASK,'<II',0x86EEE8 if slow else 0x86ED74,PED)
            o.write(TASK+8,'<B',int(finished));o.write(TASK+0xC,'<IIiI',ANIM if anim else 0,CAR if target else 0,door,UTILITY if utility else 0)
            o.write(TASK+0x1C,'<B',int(quit))
            if target and op not in (0,1):o.call(0x571B70,TASK+0x10,this=CAR)
            before=bytes(o.uc.mem_read(TASK,64));events.clear();active=TASK;size=32 if slow else 28
            result=0;out=TASK
            if op in (0,1):
                result=o.call(0x647FE0 if slow else 0x646810,CAR if target else 0,door,UTILITY if utility else 0,*([int(quit)] if slow else []),this=TASK)
            elif op in (2,3):
                active=CLONE;out=CLONE
                result=o.call(0x649FD0 if slow else 0x649C40,this=TASK)
                assert bytes(o.uc.mem_read(TASK,64))==before
            elif op in (4,5):o.call(0x648070 if slow else 0x646890,this=TASK)
            elif op in (6,7):result=o.call(0x64BFB0 if slow else 0x646900,PED,priority,0,this=TASK)&255
            elif op in (8,9):o.call(0x648180 if slow else 0x646970,UTILITY,TASK) # callback argument deliberately differs from stored association
            else:result=o.call(0x64DC40,PED,this=TASK)&255
            task_type=o.call(0x648060 if slow else 0x646880,this=TASK)
            present=int(result!=0) if op<4 else 1
            fields=state(out) if present else [0]*5
            q=o.read(out+0x1C,'<B')[0] if slow and present else 0
            callback=o.read(ANIM+0x34,'<I')[0]
            resolve=(n%7)==0
            if resolve:o.call(0x571A40,this=CAR)
            head=o.read(CAR+0x24,'<I')[0];refs=0
            while head:
                refs+=1;assert refs<=2;head=o.read(head,'<I')[0]
            free=o.read(0xBA1768,'<I')[0];free_count=0
            while free:
                free_count+=1;assert free_count<=4;free=o.read(free,'<I')[0]
            assert free_count+refs==4,(i,op,target,resolve,free_count,refs,o.read(CAR+0x24,'<I'))
            f.emit('C',op,int(target),door,int(utility),int(anim),int(finished),int(quit),int(allow),priority,base,status,delta,first,second,flags,
                   (int(result!=0) if op<4 else result),task_type,*fields,q,o.read(ANIM+0x1C,'<I')[0],int(callback!=0x4D1390),*o.read(CAR+0x5A9,'<6B'),int(resolve),int(o.read(TASK+0x10,'<I')[0]!=0),int(o.read(CLONE+0x10,'<I')[0]!=0) if op in (2,3) and present else 0,refs,len(events)//6,*events)
    assert promotions=={(door,status) for door in (8,9,10,11) for status in (0,2)},promotions
    print('car_shuffle_drag: 2816 cases; 13 issue functions, native StartAnim/ComputeAnimID/ProcessOpenDoor/Damage retained')

if __name__=='__main__':main()
