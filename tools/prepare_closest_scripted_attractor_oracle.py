"""Eight closest-scripted-attractor targets, real manager capacity queries and UseEffect constructors.
Only task allocation/deletion are services. InterestingEvents.Add executes in inactive-camera
mode; its entry is observed and can update the parent's movement before it is read.
"""
import random
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
from exe_oracle import ExeOracle,Fixture,bits,oracle_arguments
T=ExeOracle.DATA
C,A,N,P,PAR,M,LIST,ATTR,USERS,VT,DELETE=[T+x for x in [0x1000,0x1100,0x2000,0x3000,0x4000,0x5000,0x6000,0x10000,0x30000,0x40000,0x41000]]
ACT,UL,FX=0xC3A1A0,0xC3A200,0xC3AB00
PTR={0:0,1:T,2:C,3:A,4:N,5:P,6:PAR};ID={v:k for k,v in PTR.items()}
FUN=[0x6346F0,0x634710,0x634720,0x634730,0x634740,0x634890,0x636F70,0x639530]
INPUTS=10+64*17


def state(o,p):
    parent,child,move=o.read(p+4,'<IIi')
    return [ID[parent],ID[child],move]


class World:
    def __init__(self,exe):
        self.o=o=ExeOracle(exe)
        o.service(0x61A5A0,self.allocate)
        o.service(DELETE,self.delete,pop=4)
        for address,fn in [(0x5EBB00,self.empty),(0x602590,self.interesting)]:
            o.uc.hook_add(UC_HOOK_CODE,fn,begin=address,end=address)

    def arg(self,n):
        return self.o.read(self.o.uc.reg_read(UC_X86_REG_ESP)+4+4*n,'<I')[0]

    def allocate(self,o,arg):
        self.trace.extend([1,arg(0)])
        if self.flags & 2:
            o.write(T+12,'<i',-123)
        self.allocated=not(self.flags & 1)
        return N if self.allocated else 0

    def delete(self,o,arg):
        self.trace.extend([2,ID[o.uc.reg_read(UC_X86_REG_ECX)],arg(0)])
        if self.flags & 16:
            o.write(T+8,'<I',A)

    def empty(self,uc,address,size,user):
        assert self.arg(1)==0
        self.trace.extend([3,(self.arg(0)-FX)//64])

    def interesting(self,uc,address,size,user):
        self.trace.extend([4,self.arg(0),ID[self.arg(1)]])
        if self.flags & 4:
            self.o.write(T+12,'<i',7)
        elif self.flags & 8:
            self.o.write(T+12,'<i',6)

    def run(self,inputs):
        o=self.o;it=iter(inputs)
        mode,self.flags,move,parent,child,model,typ,x,y,z=[next(it) for _ in range(10)]
        self.trace,self.allocated=[],False
        o.zero(T,0x50000);o.zero(ACT,64);o.zero(UL,64*36);o.zero(FX,64*64)
        o.zero(0xC0B058,0x400)
        o.write(T,'<IIIi',0x86E428,PTR[parent],PTR[child],move)
        o.write(P+0x22,'<h',model);o.write(P+0x598,'<i',typ);o.write(P+4,'<III',x,y,z)
        o.write(C,'<I',VT);o.write(A,'<I',VT);o.write(VT,'<I',DELETE)
        o.write(0xC09840,'<I',M);o.write(M+4,'<III',LIST,LIST+64*4,LIST+64*4)
        for i in range(64):
            active,use_list,*tail=[next(it) for _ in range(17)]
            models,pedtypes,point=tail[:4],tail[4:8],tail[8:11]
            valid,capacity,attracted,arrived=tail[11:]
            effect=FX+i*64;attr=ATTR+i*0x100;users=USERS+i*0x40
            o.write(ACT+i,'<B',active);o.write(UL+i*36,'<8IB',*[n & 0xFFFFFFFF for n in models+pedtypes],use_list)
            o.write(effect,'<III',*point);o.write(effect+12,'<B',3 if valid else 2);o.write(effect+0x34,'<B',1)
            o.write(LIST+i*4,'<I',attr);o.write(attr+4,'<II',effect,0)
            o.write(attr+16,'<III',users,users+attracted*4,users+32)
            o.write(attr+32,'<III',users+32,users+32+arrived*4,users+64)
            o.write(attr+0x3C,'<i',capacity)
        assert list(it)==[]
        args=[self.flags & 1] if mode==0 else [P] if mode in [3,4,5,7] else []
        result=o.call(FUN[mode],*args,this=T)
        result=0 if mode in [0,2] else result if mode==1 else (result-FX)//64+1 if mode==4 and result else ID[result]
        output=[result,*state(o,T),len(self.trace),*self.trace,int(self.allocated)]
        if self.allocated:
            if mode==6:
                output.extend(state(o,N))
            else:
                parent,child,effect,entity,attr,ped,move=o.read(N+4,'<7I')
                output.extend([ID[parent],ID[child],(effect-FX)//64,entity,attr,ped,move,o.read(N+32,'<B')[0]])
        return output


def main():
    args=oracle_arguments(__doc__,seed=328);r=random.Random(args.seed);world=World(args.exe)
    with Fixture(args.fixture) as f:
        for n in range(2048):
            model=r.choice([-32768,-2,-1,0,7,100,32767]);typ=r.choice([-1,0,4,6,31])
            inputs=[n%8,(n//8)%32,r.choice([-1,0,4,6,7,8]),r.choice([0,6]),r.choice([0,2,3]),model,typ,0,0,0]
            for i in range(64):
                active=0 if n%13==0 else r.choice([0,1,1,255])
                use_list=r.choice([0,1,255])
                models=[r.choice([-2,-1,model,r.randrange(200)]) for _ in range(4)]
                types=[r.choice([-1,typ,r.randrange(32)]) for _ in range(4)]
                point=[r.choice([0.,1.,-1.,2.,3.,1e-20,1e20]) for _ in range(3)]
                if n%17==0:
                    point=[float('nan'),0.,0.]
                inputs.extend([active,use_list,*models,*types,*map(bits,point),r.choice([0,1,1]),r.choice([-1,0,1,2,3]),r.randrange(3),r.randrange(3)])
            f.emit('C',*inputs,*world.run(inputs))
        # Equal tiny distances expose the native wide compare against a float-stored
        # previous minimum. Rounding that minimum upward can select a later tie.
        for n in range(64):
            inputs=[4 if n%2==0 else 7,0,6 if n%3 else 7,6,2,100,4,0,0,0]
            point=bits(1e-20)+n*997
            for i in range(64):
                inputs.extend([1,0,*([-1]*8),point,0,0,1,1,0,0])
            f.emit('C',*inputs,*world.run(inputs))



if __name__=='__main__':
    main()
