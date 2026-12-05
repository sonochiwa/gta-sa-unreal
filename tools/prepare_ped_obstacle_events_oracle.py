"""Potential obstacle and group command events against gta_sa.exe 1.0 US.
All listed entries and real references, group membership, task lookup and sphere geometry
execute. Only event-pool allocation is a service. Handles are a projection of live native
identities; fixtures do not prove automatic nulling in the portable value summaries.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments

A = ExeOracle.DATA
ENTITY, PED, INTEL, TASK, POS, TARGET, REFS, NEW, GROUP = [A + i * 0x1000 for i in range(1,10)]

class Runner:
    def __init__(self, exe):
        self.o = ExeOracle(exe)
        self.allocated = True
        self.o.service(0x4B5570, lambda o, arg: NEW if self.allocated else 0)

    def reset(self):
        o = self.o
        o.zero(A, 0x20000)
        o.write(0, '<I', 0xFFFFFFFF)
        o.write(0xBA1768, '<I', REFS)
        for i in range(20):
            o.write(REFS+i*8, '<II', REFS+(i+1)*8 if i<19 else 0, 0)
        o.write(ENTITY+0x36, '<B', 3)

    def response(self, address=A):
        o = self.o
        return [o.read(address+4,'<i')[0],o.read(address+8,'<B')[0],o.read(address+12,'<B')[0],*o.read(address+14,'<hh')]

    def destroy(self, address):
        o=self.o
        vt=o.read(address,'<I')[0]
        o.call(o.read(vt,'<I')[0],0,this=address)

    def ctor(self,kind,present,move,position,allocated):
        o=self.o
        self.reset()
        entity=ENTITY if present else 0
        o.write(POS,'<3I',*position)
        if kind in (0,1): o.call(0x5F6340 if kind==0 else 0x609250,entity,this=A)
        elif kind==2: o.call(0x4AE1A0,entity,this=A)
        elif kind==3: o.call(0x4AE5D0,entity,move,this=A)
        elif kind==4: o.call(0x4AE6E0,entity,POS,move,this=A)
        else: o.call(0x4AE320,entity,move,this=A)
        out=self.response()
        if kind in (0,1): out += [o.read(A+20,'<i')[0],42 if o.read(A+24,'<I')[0] else 0]
        elif kind==4: out += [42 if o.read(A+32,'<I')[0] else 0,*o.read(A+20,'<3I'),o.read(A+36,'<i')[0]]
        else:
            out += [42 if o.read(A+20,'<I')[0] else 0]
            if kind!=2: out += [o.read(A+24,'<i')[0]]
        if kind==2:
            out += [o.call(0x4AE210),o.call(0x4AE220),o.call_float(0x4AE250)]
            o.write(A+4,'<i',123)
            o.write(A+8,'<B',1)
            o.write(A+14,'<hh',999,888)
            self.allocated=bool(allocated)
            clone=o.call(0x4B6F40,this=A)
            out += [int(bool(clone))]
            if clone:
                out += self.response(clone)+[42 if o.read(clone+20,'<I')[0] else 0]
                self.destroy(clone)
        self.destroy(A)
        assert o.read(ENTITY+36,'<I')[0]==0
        return out

    def fire(self,strength,move,alive,task_kind,position,target):
        o=self.o
        self.reset()
        o.write(POS,'<3I',*position)
        o.write(TARGET,'<3I',*target)
        o.call(0x4B1E20,POS,strength,move,this=A)
        out=self.response()+list(o.read(A+20,'<5I'))+[o.read(A+40,'<i')[0]]
        o.write(PED+0x530,'<I',0 if alive else 54)
        o.write(PED+0x47C,'<I',INTEL)
        o.write(PED+4,'<fff',-10,0,0)
        if task_kind:
            o.call(0x667CD0,move,TARGET,bits(.5),0,0,this=TASK)
            if task_kind==2: o.call(0x62F310,0,0,0,bits(8),this=TASK)
            o.write(INTEL+4,'<I',TASK)
        out += [o.call(0x4B6890,PED,this=A)&255]
        return out

    def group(self,leader,player,area,present,ignore,mismatch):
        o=self.o
        self.reset()
        lead=ENTITY if leader else 0
        o.write(GROUP+8+32,'<I',lead)
        o.write(ENTITY+0x598,'<I',0 if player else 4)
        o.write(ENTITY+47,'<B',area)
        for i in range(7):
            member= A+0x10000+i*0x800
            o.write(GROUP+8+4*(i+1),'<I',member if present>>i&1 else 0)
            o.write(member+47,'<B',area^1 if mismatch>>i&1 else area)
            o.write(member+0x474,'<B',32 if ignore>>i&1 else 0)
        return [o.call(0x4B2530,GROUP,this=A)&255]

    def priority(self,other_kind):
        o=self.o
        self.reset()
        o.write(POS,'<fff',1,2,3)
        o.call(0x4AE6E0,ENTITY,POS,4,this=A)
        if other_kind==0: o.call(0x4AE1A0,ENTITY,this=NEW)
        elif other_kind==1: o.call(0x4B2080,ENTITY,this=NEW)
        elif other_kind==2: o.call(0x4B1E20,POS,bits(1),4,this=NEW)
        else: o.call(0x4AE6E0,ENTITY,POS,4,this=NEW)
        vt=o.read(NEW,'<I')[0]
        ownvt=o.read(A,'<I')[0]
        own=o.call(o.read(ownvt+8,'<I')[0],this=A)
        ty=o.call(o.read(vt+4,'<I')[0],this=NEW)
        priority=o.call(o.read(vt+8,'<I')[0],this=NEW)
        result=o.call(0x4AE950,NEW,this=A)&255
        self.destroy(NEW);self.destroy(A)
        return [own,ty,priority,result]

def main():
    args=oracle_arguments(__doc__,seed=87)
    rng=random.Random(args.seed);runner=Runner(args.exe)
    with Fixture(args.fixture) as f:
        for kind in range(6):
            for i in range(16):
                present=1 if kind==4 else i%2
                move=[-0x80000000,-1,0,1,4,6,7,0x7FFFFFFF][i%8]
                position=[bits(1.25),0x80000000,bits(-3.5)]
                inputs=[kind,present,move,*position,i%2]
                f.emit('C',*inputs,*runner.ctor(kind,present,move,position,i%2))
        for i in range(256):
            strength=[bits(-1),bits(0),0x3F7FFFFF,bits(1),0x3FFFFFFF,bits(2),bits(10),0x7FC12345][i%8]
            move=[1,4,6,-1][(i//8)%4]
            alive=(i//32)%2;task_kind=(i//64)%3
            position=[bits(0),bits(rng.choice([0,.5,1.05,1.35,1.85,3])),0]
            target=[bits(10),0,0]
            inputs=[strength,move,alive,task_kind,*position,*target]
            f.emit('F',*inputs,*runner.fire(strength,move,alive,task_kind,position,target))
        for i in range(256):
            inputs=[i%2,(i//2)%2,i%256,rng.randrange(128),rng.randrange(128),rng.choice([0,1,64,127])]
            f.emit('G',*inputs,*runner.group(*inputs))
        for kind in range(4): f.emit('P',*runner.priority(kind))

if __name__=='__main__':main()
