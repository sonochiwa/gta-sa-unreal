"""Nine EnterCarAsDriverTimed methods with real child constructors and temporary-event classifier.
Only task allocation, entity references and synthetic backend child/event virtuals are services.
Native allocation-failure branches dereference NULL; valid factory profiles require success.
"""
import random
from unicorn import UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_ECX
from exe_oracle import ExeOracle,Fixture,oracle_arguments
T=ExeOracle.DATA
C,A,N,V,W,P,E,PAR,VT,EVT,ABORT,DELETE,TYPE=[T+x for x in [0x1000,0x1100,0x2000,0x3000,0x4000,0x5000,0x6000,0x7000,0x8000,0x8100,0x9000,0x9010,0x9020]]
PTR={0:0,1:T,2:C,3:A,4:N,5:V,6:W,7:P,8:E,9:PAR};ID={v:k for k,v in PTR.items()}
TIME=0xB7CB84
FUN=[0x63AD70,0x63ADF0,0x63AE00,0x63AE60,0x63AED0,0x63AEE0,0x63AFF0,0x63D780,0x6405B0]


def state(o,p):
    parent,child,vehicle,maximum,move,start,interval,started,stopped=o.read(p+4,'<IIIiiIIBB')
    return [ID[parent],ID[child],ID[vehicle],maximum,move,start,interval,started,stopped]


class World:
    def __init__(self,exe):
        self.o=o=ExeOracle(exe)
        self.expected_null=None;self.null_write=None
        o.uc.hook_add(UC_HOOK_MEM_WRITE,self.observe_null_write,begin=0x14,end=0x27)
        for address,fn,pop in [(0x61A5A0,self.allocate,0),(0x571B70,self.register,4),
                               (0x571A00,self.clean,4),(ABORT,self.abort,12),(DELETE,self.delete,4),(TYPE,self.event_type,0)]:
            o.service(address,fn,pop=pop)

    def observe_null_write(self,uc,access,address,size,value,user):
        if self.expected_null is None:
            raise AssertionError(f'unexpected NULL write at {address:#x}')
        self.null_write=(address,size,value)
        uc.emu_stop()

    def prove_allocation_contract(self):
        for mode,address,size in [(7,0x14,4),(8,0x24,4),(5,0x18,1)]:
            self.expected_null=address;self.null_write=None
            inputs=[mode,256,5,5000,6,9,2,1000,5000,1,0,6000,1,1,1,9,0,0,0]
            try:
                self.run(inputs)
            except RuntimeError:
                assert self.null_write is not None and self.null_write[:2]==(address,size),self.null_write
            else:
                raise AssertionError('native allocation failure unexpectedly returned')
            finally:
                self.expected_null=None
        print('native allocation contract: 3 NULL-write failures confirmed (Clone, First, Control)')

    def advance(self,amount):
        self.o.write(TIME,'<I',(self.o.read(TIME,'<I')[0]+amount)&0xFFFFFFFF)

    def allocate(self,o,arg):
        self.size=arg(0);self.allocated=True;self.trace.extend([3,self.size])
        if self.flags & 1:
            o.write(T+12,'<Iii',W,-123,-7);self.advance(71)
        return 0 if self.flags & 256 else N

    def register(self,o,arg):
        owner=1 if arg(0)==T+12 else 4
        self.trace.extend([2,ID[o.uc.reg_read(UC_X86_REG_ECX)],owner])
        if self.flags & 2:
            o.write(T+16,'<ii',45,33);self.advance(17)

    def clean(self,o,arg):
        self.trace.extend([4,ID[o.uc.reg_read(UC_X86_REG_ECX)],1])
        if self.flags & 4:
            o.write(T+8,'<I',A)

    def abort(self,o,arg):
        self.trace.extend([1,ID[o.uc.reg_read(UC_X86_REG_ECX)],ID[arg(0)],arg(1) if arg(1)<0x80000000 else arg(1)-0x100000000,ID[arg(2)]])
        if self.flags & 8:
            o.write(T+8,'<I',A)
        if self.flags & 16:
            self.advance(101)
        if self.flags & 32:
            old=o.read(P+0x46C,'<I')[0];o.write(P+0x46C,'<I',old^0x100)
        if self.flags & 64:
            o.write(T+12,'<I',W)
        return self.abort_result

    def delete(self,o,arg):
        self.trace.extend([5,ID[o.uc.reg_read(UC_X86_REG_ECX)],arg(0)])

    def event_type(self,o,arg):
        self.trace.extend([6,8,self.event])
        if self.flags & 128:
            self.advance(303)
        return self.event

    def run(self,inputs):
        mode,self.flags,vehicle,maximum,move,parent,child,start,interval,started,stopped,now,self.abort_result,priority,event_present,self.event,in_vehicle,driver,other_driver=inputs
        o=self.o;self.trace,self.allocated,self.size=[],False,0
        o.write(0,'<I',0xFFFFFFFF)
        o.zero(T,0xA000)
        o.write(T,'<IIIIiiIIBB',0x86E720,PTR[parent],PTR[child],PTR[vehicle],maximum,move,start,interval,started,stopped)
        for child_ptr in [C,A]:o.write(child_ptr,'<I',VT)
        o.write(VT,'<I',DELETE);o.write(VT+24,'<I',ABORT)
        o.write(E,'<I',EVT);o.write(EVT+4,'<I',TYPE)
        o.write(P+0x46C,'<I',0x100 if in_vehicle else 0)
        o.write(V+0x460,'<I',P if driver else 0);o.write(W+0x460,'<I',P if other_driver else 0)
        o.write(TIME,'<I',now)
        args=[PTR[vehicle],maximum] if mode==0 else [P,priority,E if event_present else 0] if mode==3 else [E] if mode==6 else [P] if mode in [4,5,8] else []
        result=o.call(FUN[mode],*args,this=T)
        result=0 if mode in [0,2,6] else result if mode==1 else result&255 if mode==3 else ID[result]
        output=[result,*state(o,T),o.read(TIME,'<I')[0],int(bool(o.read(P+0x46C,'<I')[0]&0x100)),len(self.trace),*self.trace,int(self.allocated)]
        if self.allocated:
            if mode==7:output.extend(state(o,N))
            elif mode==8:
                output.extend([ID[o.read(N+4,'<I')[0]],ID[o.read(N+8,'<I')[0]],ID[o.read(N+12,'<I')[0]],o.read(N+16,'<B')[0],
                               *o.read(N+20,'<5i'),*o.read(N+40,'<2B'),o.read(N+56,'<I')[0],o.read(N+60,'<B')[0],
                               o.read(N+64,'<I')[0],o.read(N+68,'<B')[0],o.read(N+72,'<I')[0]])
            else:
                output.extend([ID[o.read(N+4,'<I')[0]],o.read(N+8,'<B')[0],o.read(N+12,'<I')[0],ID[o.read(N+16,'<I')[0]],
                               o.read(N+20,'<I')[0],*o.read(N+24,'<3B')])
        return output


