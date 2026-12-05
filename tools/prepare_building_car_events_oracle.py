"""Building/car events. Real event bodies, normalization, model-bound reads,
history/task lookups and entity references execute. Only event-pool allocation
is a service. Synthetic input event/task vtables expose their supplied fields.
The buggy CarUpsideDown destructor is outside the task and is not executed.
"""
from itertools import product
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments

A=ExeOracle.DATA
P,B,O,V,V2,IP,M,MI,COL,REFS,POOL,VEC,CURRENT,TASK,VT=(A+i*0x1000 for i in range(1,16))
B2=B+0x800
IDS={0:0,P:1,O:2,V:3,V2:4,B:5,B2:6}

class Runner:
    def __init__(self,exe):
        self.o=ExeOracle(exe);self.o.service(0x4B5570,self.allocate)
        for off,code in [(0x100,'8b4104c3'),(0x110,'8b4120c3'),(0x120,'8b4124c3')]:
            self.o.uc.mem_write(ExeOracle.STOP+off,bytes.fromhex(code))
    def allocate(self,o,arg):
        if not self.allocated:return 0
        o.zero(POOL,0x100);return POOL
    def reset(self):
        o=self.o;o.zero(A,0x20000);o.write(0,'<I',0xFFFFFFFF);self.allocated=True
        for i in range(32):o.write(REFS+i*8,'<II',REFS+(i+1)*8 if i<31 else 0,0)
        o.write(0xBA1768,'<I',REFS)
        o.write(B+0x36,'<B',1);o.write(B+0x2E,'<B',1)
        o.write(P+0x47C,'<I',IP);o.write(P+0x14,'<I',M)
        o.write(VT+4,'<I',ExeOracle.STOP+0x100)
        o.write(VT+0x100+8,'<I',ExeOracle.STOP+0x120)
        o.write(VT+0x100+16,'<I',ExeOracle.STOP+0x110)
    def contact_ctor(self,present,piece,move,xyz):
        o=self.o;o.write(VEC,'<6I',*xyz)
        o.call(0x4ACF00,piece,xyz[0],B if present else 0,VEC,VEC+12,move,this=A)
    def contact(self,present,piece,move,xyz):
        self.reset();self.contact_ctor(present,piece,move,xyz);o=self.o
        out=[o.read(A+4,'<i')[0],o.read(A+8,'<B')[0],*o.read(A+12,'<HhI'),IDS[o.read(A+20,'<I')[0]],*o.read(A+24,'<6I')]
        o.call(0x4ACFF0,this=A)
        return out
    def building(self,flags,temporary,move,current,same,xyz):
        self.reset();o=self.o;self.contact_ctor(1,0,move,[*xyz[:3],0,0,0])
        o.write(P+0x598,'<i',0 if flags&1 else 2);o.write(P+0x530,'<i',54 if flags&2 else 0)
        o.write(P+0xFC,'<I',V if flags&4 else 0);o.write(B+0x1C,'<I',0x400000 if temporary else 0)
        o.write(M+16,'<3I',*xyz[3:])
        if current!=-1:
            o.write(CURRENT,'<Ii',VT,current);o.write(CURRENT+20,'<I',B if same else B2)
            o.write(IP+0x3C,'<I',CURRENT)
        if flags&8:
            o.write(TASK,'<I',VT+0x100);o.write(TASK+0x20,'<i',267);o.write(IP+4,'<I',TASK)
        out=[o.call(0x4AD070,P,this=A)&255,o.call(0x4AD1E0,P,this=A)&255]
        o.call(0x4ACFF0,this=A)
        return out
    def bounds(self,temporary,xyz):
        self.reset();o=self.o;o.write(B+0x1C,'<I',0x400000 if temporary else 0)
        o.write(B+0x22,'<h',100);o.write(0xA9B0C8+400,'<I',MI);o.write(MI+20,'<I',COL)
        o.write(COL,'<6I',*xyz)
        return o.call(0x4B3120,B)&255
    def upside(self,present,ped_type,state,get_out,in_vehicle,created,kind,current):
        self.reset();o=self.o;o.call(0x4B1CC0,V if present else 0,this=A)
        o.write(P+0x598,'<i',ped_type);o.write(P+0x530,'<i',state);o.write(P+0x478,'<I',get_out<<17)
        o.write(P+0x46C,'<I',in_vehicle<<8);o.write(P+0x484,'<B',created)
        o.write(P+0x58C,'<I',V2 if current else 0);o.write(V2+0x590,'<i',kind)
        out=[o.read(A+4,'<i')[0],o.read(A+8,'<B')[0],IDS[o.read(A+12,'<I')[0]],o.call(0x4B1DB0,P,this=A)&255]
        # Harness cleanup, not the game's buggy destructor which re-registers instead.
        if present:o.call(0x571A00,A+12,this=V)
        return out
    def chat_snapshot(self,p):
        o=self.o;return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],o.read(p+12,'<B')[0],IDS[o.read(p+16,'<I')[0]]]
    def chat(self,leader,present,allocated,state):
        self.reset();o=self.o;o.call(0x4AECD0,leader,O if present else 0,this=A)
        out=self.chat_snapshot(A)+[o.call(0x4AED30,this=A),o.call(0x4AED40,this=A),o.call(0x4AED50,this=A)]
        o.write(P+0x530,'<i',state);out+=[o.call(0x4AEDC0,P,this=A)&255]
        o.write(A+4,'<i',1234);o.write(A+8,'<B',1);self.allocated=allocated;p=o.call(0x4B7210,this=A)
        out+=[int(p!=0)]
        if p:out+=self.chat_snapshot(p);o.call(0x4AED60,this=p)
        out+=self.chat_snapshot(A);o.call(0x4AED60,this=A)
        assert o.read(O+0x24,'<I')[0]==0
        return out
    def stolen(self,criminal,vehicle,cstate,state,ped_type,in_vehicle,current):
        self.reset();o=self.o;o.call(0x4B1740,O if criminal else 0,V if vehicle else 0,this=A)
        o.write(O+0x530,'<i',cstate);o.write(P+0x530,'<i',state);o.write(P+0x598,'<i',ped_type)
        o.write(P+0x46C,'<I',in_vehicle<<8);o.write(P+0x58C,'<I',(0,V,V2)[current])
        out=[o.read(A+4,'<i')[0],o.read(A+8,'<B')[0],IDS[o.read(A+12,'<I')[0]],IDS[o.read(A+16,'<I')[0]],o.call(0x4B1860,P,this=A)&255]
        o.call(0x4B17F0,this=A)
        return out

