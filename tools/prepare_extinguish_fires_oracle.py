"""CTaskComplexExtinguishFires + native FindNearestFire and Extinguish; synthetic states only.

All target entry points and child constructors/SetTarget run natively. Host boundaries are
allocation, references, virtual child dispatch and FX. No scene/gameplay selector is substituted.
"""
from exe_oracle import ExeOracle,Fixture,bits,oracle_arguments,s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
import random,math

TASK,COPY,SUB,CHILD,PED,MATRIX,VT=0x2000000,0x2000100,0x2001000,0x2002000,0x2003000,0x2004000,0x2005000
TYPE,ABORT,DELETE=0x2006000,0x2006010,0x2006020
ENT,FX,FIRES=0x2010000,0x2030000,0xB71F80
N=55

class Oracle(ExeOracle):
    def __init__(self,exe):
        super().__init__(exe)
        for a,m,p in [(0x61A5A0,self.allocate,0),(0x571B70,self.ref,4),(0x571A00,self.ref,4),
            (TYPE,self.child_type,0),(ABORT,self.abort,12),(DELETE,self.delete,4),(0x4AA3F0,self.fxkill,0)]:
            self.service(a,m,p)
        for a in [0x668120,0x62F310,0x61F3F0,0x46FE60]:self.uc.hook_add(UC_HOOK_CODE,self.observe,begin=a,end=a)
    def this(self):return self.uc.reg_read(UC_X86_REG_ECX)
    def log(self,*v):self.trace.extend(v)
    def fireptr(self,i):return 0 if i<0 else FIRES+40*i
    def fireid(self,p):return -1 if p==0 else (p-FIRES)//40
    def entityid(self,p):return -1 if p==0 else 100+(p-ENT)//0x800
    def handle(self,p):return {0:-1,SUB:50,CHILD:60}[p]
    def allocate(self,o,arg):
        kind=604 if self.tag=='K' else {40:903,32:203,60:1020}[arg(0)]
        if self.tag=='K':assert arg(0)==16
        self.log(1,kind)
        return (COPY if self.tag=='K' else CHILD) if self.v[8] else 0
    def ref(self,o,arg):pass
    def child_type(self,o,arg):self.log(5,50);return self.v[1]
    def abort(self,o,arg):
        assert self.this()==SUB and [arg(i) for i in range(3)]==[PED,1,0]
        self.log(6,50,self.fireid(self.read(TASK+0xC,'<I')[0]));return self.v[7]
    def delete(self,o,arg):assert arg(0)==1;self.log(2,50)
    def fxkill(self,o,arg):self.log(7,(self.this()-FX)//16)
    def observe(self,uc,addr,size,data):
        sp=uc.reg_read(UC_X86_REG_ESP);arg=lambda i:self.read(sp+4+4*i,'<I')[0]
        if addr==0x46FE60:
            self.log(4,50,*self.read(arg(0),'<3I'),arg(1),arg(2),arg(3));return
        q=[0]*14
        if addr==0x668120:q=[903,*self.read(arg(1),'<3I'),s32(arg(0)),arg(2),arg(3),0,0,0,0,0,arg(4),arg(5)]
        elif addr==0x62F310:q=[203,0,0,0,0,0,0,s32(arg(0)),arg(3),0,0,0,arg(1),arg(2)]
        elif addr==0x61F3F0:
            assert arg(0)==0 and arg(2)==0
            q=[1020,*self.read(arg(1),'<3I'),0,0,0,0,0,arg(3)&255,arg(4)&65535,s32(arg(5)),0,0]
        self.created=q;self.log(3,*q)
    def setup(self,tag,v):
        self.tag,self.v,self.trace,self.created=tag,v,[],[-1]*14
        self.zero(TASK,0x8000);self.zero(ENT,60*0x800);self.zero(FIRES,2400)
        self.write(0,'<I',0xFFFFFFFF)
        self.write(TASK,'<I',0x870DD0);self.write(TASK+8,'<II',SUB if v[0] else 0,self.fireptr(v[2]))
        self.write(SUB,'<I',VT);self.write(VT,'<I',DELETE);self.write(VT+0x10,'<I',TYPE);self.write(VT+0x18,'<I',ABORT)
        self.position=MATRIX+0x30 if v[12] else PED+4
        self.write(PED+0x14,'<I',MATRIX if v[12] else 0);self.write(self.position,'<3I',*v[3:6])
        self.write(PED+0x718,'<b',0);self.write(PED+0x5A0,'<i',v[6])
        self.write(0x86FC88,'<I',v[9])
        for j in range(6):
            slot,flags,typ,x,y,z,fx=v[13+j*7:20+j*7];p=self.fireptr(slot);e=ENT+slot*0x800
            self.write(p,'<B',flags);self.write(p+4,'<3I',x,y,z)
            self.write(p+0x10,'<I',e if typ else 0);self.write(p+0x18,'<I',123456)
            self.write(p+0x24,'<I',FX+slot*16 if fx else 0)
            self.write(e+0x36,'<B',typ)
            offset=0x730 if typ&7==3 else 0x490 if typ&7==2 else 0x164
            self.write(e+offset,'<I',p)
    def run_case(self,tag,v):
        self.setup(tag,v);result=0;snapshot=[]
        if tag=='C':self.call(0x6975C0,this=TASK)
        elif tag=='D':self.call(0x6975F0,this=TASK)
        elif tag=='K':
            p=self.call(0x6977B0,this=TASK);result=int(p!=0)
            snapshot=[self.handle(self.read(p+8,'<I')[0]),self.fireid(self.read(p+0xC,'<I')[0])] if p else [-777]*2
        elif tag=='G':result=self.fireid(self.call(0x538F40,self.position,v[10],v[11],this=FIRES))
        elif tag=='R':result=self.fireid(self.call(0x697600,PED,this=TASK))
        elif tag in ['F','N','P']:
            result=self.handle(self.call({'F':0x698290,'N':0x698110,'P':0x698330}[tag],PED,this=TASK))
        else:raise ValueError(tag)
        state=[]
        for j in range(6):
            slot,flags,typ,*_=v[13+j*7:20+j*7];p=self.fireptr(slot);e=ENT+slot*0x800
            offset=0x730 if typ&7==3 else 0x490 if typ&7==2 else 0x164
            state.extend([self.read(p,'<B')[0],self.entityid(self.read(p+0x10,'<I')[0]),
                self.read(p+0x18,'<I')[0],int(self.read(p+0x24,'<I')[0]!=0),
                self.fireid(self.read(e+offset,'<I')[0]) if typ else -1])
        return [result,self.call(0x6975E0,this=TASK),self.handle(self.read(TASK+8,'<I')[0]),
                self.fireid(self.read(TASK+0xC,'<I')[0]),*snapshot,*state,*self.created,len(self.trace),*self.trace]


def cases(seed):
    rng=random.Random(seed)
    for tag,n in [('C',256),('D',256),('K',256),('G',512),('R',1024),('F',1024),('N',2048),('P',2048)]:
        for i in range(n):
            v=[0]*N;slots=rng.sample(range(60),6)
            v[0]=rng.randrange(2);v[1]=rng.choice([903,203,1020,-1,0,904])
            v[2]=rng.choice([-1,*slots]);v[3:6]=[bits(0.)]*3
            v[6]=rng.choice([-1,0,41,42,43,0x7FFFFFFF]);v[7:9]=[rng.randrange(2),rng.randrange(2)]
            v[9]=bits(rng.choice([0.,.5,2.,4.,100.]));v[10:13]=[rng.randrange(2) for _ in range(3)]
            for j,slot in enumerate(slots):
                pos=[bits(rng.choice([-30.,-20.,-3.,0.,1.,3.,20.,30.,rng.uniform(-20,20)])) for _ in range(3)]
                v[13+j*7:20+j*7]=[slot,rng.randrange(256),rng.choice([0,0,2,3,4,0x83,0xFA]),*pos,rng.randrange(2)]
            if tag in ['N','P']:v[0]=1
            if tag=='N':v[2]=-2 if i%2 else rng.choice(slots)
            if tag in ['G','R','F'] and i%4==0:
                for j in range(6):v[14+j*7]=0
                v[14],v[15],v[16:19]=1,0,[bits(0.),bits(0.),bits(1000.)]
                v[21],v[22],v[23:26]=1,0,[bits(10.),bits(0.),bits(0.)]
            if tag=='R' and i%4==1:
                for j in range(6):v[14+j*7]=0
                x=rng.uniform(0.,14.);y=rng.uniform(0.,14.);z=math.sqrt(max(0.,400.-x*x-y*y))
                v[14],v[15]=1,0;v[16:19]=[bits(x),bits(y),bits(z)+rng.choice([-1,0,1])]
            if tag=='G' and i%4==3:
                for j in range(6):v[14+j*7]=0
                for j in range(2):v[14+j*7:19+j*7]=[1,0,bits(0.),bits(0.),bits(0.)]
            if tag=='R' and i%4==2:
                for j in range(6):v[14+j*7]=0
                v[14],v[15]=1,0
                v[16:19]=[bits(0.),bits(0.),0x7FC12345] if i%8==2 else [0x7FC12345,bits(0.),bits(0.)]
            yield tag,v


def main():
    args=oracle_arguments(__doc__,seed=301);o=Oracle(args.exe)
    with Fixture(args.fixture) as f:
        f.comment('Synthetic fire pool and task states; x87 PC=24; all selectors and fire logic are native.')
        for tag,v in cases(args.seed):
            if v[2]==-2:
                o.setup(tag,v);p=o.call(0x697600,PED,this=TASK)
                v[2]=o.fireid(p) if p else v[13] # Valid phase target; avoid native null dereference in Next.
            f.emit(tag,*v,*o.run_case(tag,v))
if __name__=='__main__':main()
