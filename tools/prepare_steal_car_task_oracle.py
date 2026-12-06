"""Eight StealCar methods, real EnterDriver/AutoDriver/Pause/FleeScene constructors.
Only allocation, references, speech and synthetic child metadata/abort/deletion are services.
All gameplay state and fixture inputs are synthetic; target and constructor bodies execute.
"""
import random
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
from exe_oracle import ExeOracle,Fixture,oracle_arguments,bits
T=ExeOracle.DATA
C,A,N,V,W,P,Q,R,PAR,VT,TYPE,ABORT,DELETE=[T+x for x in [0x1000,0x1100,0x2000,0x3000,0x4000,0x5000,0x6000,0x7000,0x8000,0x9000,0xA000,0xA010,0xA020]]
PTR={0:0,1:T,2:C,3:A,4:N,5:V,6:W,7:P,8:Q,9:R,10:PAR};ID={v:k for k,v in PTR.items()}
TIME=0xB7CB84
FUN=[0x63B7D0,0x63B840,0x63B850,0x63D980,0x640F30,0x6440B0,0x644210,0x644250]
CTOR={0x6402F0:701,0x648F40:827,0x48E750:202,0x4B8920:726}


def state(o,p):
    parent,child,vehicle,start,interval,started,stopped=o.read(p+4,'<5I2B')
    return [ID[parent],ID[child],ID[vehicle],ID[o.read(p+28,'<I')[0]],start,interval,started,stopped]


class World:
    def __init__(self,exe):
        self.o=o=ExeOracle(exe)
        for address,fn,pop in [(0x61A5A0,self.allocate,0),(0x571B70,self.register,4),(0x571A00,self.clean,4),
                               (TYPE,self.kind,0),(ABORT,self.abort,12),(DELETE,self.delete,4),(0x5EFFE0,self.say,24)]:
            o.service(address,fn,pop=pop)
        for address in CTOR:
            o.uc.hook_add(UC_HOOK_CODE,self.constructor,begin=address,end=address)

    def arg(self,n):
        return self.o.read(self.o.uc.reg_read(UC_X86_REG_ESP)+4+4*n,'<I')[0]

    def advance(self,amount):
        self.o.write(TIME,'<I',(self.o.read(TIME,'<I')[0]+amount)&0xFFFFFFFF)

    def allocate(self,o,arg):
        self.trace.extend([3,arg(0)]);self.allocated=not(self.flags&1)
        if self.flags & 2:
            o.write(T+12,'<I',W);o.write(T+28,'<I',R)
            o.write(P+0x58C,'<I',W);o.write(P+0x598,'<i',20);self.advance(71)
        return N if self.allocated else 0

    def reference(self,o,arg,register):
        ref=arg(0);owner=1 if T<=ref<T+32 else 4;slot=int(ref==T+28)
        self.trace.extend([2 if register else 4,ID[o.uc.reg_read(UC_X86_REG_ECX)],owner,slot])
        if not register and self.flags & 8:
            o.write(T+8,'<I',A);o.write(T+12,'<I',W)
            if slot==0:o.write(T+28,'<I',R)
        if self.flags & (64 if register else 128):o.write(ref,'<I',0)

    def register(self,o,arg):self.reference(o,arg,True)
    def clean(self,o,arg):self.reference(o,arg,False)

    def kind(self,o,arg):
        self.trace.extend([1,ID[o.uc.reg_read(UC_X86_REG_ECX)],self.child_kind])
        if self.flags & 4:o.write(T+8,'<I',A);self.advance(31)
        return self.child_kind

    def abort(self,o,arg):
        self.trace.extend([8,ID[o.uc.reg_read(UC_X86_REG_ECX)],ID[arg(0)],arg(1),arg(2)])
        if self.flags & 16:o.write(T+8,'<I',A);self.advance(101)
        return self.abort_result

    def delete(self,o,arg):self.trace.extend([5,ID[o.uc.reg_read(UC_X86_REG_ECX)],arg(0)])

    def constructor(self,uc,address,size,user):
        typ=CTOR[address]
        self.trace.extend([6,typ,4,0 if typ==202 else ID[self.arg(0)],self.arg(0) if typ==202 else 0])

    def say(self,o,arg):
        self.trace.extend([7,ID[o.uc.reg_read(UC_X86_REG_ECX)],*[arg(i) for i in range(6)]])
        if self.flags & 32:
            o.write(T+28,'<I',R);o.write(P+0x58C,'<I',W);o.write(P+0x598,'<i',20)
        return 0

    def run(self,inputs):
        o=self.o;it=iter(inputs)
        mode,self.flags,vehicle,original,parent,child,start,interval,started,stopped,now,requested,self.child_kind,self.abort_result,ped_arg=[next(it) for _ in range(15)]
        self.trace,self.allocated=[],False
        o.zero(T,0xB000);o.write(0,'<I',0xFFFFFFFF)
        o.write(T,'<4IIIBB',0x86E7FC,PTR[parent],PTR[child],PTR[vehicle],start,interval,started,stopped)
        o.write(T+28,'<I',PTR[original]);o.write(TIME,'<I',now)
        o.write(C,'<I',VT);o.write(A,'<I',VT);o.write(VT,'<I',DELETE);o.write(VT+16,'<I',TYPE);o.write(VT+24,'<I',ABORT)
        for ped in [P,Q,R]:
            typ,current,in_vehicle,collision,wanted=[next(it) for _ in range(5)]
            o.write(ped+0x598,'<i',typ);o.write(ped+0x58C,'<I',PTR[current])
            o.write(ped+0x46C,'<I',0xA0000000 | (0x100 if in_vehicle else 0))
            o.write(ped+0x1C,'<I',0x1200 | collision)
            o.write(ped+0x478,'<I',0xA0000000 | (0x800 if wanted else 0))
        for car in [V,W]:
            driver,mad,mission,speed=[next(it) for _ in range(4)]
            o.write(car+0x460,'<I',PTR[driver]);o.write(car+0x42E,'<B',0x80 | (8 if mad else 0))
            o.write(car+0x3BA,'<B',mission);o.write(car+0x3D0,'<B',speed)
        assert list(it)==[]
        args=[PTR[vehicle]] if mode==0 else [requested,PTR[ped_arg]] if mode==4 else [P] if mode in [5,6,7] else []
        result=o.call(FUN[mode],*args,this=T)
        result=0 if mode in [0,2] else result if mode==1 else ID[result]
        output=[result,*state(o,T),o.read(TIME,'<I')[0],len(self.trace),*self.trace,int(self.allocated)]
        if self.allocated:
            if mode==3:output.extend(state(o,N))
            else:
                vtable=o.read(N,'<I')[0];kind=o.call(o.read(vtable+16,'<I')[0],this=N)
                if kind==701:output.extend([kind,ID[o.read(N+4,'<I')[0]],ID[o.read(N+8,'<I')[0]],ID[o.read(N+12,'<I')[0]],o.read(N+16,'<B')[0]&15,o.read(N+36,'<i')[0]])
                elif kind==827:output.extend([kind,ID[o.read(N+4,'<I')[0]],ID[o.read(N+8,'<I')[0]]])
                elif kind==202:output.extend([kind,ID[o.read(N+4,'<I')[0]],*o.read(N+8,'<IIBB'),o.read(N+20,'<i')[0]])
                elif kind==726:output.extend([kind,ID[o.read(N+4,'<I')[0]],ID[o.read(N+8,'<I')[0]],ID[o.read(N+12,'<I')[0]],o.read(N+16,'<I')[0],*o.read(N+20,'<ii'),o.read(N+28,'<B')[0],o.read(N+32,'<B')[0],o.read(N+36,'<I')[0],o.read(N+40,'<i')[0]])
                else:raise AssertionError(kind)
        for ped in [P,Q,R]:
            flags=o.read(ped+0x46C,'<I')[0];collision=o.read(ped+0x1C,'<I')[0];wanted=o.read(ped+0x478,'<I')[0]
            assert flags & ~0x100==0xA0000000 and collision & ~1==0x1200 and wanted & ~0x800==0xA0000000
            output.extend([o.read(ped+0x598,'<i')[0],ID[o.read(ped+0x58C,'<I')[0]],int(bool(flags&0x100)),collision&1,int(bool(wanted&0x800))])
        for car in [V,W]:
            mad=o.read(car+0x42E,'<B')[0];assert mad & ~8==0x80
            output.extend([ID[o.read(car+0x460,'<I')[0]],int(bool(mad&8)),o.read(car+0x3BA,'<B')[0],o.read(car+0x3D0,'<B')[0]])
        return output