def main():
    args=oracle_arguments(__doc__,seed=252);r=Runner(args.exe);rng=random.Random(args.seed)
    with Fixture(args.fixture) as f:
        for i,move in enumerate((-65537,-32769,-32768,-1,0,1,32767,32768,65536)):
            xyz=[bits(v) for v in (i+0.125,-i-0.25,-0.,12.5,-4.,0.)]
            for present in (0,1):f.emit('C',present,(i*9973)&0xFFFF,move,*xyz,*r.contact(present,(i*9973)&0xFFFF,move,xyz))
        for values in product((0,1),(-1,0,1,2),(0,54,55),(0,1),(0,1),(0,2),(0,2,5,9)):
            f.emit('U',*values,1,*r.upside(*values,1))
        for present,state in product((0,1),(0,54,55)):
            values=(present,2,state,1,1,2,0,0);f.emit('U',*values,*r.upside(*values))
        for values in product((0,1),(0,1),(0,1),(0,54,55)):f.emit('H',*values,*r.chat(*values))
        for values in product((0,1),(0,1),(0,54,55),(0,54,55),(0,6,7),(0,1),(0,1,2)):
            f.emit('S',*values,*r.stolen(*values))
        for temp,dx,dy,dz in product((0,1),(-7.,-6.,-5.9999995,0.,5.9999995,6.,7.),(-7.,0.,6.,7.),(-2.,1.9999999,2.,2.0000002,100.)):
            xyz=[bits(v) for v in (0.,0.,0.,dx,dy,dz)];f.emit('B',temp,*xyz,r.bounds(temp,xyz))
        cases=[]
        for flags,temp,z in product(range(16),(0,1),(0.70699996,0.707,0.7070001)):
            cases.append(((flags,temp,4,-1,0),(0.,-1.,z,0.,1.,0.)))
        for current,same,y in product((-1,6,60,31,42),(0,1),(0.42199997,0.422,0.42200003,0.49999997,0.5,0.50000006,0.86599994,0.866,0.86600006,1.,0.,-1.)):
            cases.append(((0,0,4,current,same),(0.,-1.,0.,0.,y,0.)))
        for move in (-1,0,1,2,4):cases.append(((0,0,move,-1,0),(0.,-1.,0.,0.,1.,0.)))
        for x,y in ((0.,0.),(-0.,-0.),(float('nan'),1.),(1.,float('nan'))):
            cases.append(((0,0,4,-1,0),(x,y,0.,0.,1.,0.)))
        for _ in range(32):cases.append(((0,0,4,-1,0),tuple(rng.uniform(-2.,2.) for _ in range(6))))
        for values,vec in cases:
            xyz=[bits(v) for v in vec];f.emit('A',*values,*xyz,*r.building(*values,xyz))

if __name__=='__main__':main()
