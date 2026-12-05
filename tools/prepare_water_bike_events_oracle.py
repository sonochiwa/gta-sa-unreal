"""Water/interior/bike events. Real event bodies, references, protected leader
constructor and wanted queue logic execute. Only task/event allocation is a service.
A synthetic input task supplies its type through a field-reading vtable.
"""
from itertools import product
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments

A=ExeOracle.DATA
S,P,D,V,INTEL,TASK,VT,REFS,POOL,INFO,INTERIOR,WANTED,MATRIX=(A+i*0x1000 for i in range(1,14))
IDS={0:0,P:1,D:2,V:3,INFO:4,INTERIOR:5}
TIMES=(-0x80000000,-1,0,0x7FFFFFFF)

def vectors(i):return [bits(v) for v in (i+0.125,-i-0.25,-0.,12.5,i+0.5,-4.)]

class Runner:
    def __init__(self,exe):
        self.o=ExeOracle(exe)
        for addr in (0x4B5570,0x4B5620):self.o.service(addr,self.allocate)
        self.o.uc.mem_write(ExeOracle.STOP+0x100,bytes.fromhex('8b4120c3'))
    def allocate(self,o,arg):
        if not self.allocated:return 0
        o.zero(POOL,0x100);return POOL
    def reset(self):
        o=self.o;o.zero(A,0x10000);o.write(0,'<I',0xFFFFFFFF)
        self.allocated=True
        for i in range(32):o.write(REFS+i*8,'<II',REFS+(i+1)*8 if i<31 else 0,0)
        o.write(0xBA1768,'<I',REFS)
        o.write(P+0x47C,'<I',INTEL)
        o.write(VT+16,'<I',ExeOracle.STOP+0x100)
        o.write(TASK,'<I',VT)
    def water(self,ped_type,state,active):
        self.reset();o=self.o;o.call(0x4B1370,bits(1.),this=A)
        o.write(P+0x598,'<i',ped_type);o.write(P+0x530,'<i',state)
        if active!=-1:o.write(INTEL+4,'<I',TASK);o.write(TASK+0x20,'<i',active)
        return [o.call(0x4B1390,this=A),o.call(0x4B13A0,this=A),o.call(0x4B13B0,this=A),o.call(0x4B13D0,P,this=A)&255]
    def water_clone(self,allocated,value):
        self.reset();o=self.o;o.call(0x4B1370,value,this=A)
        o.write(A+4,'<i',1234);o.write(A+8,'<B',1);self.allocated=allocated
        p=o.call(0x4B7810,this=A)
        return [int(p!=0)]+([o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],o.read(p+12,'<I')[0]] if p else [])
    def interior_snapshot(self,p):
        o=self.o
        return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],IDS[o.read(p+12,'<I')[0]],IDS[o.read(p+16,'<I')[0]],o.read(p+20,'<i')[0],o.read(p+24,'<B')[0]]
    def interior_clone(self,allocated,info,interior,duration,instantly):
        self.reset();o=self.o;o.call(0x674EA0,INFO if info else 0,INTERIOR if interior else 0,duration,instantly,this=A)
        o.write(A+4,'<i',1234);o.write(A+8,'<B',1);self.allocated=allocated;p=o.call(0x674F00,this=A)
        out=[o.call(0x674EE0,this=A),o.call(0x674EF0,this=A),o.call(0x674F80,0,this=A)&255,o.call(0x674FB0,this=A),int(p!=0)]
        if p:out+=self.interior_snapshot(p)
        return out+self.interior_snapshot(A)
    def interior_valid(self,present,state,time,persistent):
        self.reset();o=self.o;o.call(0x674EA0,0,0,0,0,this=A)
        o.write(A+4,'<i',time);o.write(A+8,'<B',persistent);o.write(P+0x530,'<i',state)
        return o.call(0x4B1640,P if present else 0,this=A)&255
    def leader(self,present):
        self.reset();o=self.o;o.call(0x48E1C0,V if present else 0,this=A)
        out=[o.read(A+4,'<i')[0],o.read(A+8,'<B')[0],o.read(A+12,'<B')[0],*o.read(A+14,'<hh'),IDS[o.read(A+20,'<I')[0]]]
        o.call(0x48E220,this=A)
        assert o.read(V+0x24,'<I')[0]==0
        return out
    def bike_snapshot(self,p):
        o=self.o;drag=o.read(p+48,'<I')[0];flags=o.read(p+53,'<B')[0]
        return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],*o.read(p+12,'<8I'),o.read(p+44,'<i')[0],IDS[drag],int(drag!=0),o.read(p+52,'<B')[0],flags&1,(flags>>1)&1,*o.read(p+54,'<2B'),IDS[o.read(p+56,'<I')[0]]]
    def initialize(self,force):
        self.reset();o=self.o
        # Reused unowned pool memory, not merely an already-zero default object.
        o.write(A+4,'<i',1234);o.write(A+8,'<B',1)
        o.write(A+12,'<6I',*vectors(2))
        o.write(A+36,'<IIiI',bits(9.5),bits(-2.5),-1,D)
        o.write(A+52,'<4B',255,3 if force else 1,255,255);o.write(A+56,'<I',V)
        o.call(0x4AFC70,this=A)
        return self.bike_snapshot(A)
    def copy(self,i,force,alias):
        self.reset();o=self.o;o.call(0x4AFC70,this=S);o.call(0x4AFC70,this=A)
        o.write(S+12,'<6I',*vectors(i));o.write(S+36,'<IIiI',bits(i+0.75),bits(-i-0.5),TIMES[i%4],D if i%3 else 0)
        o.write(S+52,'<4B',(i*17)&255,(i&1)|(((i>>1)&1)<<1),(i*31)&255,(i*47)&255)
        o.write(S+56,'<I',V if i%2 else 0);o.write(S+4,'<i',100+i);o.write(S+8,'<B',1)
        if i%3:o.call(0x571B70,S+48,this=D)
        if i%2:o.call(0x571B70,S+56,this=V)
        dest=S if alias else A
        if not alias:o.write(A+4,'<i',-77);o.write(A+8,'<B',1);o.write(A+53,'<B',force<<1)
        o.call(0x4AFDD0,S,this=dest);out=self.bike_snapshot(dest)
        if not alias:o.call(0x4AFE70,this=A)
        o.call(0x4AFE70,this=S)
        assert o.read(D+0x24,'<I')[0]==0 and o.read(V+0x24,'<I')[0]==0
        return out
    def crime(self,present,dragger_type,victim_type,queue,matrix):
        self.reset();o=self.o;o.call(0x4AFC70,this=A)
        o.write(A+48,'<I',D if present else 0)
        if present:o.call(0x571B70,A+48,this=D)
        o.write(D+0x598,'<i',dragger_type);o.write(P+0x598,'<i',victim_type)
        xyz=[bits(v) for v in (12.5,-8.25,-0.)];o.write(P+4,'<3I',*xyz)
        if matrix:o.write(P+0x14,'<I',MATRIX);o.write(MATRIX+48,'<3I',*xyz)
        o.write(0xB7CD74,'<B',0);o.write(0xB7CD9C,'<I',WANTED);o.write(0xB7CB84,'<I',12345)
        if queue==1:o.write(WANTED+0x34,'<III3IBB',5,P,1,0,0,0,1,1)
        elif queue==2:
            for i in range(16):o.write(WANTED+0x34+28*i,'<III3IBB',1,100+i,1,0,0,0,0,0)
        o.call(0x4B4E80,P,this=A);out=[]
        for i in range(16):
            t,identity,time,x,y,z,reported,ignored=o.read(WANTED+0x34+28*i,'<III3IBB')
            out += [t,1 if identity==P else identity,time,x,y,z,reported,ignored]
        o.call(0x4AFE70,this=A)
        return out

