"""CTaskComplexHitPedWithCar: native task + real ped/entity hit-side geometry.

Only allocation, references and virtual child dispatch are host services. All target entry points,
child constructors, collision-model lookup and geometry execute. No assets or executable tables.
"""
from exe_oracle import ExeOracle,Fixture,bits,oracle_arguments,s32
from prepare_ped_avoidance_oracle import rotation
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
import random,math

TASK,COPY,SUB,CHILD,PED,VEH,PM,VM,MODEL,COL,OUT,VT=0x2000000,0x2000100,0x2001000,0x2002000,0x2003000,0x2004000,0x2005000,0x2006000,0x2007000,0x2007100,0x2008000,0x2009000
TYPE,DELETE=0x200A000,0x200A010
N=46

class Oracle(ExeOracle):
    def __init__(self,exe):
        super().__init__(exe)
        for a,m,p in [(0x61A5A0,self.allocate,0),(0x571B70,self.register,4),(0x571A00,self.cleanup,4),
                      (TYPE,self.child_type,0),(DELETE,self.delete,4)]:self.service(a,m,p)
        for a in [0x653C10,0x653EA0,0x6532D0,0x6786C0,0x652EE0,0x463540]:
            self.uc.hook_add(UC_HOOK_CODE,self.observe,begin=a,end=a)
    def this(self):return self.uc.reg_read(UC_X86_REG_ECX)
    def log(self,*v):self.trace.extend(v)
    def handle(self,p):return {0:-1,SUB:50,CHILD:60,VEH:77}[p]
    def allocate(self,o,arg):
        kind=505 if self.tag=='K' else {16:506,20:507,28:502,24:208,32:414,8:200}[arg(0)]
        if self.tag=='K':assert arg(0)==40
        self.log(1,kind)
        if kind==208 and self.v[13]:self.write(TASK+0x14,'<i',(self.read(TASK+0x14,'<i')[0]+1)&3)
        return (COPY if self.tag=='K' else CHILD) if self.v[14] else 0
    def register(self,o,arg):
        if arg(0) in [TASK+0xC,COPY+0xC]:
            self.log(2,self.handle(self.this()))
            if self.v[15]:self.write(arg(0),'<I',0)
    def cleanup(self,o,arg):
        if arg(0)==TASK+0xC:self.log(3,self.handle(self.this()))
    def child_type(self,o,arg):self.log(5,50);return self.v[1]
    def delete(self,o,arg):assert arg(0)==1;self.log(6,50)
    def observe(self,uc,addr,size,data):
        sp=uc.reg_read(UC_X86_REG_ESP);arg=lambda i:self.read(sp+4+4*i,'<I')[0]
        if addr in [0x653C10,0x653EA0]:q=[506 if addr==0x653C10 else 507,self.handle(arg(0)),arg(1),0,0,0,0,0,0]
        elif addr==0x6532D0:q=[502,self.handle(arg(0)),0,*self.read(arg(1),'<3I'),0,0,0]
        elif addr==0x6786C0:q=[208,-1,0,0,0,0,s32(arg(0)),s32(arg(1)),s32(arg(2))]
        else:q=[414 if addr==0x652EE0 else 200,-1,0,0,0,0,0,0,0]
        self.created=q;self.log(4,*q)
    def setup(self,tag,v):
        self.tag,self.v,self.trace,self.created=tag,v,[],[-1]*9
        self.zero(TASK,0x10000);self.write(0,'<I',0xFFFFFFFF)
        self.write(TASK,'<I',0x86F294);self.write(TASK+8,'<II',SUB if v[0] else 0,VEH if v[2] else 0)
        self.write(TASK+0x10,'<Iii3I',v[3],v[4],v[5],*v[6:9])
        self.write(SUB,'<I',VT);self.write(VT+0x10,'<I',TYPE);self.write(VT,'<I',DELETE)
        self.write(SUB+0x10,'<B',v[12])
        self.write(PED+0x14,'<I',PM);self.write(PED+0x598,'<i',v[9]);self.write(PED+0xE8,'<I',v[10])
        self.write(PM,'<3I',*v[19:22]);self.write(PM+0x10,'<3I',*v[22:25]);self.write(PM+0x20,'<3I',0,0,bits(1.));self.write(PM+0x30,'<3I',*v[16:19])
        self.write(VEH+0x14,'<I',VM);self.write(VEH+0x22,'<h',400);self.write(VEH+0x36,'<B',2)
        self.write(VM,'<3I',*v[28:31]);self.write(VM+0x10,'<3I',*v[31:34]);self.write(VM+0x20,'<3I',*v[34:37]);self.write(VM+0x30,'<3I',*v[25:28])
        self.write(VEH+0x44,'<3I',*v[37:40])
        self.write(0xA9B0C8+400*4,'<I',MODEL);self.write(MODEL+0x14,'<I',COL)
        self.write(COL,'<6I',*v[40:46]);self.write(COL+0x24,'<I',bits(20.));self.write(0x8D22B0,'<I',bits(.35))
    def state(self,p):
        return [self.handle(self.read(p+8,'<I')[0]),self.handle(self.read(p+0xC,'<I')[0]),
                *self.read(p+0x10,'<Iii3I')]
    def run_case(self,tag,v):
        self.setup(tag,v);result=0;snapshot=[];direction=[]
        if tag=='C':self.call(0x6539A0,VEH if v[2] else 0,v[3],this=TASK)
        elif tag=='D':self.call(0x653A30,this=TASK)
        elif tag=='P':result=self.handle(self.call(0x653A90,PED,this=TASK))
        elif tag=='H':result=self.call(0x653AE0,PED,this=TASK)&255
        elif tag=='L':result=self.call(0x653AA0,PED,this=TASK)&255
        elif tag=='E':
            self.call(0x653B40,OUT,PED,VEH);direction=list(self.read(OUT,'<3I'))
        elif tag=='K':
            p=self.call(0x6559B0,this=TASK);result=int(p!=0);snapshot=self.state(p) if p else [-777]*8
        elif tag=='Q':result=self.handle(self.call(0x6560E0,v[11],this=TASK))
        elif tag=='F':result=self.handle(self.call(0x656300,PED,this=TASK))
        elif tag=='N':result=self.handle(self.call(0x657AF0,PED,this=TASK))
        else:raise ValueError(tag)
        return [result,self.call(0x653A20,this=TASK),*self.state(TASK),*snapshot,*direction,*self.created,len(self.trace),*self.trace]


