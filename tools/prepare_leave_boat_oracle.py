"""All eight LeaveBoat methods and the real CarSetPedOut constructor in GTA SA 1.0 US.

Only task allocation, entity references and synthetic child deletion are services.
Expected state, ordered requests and constructor fields come from native instructions.
"""
import random
from unicorn.x86_const import UC_X86_REG_ECX
from exe_oracle import ExeOracle, Fixture, oracle_arguments

TASK=ExeOracle.DATA
CHILD,ALT,NEW,BOAT,OTHER,PARENT,VT,DELETE=[TASK+n for n in [0x1000,0x1100,0x2000,0x3000,0x4000,0x5000,0x6000,0x7000]]
POINTERS={0:0,1:TASK,2:CHILD,3:ALT,4:NEW,5:BOAT,6:OTHER,7:PARENT}
IDS={p:i for i,p in POINTERS.items()}
FUNCTIONS=[0x63BB60,0x63BBC0,0x63BBD0,0x63BC50,0x63BC30,0x63BC40,0x63DA60,0x642270]


def state(o,p):
    parent,child,vehicle,delay=o.read(p+4,'<IIIi')
    return [IDS[parent],IDS[child],IDS[vehicle],delay]


class World:
    def __init__(self,exe):
        self.o=o=ExeOracle(exe)
        o.service(0x61A5A0,self.allocate)
        o.service(0x571B70,self.register,pop=4)
        o.service(0x571A00,self.clean,pop=4)
        o.service(DELETE,self.delete,pop=4)

    def allocate(self,o,arg):
        self.size=arg(0)
        self.trace.extend([1,self.size])
        if self.flags & 2:
            o.write(TASK+12,'<Ii',OTHER,-123)
        self.allocated=not(self.flags & 1)
        return NEW if self.allocated else 0

    def register(self,o,arg):
        owner=1 if arg(0)==TASK+12 else 4
        self.trace.extend([2,IDS[o.uc.reg_read(UC_X86_REG_ECX)],owner])
        if self.flags & 8 and (owner==1 or self.size==20):
            o.write(POINTERS[owner]+12,'<Ii',OTHER,-7)

    def clean(self,o,arg):
        self.trace.extend([3,IDS[o.uc.reg_read(UC_X86_REG_ECX)],1])
        if self.flags & 4:
            o.write(TASK+8,'<I',ALT)

    def delete(self,o,arg):
        self.trace.extend([4,IDS[o.uc.reg_read(UC_X86_REG_ECX)],arg(0)])

    def run(self,inputs):
        mode,self.flags,vehicle,delay,parent,child,kind=inputs
        self.trace,self.allocated,self.size=[],False,0
        o=self.o
        o.zero(TASK,0x8000)
        o.write(TASK,'<IIIIi',0x86E854,POINTERS[parent],POINTERS[child],POINTERS[vehicle],delay)
        o.write(CHILD,'<I',VT)
        o.write(ALT,'<I',VT)
        o.write(VT,'<I',DELETE)
        args=[POINTERS[vehicle],delay] if mode==0 else [kind] if mode==3 else [0] if mode in [4,5,7] else []
        result=o.call(FUNCTIONS[mode],*args,this=TASK)
        result=0 if mode in [0,2] else result if mode==1 else IDS[result]
        output=[result,*state(o,TASK),len(self.trace),*self.trace,int(self.allocated)]
        if self.allocated:
            if mode==6:
                output.extend(state(o,NEW))
            else:
                # Constructor's semantic fields; vtable/padding are not portable state.
                output.extend([IDS[o.read(NEW+4,'<I')[0]],IDS[o.read(NEW+8,'<I')[0]],
                               o.read(NEW+12,'<i')[0],*o.read(NEW+16,'<6B')])
        return output


def main():
    args=oracle_arguments(__doc__,seed=315)
    world=World(args.exe)
    r=random.Random(args.seed)
    with Fixture(args.fixture) as fixture:
        for n in range(2048):
            inputs=[n%8,(n//8)%16,r.choice([0,5,6]),r.choice([0,-1,1,5000,-2147483648,2147483647,r.randint(-2147483648,2147483647)]),
                    r.choice([0,7]),r.choice([0,2,3]),r.choice([816,816,815,817,200,-1,0])]
            fixture.emit('C',*inputs,*world.run(inputs))


if __name__=='__main__':
    main()
