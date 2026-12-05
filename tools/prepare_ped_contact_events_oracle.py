"""Ped contact events: real event bodies, task lookup, threat/group queries,
references and math execute. Only event-pool allocation is a service. Synthetic
input tasks/events expose their fields through tiny vtables; original code is unchanged.
"""
from itertools import product
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments

A=ExeOracle.DATA
P,O,IP,IO,M,V,V2,REFS,POOL,VEC,TASKS,VT,OTHER_EVENT=(A+i*0x1000 for i in range(1,14))
GROUP=0xC09920
IDS={0:0,P:1,O:2,V:3,V2:4,V2+0x800:5}

class Runner:
    def __init__(self,exe):
        self.o=ExeOracle(exe)
        self.o.service(0x4B5570,lambda o,arg: POOL if self.allocated else 0)
        # Task interface: GetTaskType and GetSubTask read the synthetic input task.
        for off,code in [(0x100,'8b4120c3'),(0x110,'8b4124c3'),(0x120,'8b4104c3'),(0x130,'8b4108c3')]:
            self.o.uc.mem_write(ExeOracle.STOP+off,bytes.fromhex(code))
    def reset(self):
        o=self.o; o.zero(A,0x10000);o.write(0,'<I',0xFFFFFFFF)
        o.zero(0xC098E0,8);o.zero(GROUP,0x16A8)
        o.write(P+0x47C,'<I',IP);o.write(IP,'<I',P)
        o.write(O+0x47C,'<I',IO);o.write(IO,'<I',O)
        o.write(P+0x14,'<I',M);o.write(O+0x598,'<i',4)
        for i in range(32):o.write(REFS+i*8,'<II',REFS+(i+1)*8 if i<31 else 0,0)
        o.write(0xBA1768,'<I',REFS)
        o.write(VT+8,'<I',ExeOracle.STOP+0x110)
        o.write(VT+16,'<I',ExeOracle.STOP+0x100)
        o.write(VT+0x100+4,'<II',ExeOracle.STOP+0x120,ExeOracle.STOP+0x130)
        self.allocated=True;self.next_task=TASKS
    def task(self,t,target=0,avoid=False):
        p=self.next_task;self.next_task+=0x40
        self.o.write(p,'<I',VT);self.o.write(p+0x20,'<i',t)
        self.o.write(p+(12 if avoid else 16),'<I',self.pointer(target))
        return p
    def pointer(self,identity):return {0:0,1:P,2:O,3:V,4:V2,5:V2+0x800}[identity]
    def event_type(self,p):
        o=self.o;return o.call(o.read(o.read(p,'<I')[0]+4,'<I')[0],this=p)
    def contact_ctor(self,player,present,piece,move,other_move,xyz):
        o=self.o;o.write(VEC,'<6I',*xyz)
        o.call(0x5FED40 if player else 0x4AC990,piece,xyz[0],O if present else 0,VEC,VEC+12,move,other_move,this=A)
    def contact_snapshot(self):
        o=self.o
        return [self.event_type(A),o.read(A+4,'<i')[0],o.read(A+8,'<B')[0],o.read(A+12,'<H')[0],o.read(A+16,'<I')[0],IDS[o.read(A+20,'<I')[0]],*o.read(A+24,'<6I'),*o.read(A+48,'<hh')]
    def construct(self,player,present,piece,move,other_move,xyz):
        self.reset();self.contact_ctor(player,present,piece,move,other_move,xyz)
        out=self.contact_snapshot();self.o.call(0x4ACA70,this=A)
        assert self.o.read(O+0x24,'<I')[0]==0
        return out
    def affects(self,flags,counter,threat,group,move,partners,active,avoid,kill,target,fight,xyz):
        self.reset();o=self.o
        normal=xyz[:3];forward=xyz[3:]
        self.contact_ctor(0,not(flags&4),1,move,4,[*normal,0,0,0])
        o.write(P+0x530,'<i',54 if flags&1 else 0)
        o.write(P+0xFC,'<I',V if flags&2 else 0)
        o.write(P+0x46C,'<I',0x100 if flags&8 else 0)
        o.write(O+0x46C,'<I',0x100 if flags&16 else 0)
        o.write(IO+0x274,'<i',counter)
        if threat:o.write(P+0x4E0+(3 if threat==1 else 4)*4,'<I',16)
        if group:
            o.write(0xC098E0,'<B',1)
            o.write(GROUP+8+(0x20 if group==2 else 4),'<I',O)
        o.write(M+16,'<3I',*forward)
        for intel,shift in ((IP,0),(IO,2)):
            for i,t in enumerate((1202,1203)):
                if partners&(1<<(shift+i)):o.write(intel+4+0x14+4*i,'<I',self.task(t))
        if active!=-1:o.write(IP+4,'<I',self.task(active,avoid,True))
        if kill:o.write(IP+4+0x14+8,'<I',self.task(1000,target))
        if fight:o.write(IP+4+0x14+12,'<I',self.task(1019))
        out=o.call(0x4ACB10,P,this=A)&255
        o.call(0x4ACA70,this=A)
        return out
    def priority(self,t,p):
        self.reset();o=self.o
        self.contact_ctor(0,False,0,4,4,[0]*6)
        o.write(OTHER_EVENT,'<Iii',VT+0x100,t,p)
        return o.call(0x4ACAD0,OTHER_EVENT,this=A)&255
    def pass_object(self,target,passer,ped,state,time,persistent):
        self.reset();o=self.o
        o.call(0x65DC70,O if target else 0,passer,this=A)
        out=[o.read(A+4,'<i')[0],o.read(A+8,'<B')[0],IDS[o.read(A+12,'<I')[0]],o.read(A+16,'<B')[0]]
        o.write(A+4,'<i',time);o.write(A+8,'<B',persistent);o.write(P+0x530,'<i',state)
        out+=[o.call(0x4B1700,P if ped else 0,this=A)&255]
        o.call(0x65DCF0,this=A)
        return out
    def entered_snapshot(self,p):
        o=self.o
        return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],o.read(p+12,'<B')[0],*o.read(p+14,'<hh'),IDS[o.read(p+20,'<I')[0]],IDS[o.read(p+24,'<I')[0]],o.read(p+28,'<i')[0]]
    def entered(self,entrant,vehicle,state,in_vehicle,current):
        self.reset();o=self.o;o.call(0x4AEAC0,O,V,1,this=A)
        if not entrant:o.call(0x571A00,A+20,this=O);o.write(A+20,'<I',0)
        if not vehicle:o.call(0x571A00,A+24,this=V);o.write(A+24,'<I',0)
        o.write(P+0x530,'<i',state);o.write(P+0x46C,'<I',in_vehicle<<8)
        o.write(P+0x58C,'<I',(0,V,V2)[current])
        out=[o.call(0x4AEB40,this=A),o.call(0x4AEB50,this=A),IDS[o.call(0x4AEB60,this=A)],o.call_float(0x4AEB70,this=A),o.call(0x4AEC00,P,this=A)&255]
        o.call(0x4AEB90,this=A)
        return out
    def clone_entered(self,allocated,door):
        self.reset();o=self.o;o.call(0x4AEAC0,O,V,door,this=A)
        o.write(A+4,'<i',1234);o.write(A+8,'<B',1);o.write(A+12,'<B',0);o.write(A+14,'<hh',777,999)
        self.allocated=allocated;p=o.call(0x4B7170,this=A)
        out=[int(p!=0)]
        if p:out+=self.entered_snapshot(p);o.call(0x4AEB90,this=p)
        out+=self.entered_snapshot(A);o.call(0x4AEB90,this=A)
        assert o.read(O+0x24,'<I')[0]==0 and o.read(V+0x24,'<I')[0]==0
        return out