def cases(seed):
    r=random.Random(seed)
    for n in range(2304):
        mode=n%9;now=r.choice([0,1,5000,0xFFFFFFFF,r.getrandbits(32)])
        start=r.choice([now,(now-5000)&0xFFFFFFFF,r.getrandbits(32)])
        yield [mode,r.randrange(256),r.choice([0,5,6]),r.choice([-2147483648,-1,0,1,5000,2147483647]),r.choice([-1,0,4,6,7,2147483647]),
               r.choice([0,9]),r.choice([0,2,3]) if mode in [0,1,2,4,6,7,8] else r.choice([2,3]),start,
               r.choice([0,1,5000,0x7FFFFFFF,0xFFFFFFFF]),r.randrange(2),r.randrange(2),now,r.randrange(2),
               r.choice([-1,0,1,2,3,2147483647]),r.randrange(2),r.choice([-1,*range(100)]),r.randrange(2),r.randrange(2),r.randrange(2)]
    for n in range(256):
        yield [3 if n%2==0 else 6,[0,16,128,144][(n//4)%4],5,5000,6,9,2,0xFFFFFF00,
               [0,1,5000,0xFFFFFFFF][(n//16)%4],1,n%3==0,100,n%5!=0,1 if n%4<2 else 2,1,n//2-1,0,0,0]
    for n in range(256):
        start=1000 if n&1 else 0xFFFFFF00
        now=(start+5000+[-1,0,1][n%3])&0xFFFFFFFF
        yield [5,n%256,0 if n%11==0 else 5,5000,6,9,2,start,5000,1,1 if n%7==0 else 0,now,
               0 if n%5==0 else 1,1,0,9,1 if n%4==0 else 0,1 if n%3==0 else 0,1 if n%13==0 else 0]


def main():
    args=oracle_arguments(__doc__,seed=299);world=World(args.exe)
    world.prove_allocation_contract()
    with Fixture(args.fixture) as f:
        for inputs in cases(args.seed):f.emit('C',*map(int,inputs),*world.run(inputs))


if __name__=='__main__':main()
