"""CTaskComplexGoToPointAndStandStill: native parent, children, vector math and move-state selection.

Only allocation, references and virtual child dispatch are host services. Constructor arguments
are observed without replacing constructors. Synthetic states only, including prior pool-cell fields.
"""
from exe_oracle import ExeOracle,Fixture,bits,oracle_arguments,s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
import random

TASK,COPY,SUB,CHILD,PED,MATRIX,VT,POINT,VEH=0x2000000,0x2000100,0x2001000,0x2002000,0x2003000,0x2004000,0x2005000,0x2007000,0x2008000
TYPE,ABORT=0x2006000,0x2006010
N=39

class Oracle(ExeOracle):
    def __init__(self,exe):
        super().__init__(exe)
        for a,m,p in [(0x61A5A0,self.allocate,0),(0x571B70,self.ref,4),(0x571A00,self.ref,4),
                      (TYPE,self.child_type,0),(ABORT,self.abort,12)]:self.service(a,m,p)
        for a in [0x667CD0,0x62F310,0x48E750,0x63B8C0]:self.uc.hook_add(UC_HOOK_CODE,self.observe,begin=a,end=a)
    def this(self):return self.uc.reg_read(UC_X86_REG_ECX)
    def log(self,*v):self.trace.extend(v)
    def handle(self,p):return {0:-1,SUB:50,CHILD:60,VEH:77}[p]
    def allocate(self,o,arg):
        kind=903 if self.tag=='K' else {48:900,32:203,24:202,52:704}[arg(0)]
        if self.tag=='K':assert arg(0)==40
        self.log(1,kind,self.read(TASK+0x24,'<B')[0])
        return (COPY if self.tag=='K' else CHILD) if self.v[28] else 0
    def ref(self,o,arg):pass
    def child_type(self,o,arg):self.log(2,50);return self.v[1]
    def abort(self,o,arg):
        assert self.this()==SUB and [arg(i) for i in range(3)]==[PED,1,0]
        self.log(4,50,self.read(TASK+0x24,'<B')[0]);return self.v[27]
    def observe(self,uc,addr,size,data):
        sp=uc.reg_read(UC_X86_REG_ESP);arg=lambda i:self.read(sp+4+4*i,'<I')[0]
        if addr==0x667CD0:q=[900,s32(arg(0)),*self.read(arg(1),'<3I'),arg(2),0,0,arg(3)&255,arg(4)&255,-1]
        elif addr==0x62F310:q=[203,0,0,0,0,0,s32(arg(0)),arg(3),arg(1)&255,arg(2)&255,-1]
        elif addr==0x48E750:q=[202,0,0,0,0,0,s32(arg(0)),0,0,0,-1]
        else:
            assert [arg(i) for i in range(1,5)]==[0,0,1,0]
            q=[704,0,0,0,0,0,0,0,arg(3),arg(4),self.handle(arg(0))]
        self.created=q;self.log(3,*q)
    def setup(self,tag,v):
        self.tag,self.v,self.trace,self.created=tag,v,[],[-1]*11
        self.zero(TASK,0x10000);self.write(0,'<I',0xFFFFFFFF)
        self.write(TASK,'<I',0x86FDA8);self.write(TASK+8,'<Ii',SUB if v[0] else 0,v[2])
        self.write(TASK+0x10,'<5I',*v[3:8]);self.write(TASK+0x24,'<B',v[8])
        self.write(SUB,'<I',VT);self.write(VT+0x10,'<I',TYPE);self.write(VT+0x18,'<I',ABORT)
        self.write(SUB+8,'<i',v[29]);self.write(SUB+0xC,'<4I',*v[30:34]);self.write(SUB+0x20,'<B',v[34])
        self.write(POINT,'<3I',*v[9:12])
        self.write(PED+0x14,'<I',MATRIX if v[38] else 0)
        self.write(MATRIX+0x10,'<3I',*v[20:23])
        self.write(MATRIX+0x30 if v[38] else PED+4,'<3I',*v[17:20])
        self.write(PED+0x4DC,'<I',v[23]);self.write(0xB7CB5C,'<I',v[24])
        self.write(PED+0x46C,'<I',v[25]<<8);self.write(PED+0x58C,'<I',VEH if v[26] else 0)
    def state(self,p):return [self.handle(self.read(p+8,'<I')[0]),self.read(p+0xC,'<i')[0],*self.read(p+0x10,'<5I'),self.read(p+0x24,'<B')[0]]
    def goto(self,p):return [self.read(p+8,'<i')[0],*self.read(p+0xC,'<4I'),self.read(p+0x20,'<B')[0]]
    def run_case(self,tag,v):
        self.setup(tag,v);result=0;snapshot=[]
        if tag=='C':self.call(0x668120,v[2],POINT,v[12],v[13],v[14],v[15],this=TASK)
        elif tag=='T':self.call(0x46FE60,POINT,v[12],v[13],v[16],this=TASK)
        elif tag=='K':
            p=self.call(0x66CEA0,this=TASK);result=int(p!=0);snapshot=self.state(p) if p else [-777]*8
        elif tag=='Q':result=self.handle(self.call(0x6682D0,v[35],PED,this=TASK))
        elif tag=='F':result=self.handle(self.call(0x66DC40,PED,this=TASK))
        elif tag=='N':result=self.handle(self.call(0x66DBA0,PED,this=TASK))
        elif tag=='P':result=self.handle(self.call(0x668570,PED,this=TASK))
        elif tag=='M':self.call(0x668250,SUB,PED,v[36],v[37],this=TASK)
        else:raise ValueError(tag)
        new=self.goto(CHILD) if self.created[0]==900 else [-777]*6
        return [result,self.call(0x668230,this=TASK),*self.state(TASK),*snapshot,*self.goto(SUB),*new,
                *self.created,len(self.trace),*self.trace]