def cases(seed):
    r=random.Random(seed)
    for n in range(2048):
        mode=n%8;flags=(n//8)%256;typ=r.choice([701,827,726,202,-1,999])
        now=r.choice([0,1,10000,0xFFFFFFFF,r.getrandbits(32)])
        h=[mode,flags,r.choice([0,5,6]),r.choice([0,7,8,9]),r.choice([0,10]),r.choice([2,3]) if mode in [5,7] else r.choice([0,2,3]),
           r.choice([now,(now-10000)&0xFFFFFFFF,r.getrandbits(32)]),r.choice([0,1,10000,0xFFFFFFFF]),r.randrange(2),r.randrange(2),now,
           r.choice([701,827,726,202,1302,702,-1,999]),typ,r.randrange(2),r.choice([0,7])]
        peds=[]
        for i in range(3):
            current=r.choice([0,5,6]);inside=r.randrange(2)
            if i==0 and mode==5 and (typ==827 or inside):current=r.choice([5,6])
            peds.extend([r.choice([0,1,4,20,-1]),current,inside,r.randrange(2),r.randrange(2)])
        cars=[]
        for _ in range(2):cars.extend([r.choice([0,7,8,9]),r.randrange(2),r.randrange(256),r.randrange(256)])
        yield h+peds+cars
    for n in range(256):
        h=[5,n%256,5,8,10,2,1000,10000,1,0,11000,1302,[701,827,726,202][n%4],1,7]
        peds=[20 if n&4 else 4,5 if n&8 else 6,n%3!=0,0,0,[0,1,4,20][(n//8)%4],0,0,0,0,4,0,0,0,0]
        yield h+list(map(int,peds))+[8,0,254,255,9,0,253,254]
    for n in range(256):
        start=1000 if n&1 else 0xFFFFFF00;now=(start+10000+[-1,0,1][n%3])&0xFFFFFFFF
        h=[7,n%256,0 if n%3==0 else 5,8,10,2,start,10000,1,n%7==0,now,202,701,n%5!=0,7]
        yield list(map(int,h))+[20,5,0,0,0,4,0,0,0,0,4,0,0,0,0]+[8,0,0,0,9,0,0,0]


def main():
    args=oracle_arguments(__doc__,seed=326);world=World(args.exe)
    with Fixture(args.fixture) as f:
        for inputs in cases(args.seed):f.emit('C',*map(int,inputs),*world.run(inputs))


if __name__=='__main__':main()
