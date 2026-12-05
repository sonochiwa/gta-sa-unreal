"""HitResponse factories and fresh water/jump clones against gta_sa.exe 1.0 US.
All entries, actual child constructors, SetSubTask and destructors execute; only task
allocation/free are services. No child ProcessPed, animation playback or scheduler is run.
"""
from exe_oracle import ExeOracle, Fixture, oracle_arguments

A=ExeOracle.DATA
NEW=A+0x1000

class Runner:
    def __init__(self,exe):
        self.o=ExeOracle(exe)
        self.next=NEW
        self.freed=[]
        self.o.service(0x61A5A0,self.allocate)
        self.o.service(0x61A5B0,self.free)
    def allocate(self,o,arg):
        result=self.next;self.next+=0x100
        o.zero(result,0x100)
        return result
    def free(self,o,arg):self.freed.append(arg(0))
    def reset(self):
        self.o.zero(A,0x10000);self.o.write(0,'<I',0xFFFFFFFF)
        self.next=NEW;self.freed=[]
    def root(self,t):
        o=self.o;vt=o.read(t,'<I')[0]
        return [o.call(o.read(vt+16,'<I')[0],this=t),int(o.read(t+4,'<I')[0]!=0),int(o.read(t+8,'<I')[0]!=0)]
    def child(self,t):
        o=self.o
        if not t:return [0]
        return [1,*self.root(t),*o.read(t+16,'<iiI'),o.read(t+12,'<B')[0]&7,int(o.read(t+8,'<I')[0]!=0)]
    def hit(self,side):
        o=self.o;self.reset()
        o.call(0x631D70,side,this=A)
        out=self.root(A)+[o.read(A+12,'<i')[0]]
        child=o.call(0x638040,0,this=A)
        out+=self.child(child)
        if child:o.call(0x61A430,child,this=A)
        out+=[int(o.call(0x631DC0,0,this=A)==child),int(o.call(0x631DB0,0,this=A)==0)]
        o.write(A+4,'<I',A+0xF000)
        clone=o.call(0x6365E0,this=A)
        out+=self.root(clone)+[o.read(clone+12,'<i')[0]]
        o.call(0x631DA0,this=clone)
        o.call(0x631DA0,this=A)
        assert self.freed==([child] if child else [])
        return out
    def clone(self,kind,force,launch):
        o=self.o;self.reset()
        if kind==0:o.call(0x6350D0,this=A)
        else:o.call(0x67A030,force,this=A);o.write(A+16,'<B',launch)
        out=self.root(A)
        # Install an actual RunAnim, then prove Clone does not inherit it or the parent.
        child=self.allocate(o,lambda i:32)
        o.call(0x61A8B0,0,10,0x40800000,0,this=child)
        o.call(0x61A430,child,this=A)
        o.write(A+4,'<I',A+0xF000)
        if kind==0:out+=[int(o.call(0x635420,0,this=A)==child)]
        copy=o.call(0x6370B0 if kind==0 else 0x67C5A0,this=A)
        out+=self.root(copy)
        if kind:out+=[o.read(copy+12,'<i')[0],o.read(copy+16,'<B')[0]]
        o.call(0x635100 if kind==0 else 0x61A3D0,this=copy)
        o.call(0x635100 if kind==0 else 0x61A3D0,this=A)
        assert self.freed==[child]
        return out

def main():
    args=oracle_arguments(__doc__,seed=12);r=Runner(args.exe)
    with Fixture(args.fixture) as f:
        for side in [-0x80000000,-1,0,1,2,3,4,0x7FFFFFFF]:
            f.emit('H',side,*r.hit(side))
        for kind in (0,1):
            for force in ((0,) if kind == 0 else (-0x80000000,-1,0,1,2,0x7FFFFFFF)):
                for launch in ((0,) if kind == 0 else (0,1)):f.emit('C',kind,force,launch,*r.clone(kind,force,launch))
if __name__=='__main__':main()