def main():
    args=oracle_arguments(__doc__,seed=232);r=Runner(args.exe);rng=random.Random(args.seed)
    with Fixture(args.fixture) as f:
        for i,move in enumerate((-65537,-32769,-32768,-1,0,32767,32768,65536)):
            xyz=[bits(v) for v in (i+0.125,-i-0.25,-0.,12.5,-4.,0.)]
            for player,present in product((0,1),(0,1)):
                values=(player,present,(i*9973)&0xFFFF,move,-move-1)
                f.emit('C',*values,*xyz,*r.construct(*values,xyz))
        for values in product((0,1),(0,1,255),((0,0),(1,0),(1,54),(1,55)),(-0x80000000,-1,0,1,0x7FFFFFFF),(0,1)):
            target,passer,ped,time,persistent=values;inputs=(target,passer,*ped,time,persistent)
            f.emit('P',*inputs,*r.pass_object(*inputs))
        for values in product((0,1),(0,1),(0,54,55),(0,1),(0,1,2)):
            f.emit('E',*values,*r.entered(*values))
        for allocated,door in product((0,1),(-0x80000000,-1,0,1,4,0x7FFFFFFF)):
            f.emit('K',allocated,door,*r.clone_entered(allocated,door))
        for t,p in product((1,2,3,9,13,17,42,93,999),(-1,59,60,61,100)):
            f.emit('T',t,p,r.priority(t,p))
        baseline=[0,0,0,0,4,0,-1,0,0,0,0]
        vectors=[bits(v) for v in (0.,-1.,0.,0.,1.,0.)]
        cases=[]
        for flags,counter in product(range(32),(29,30,31)):
            a=baseline.copy();a[0]=flags;a[1]=counter;cases.append((a,vectors))
        for move,group,threat in product((-32768,-1,0,3,4,5,32767),(0,1,2),(0,1,2)):
            a=baseline.copy();a[4]=move;a[3]=group;a[2]=threat;cases.append((a,vectors))
        for partner in range(16):
            a=baseline.copy();a[5]=partner;cases.append((a,vectors))
        for active,target in product((-1,917,444),(0,2,5)):
            a=baseline.copy();a[6]=active;a[7]=target;cases.append((a,vectors))
        for kill,target,fight in product((0,1),(0,2,5),(0,1)):
            a=baseline.copy();a[8:11]=[kill,target,fight];cases.append((a,vectors))
        for y in (-0.50000006,-0.5,-0.49999997,0.,float('nan'),float('inf')):
            cases.append((baseline,[bits(v) for v in (0.,y,0.,0.,1.,0.)]))
        cases.append((baseline,[bits(v) for v in (-0.5,16777216.,-16777216.,1.,1.,1.)]))
        for _ in range(24):cases.append((baseline,[bits(rng.uniform(-2.,2.)) for _ in range(6)]))
        for values,xyz in cases:f.emit('A',*values,*xyz,r.affects(*values,xyz))

if __name__=='__main__':main()