def cases(seed):
    rng=random.Random(seed)
    impulses=[bits(x) for x in [-1.,-0.,0.,3.,6.,10.,12.,20.,100.]]+[bits(x)+d for x in [3.,6.,10.,12.,20.]for d in [-1,1]]+[0x7F800000,0xFF800000,0x7FC12345]
    for tag,n in [('C',512),('D',512),('P',256),('H',2048),('L',1024),('E',1024),('K',512),('Q',2048),('F',2048),('N',1024)]:
        for i in range(n):
            v=[0]*N;v[0]=rng.randrange(2);v[1]=rng.choice([200,208,414,502,506,507,0,-1])
            v[2]=rng.randrange(2);v[3]=rng.choice(impulses);v[4]=rng.randrange(4)
            v[5]=rng.choice([-0x80000000,-1,0,1000,0x7FFFFFFF]);v[6:9]=[bits(rng.uniform(-1,1)) for _ in range(3)]
            v[9]=rng.choice([0,1,2,4,7,-0x80000000,0x7FFFFFFF]);v[10]=rng.choice([bits(-.8)-1,bits(-.8),bits(-.8)+1,bits(-1.),bits(0.),0x7FC12345])
            v[11]=rng.choice([200,208,414,502,506,507,0x516,0,-1]);v[12:16]=[rng.randrange(2) for _ in range(4)]
            v[16:19]=[bits(rng.uniform(-10,10)) for _ in range(3)]
            yaw=rng.choice([0.,math.pi/2,math.pi,-math.pi/2,rng.uniform(-math.pi,math.pi)])
            right,forward,up=rotation(yaw,0.,0.);v[19:25]=[bits(x) for x in [*right,*forward]]
            v[25:28]=[bits(rng.uniform(-5,5)) for _ in range(3)]
            yaw=rng.choice([0.,math.pi/2,math.pi,-math.pi/2,rng.uniform(-math.pi,math.pi)])
            right,forward,up=rotation(yaw,rng.uniform(-.3,.3),rng.uniform(-.3,.3));v[28:37]=[bits(x) for x in [*right,*forward,*up]]
            v[37:40]=[bits(rng.choice([0.,-1.,1.,rng.uniform(-2,2)])) for _ in range(3)]
            v[40:46]=[bits(x) for x in [-1.2,-2.5,-.5,1.2,2.5,1.5]]
            # Four cardinal approaches and stationary vehicles supplement random geometry.
            if i%4==0:v[16:19]=[bits(x) for x in [rng.choice([-8.,8.]),0.,0.]];v[25:28]=[bits(0.)]*3
            if tag in ['F','N']:v[0]=1
            if tag=='F':v[2]=1
            yield tag,v


def main():
    args=oracle_arguments(__doc__,seed=312);o=Oracle(args.exe)
    with Fixture(args.fixture) as f:
        f.comment('Synthetic vehicle/model geometry and task states; x87 PC=24; all target functions execute.')
        for tag,v in cases(args.seed):f.emit(tag,*v,*o.run_case(tag,v))
if __name__=='__main__':main()