def cases(seed):
    rng=random.Random(seed)
    finite=[bits(x) for x in [-100.,-1.,-0.,0.,.005,.01,.02,.5,1.,2.,4.,5.,10.,20.,100.,1e8]]
    scalars=finite+[bits(.01)-1,bits(.01)+1]
    for tag,n in [('C',1024),('T',1024),('K',512),('Q',2048),('F',512),('N',1024),('P',2048),('M',1024)]:
        for i in range(n):
            v=[0]*N;v[0]=rng.randrange(2);v[1]=rng.choice([900,900,203,202,704,-1,0])
            v[2]=rng.choice([-0x80000000,-1,0,1,4,5,6,7,8,0x7FFFFFFF])
            v[3:8]=[rng.choice(finite) for _ in range(5)];v[8]=rng.randrange(256)
            v[9:14]=[rng.choice(finite) for _ in range(5)]
            v[14:17]=[rng.choice([0,1,2,3,128,255]) for _ in range(3)]
            v[17:20]=[rng.choice(finite[:-1]) for _ in range(3)]
            v[20:23]=[rng.choice([bits(-1.),bits(0.),bits(1.),bits(.5)]) for _ in range(3)]
            v[23]=rng.choice(scalars);v[24]=rng.choice([bits(0.),bits(.5),bits(1.),bits(3.)])
            v[25:29]=[rng.randrange(2) for _ in range(4)]
            v[29]=rng.choice([4,6,7]);v[30:34]=[rng.choice(finite) for _ in range(4)];v[34]=rng.randrange(256)
            v[35]=rng.choice([900,203,202,704,0x516,0,-1]);v[36:38]=[rng.choice(finite),rng.choice(finite)]
            v[38]=rng.randrange(2)
            if tag in ['N','P','M']:v[0]=1
            if tag not in ['C','T','K'] and ((v[8]&8) or v[2] in [6,7]):v[28]=1
            if v[8]&2:v[38]=1 # exact-stop branch requires the native ped matrix
            if tag in ['C','T']:
                if i%2:v[9:12]=v[3:6];v[13]=v[7]
                if i%5==0:v[6]=0x7FC12345
                if i%7==0:v[9]=0x7FC54321
                if i%3==0:v[16]=0
            if tag=='M' and i%3==0:
                v[30:33]=[bits(0.)]*3
                v[17:20]=[rng.choice([bits(5.)-1,bits(5.),bits(5.)+1,bits(10.)-1,bits(10.),bits(10.)+1]),bits(0.),bits(0.)]
                v[36:38]=[bits(5.),bits(10.)]
            yield tag,v


def main():
    args=oracle_arguments(__doc__,seed=234);o=Oracle(args.exe)
    with Fixture(args.fixture) as f:
        f.comment('Synthetic parent pool storage, child/ped states; x87 PC=24; all target entry points execute.')
        for tag,v in cases(args.seed):f.emit(tag,*v,*o.run_case(tag,v))
if __name__=='__main__':main()