def main():
    args=oracle_arguments(__doc__,seed=62);r=Runner(args.exe)
    with Fixture(args.fixture) as f:
        for values in product((0,1,2),(0,54,55),(-1,268,267)):f.emit('W',*values,*r.water(*values))
        for allocated,value in product((0,1),(bits(0.),bits(-0.),bits(1.),bits(1.0001),bits(float('inf')),0x7FC00001)):
            f.emit('F',allocated,value,*r.water_clone(allocated,value))
        for values in product((0,1),(0,1),(0,1),TIMES,(0,1,255)):f.emit('I',*values,*r.interior_clone(*values))
        for present,state,time,persistent in product((0,1),(0,54,55),(-0x80000000,-1,0,1,0x7FFFFFFF),(0,1)):
            f.emit('V',present,state,time,persistent,r.interior_valid(present,state,time,persistent))
        for present in (0,1):f.emit('L',present,*r.leader(present))
        for force in (0,1):f.emit('N',force,*r.initialize(force))
        for values in product(range(8),(0,1),(0,1)):f.emit('C',*values,*r.copy(*values))
        for values in product((0,1),(-1,0,1,2,6),(0,6,7),(0,1,2),(0,1)):f.emit('R',*values,*r.crime(*values))

if __name__=='__main__':main()
