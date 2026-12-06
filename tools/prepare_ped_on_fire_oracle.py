"""CTaskComplexOnFire: native task + real fire/damage calculations, synthetic host services.

All target entry points and the native CFire::Extinguish, ComputeFireDamage and full
CPedDamageResponseCalculator execute. Only allocation, references, task dispatch, speech and
kill-stat reporting are substituted. Child constructors run natively and their arguments are observed.
"""
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments, s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP
import random

TASK, COPY, PED, SUB, CHILD = 0x2000000, 0x2000100, 0x2001000, 0x2002000, 0x2003000
FIRE, OBJ, OBJ2, PLAYER, STATS, FX = 0x2004000, 0x2005000, 0x2006000, 0x2007000, 0x2008000, 0x2009000
VT, TYPE, ABORT, DELETE = 0x200A000, 0x200B000, 0x200B010, 0x200B020
N = 26


class Oracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        for addr, method, pop in [(0x61A5A0,self.allocate,0),(0x571B70,self.register,4),
            (0x571A00,self.cleanup,4),(TYPE,self.child_type,0),(ABORT,self.abort,12),
            (DELETE,self.delete,4),(0x4AA3F0,self.fxkill,0),(0x5EFFE0,self.say,24),
            (0x4B9340,self.kill,0)]: self.service(addr,method,pop)
        for addr in [0x65C430,0x630040,0x56E210]:
            self.uc.hook_add(UC_HOOK_CODE,self.observe,begin=addr,end=addr)

    def this(self): return self.uc.reg_read(UC_X86_REG_ECX)
    def handle(self, p): return {0:-1,PED:30,SUB:50,CHILD:60,FIRE:self.v[25],OBJ:33,OBJ2:66,PLAYER:77}[p]
    def log(self,*v): self.trace.extend(v)

    def allocate(self,o,arg):
        if self.tag=='K': kind=250; assert arg(0)==12
        else: kind={64:911,40:217}[arg(0)]
        self.log(1,kind)
        if kind==217 and self.v[20]: self.write(FIRE+0x14,'<I',OBJ2)
        return (COPY if kind==250 else CHILD) if self.v[17] else 0

    def register(self,o,arg):
        if arg(0)==CHILD+0xC and self.v[19]: self.write(arg(0),'<I',0)

    def cleanup(self,o,arg): pass
    def child_type(self,o,arg): self.log(5,50); return self.v[1]
    def abort(self,o,arg):
        assert self.this()==SUB and [arg(i) for i in range(3)]==[PED,1,0]
        self.log(6,50,self.read(PED+0x540,'<I')[0],self.handle(self.read(PED+0x730,'<I')[0]))
        return self.v[16]
    def delete(self,o,arg):
        assert self.this()==SUB and arg(0)==1
        self.log(2,50)
    def fxkill(self,o,arg): assert self.this()==FX; self.log(7,self.v[25])
    def say(self,o,arg):
        assert self.this()==PED
        assert [arg(i) for i in range(6)]==[0x15A,0,bits(.1),0,0,0]
        self.log(8,arg(0),arg(2)); return -1
    def kill(self,o,arg):
        assert [arg(0),arg(2),arg(3)]==[PED,18,0]
        self.log(9,self.handle(arg(1)),arg(2),self.read(PED+0x540,'<I')[0],
                 self.handle(self.read(PED+0x730,'<I')[0]))

    def observe(self,uc,addr,size,data):
        sp=uc.reg_read(UC_X86_REG_ESP)
        arg=lambda i:self.read(sp+4+4*i,'<I')[0]
        if addr==0x56E210:
            if self.read(sp,'<I')[0]==0x6334F6:
                assert arg(0)==0xFFFFFFFF
                self.log(4)
            return
        if addr==0x65C430:
            self.created=[911,self.handle(arg(0)),arg(1)&255,arg(2),s32(arg(3)),s32(arg(4)),arg(5),0,0,0,0,0,0,0,0,0]
        else:
            self.created=[217,-1,0,0,0,0,0,s32(arg(0)),s32(arg(1)),s32(arg(2)),arg(3),arg(4),arg(5)&255,arg(6)&255,s32(arg(7)),arg(8)&255]
        self.log(3,*self.created)

    def setup(self,tag,v):
        self.tag,self.v,self.trace,self.created=tag,v,[],[-1]*16
        self.zero(TASK,0x10000)
        self.write(0,'<I',0xFFFFFFFF)
        self.write(TASK+8,'<I',SUB if v[0] else 0)
        self.write(SUB,'<I',VT)
        self.write(VT,'<I',DELETE); self.write(VT+0x10,'<I',TYPE); self.write(VT+0x18,'<I',ABORT)
        self.write(PED+0x36,'<B',3)
        self.write(PED+0x40,'<I',(v[13]&~0x80100)|(v[2]<<8)|(v[14]<<19))
        self.write(PED+0x540,'<I',v[8]); self.write(PED+0x548,'<I',v[9])
        self.write(PED+0x598,'<I',4); self.write(PED+0x59C,'<I',STATS)
        self.write(STATS+0x2C,'<I',v[12])
        self.write(PED+0x730,'<I',FIRE if v[3] else 0); self.write(PED+0x734,'<I',v[11])
        self.write(PED+0x760,'<B',255)
        self.write(FIRE,'<B',v[4]); self.write(FIRE+0x10,'<II',PED if v[5] else 0,OBJ if v[7] else 0)
        self.write(FIRE+0x18,'<I',123456); self.write(FIRE+0x24,'<I',FX if v[6] else 0)
        for p in [OBJ,OBJ2]: self.write(p+0x36,'<B',4)
        self.write(0xB7CD74,'<B',0); self.write(0xB7CD98,'<I',PLAYER if v[18] else 0)
        self.write(0xB7CB5C,'<I',v[10]); self.write(0xB7CB84,'<I',v[24])
        self.write(0xB9B7EC,'<B',v[15]); self.write(0x86F678,'<i',v[21]); self.write(0xC18CF0,'<I',v[22])

    def run_case(self,tag,v):
        self.setup(tag,v)
        result,snapshot=0,[]
        if tag=='C': self.call(0x633390,this=TASK)
        elif tag=='D': self.call(0x6333C0,this=TASK)
        elif tag=='K':
            p=self.call(0x636E30,this=TASK); result=int(p!=0)
            snapshot=[self.handle(self.read(p+8,'<I')[0])] if p else [-777]
        elif tag=='Q': result=self.handle(self.call(0x633470,v[23],this=TASK))
        elif tag=='F': result=self.handle(self.call(0x6391F0,PED,this=TASK))
        elif tag=='N': result=self.handle(self.call(0x6391B0,PED,this=TASK))
        elif tag=='P': result=self.handle(self.call(0x639200,PED,this=TASK))
        else: raise ValueError(tag)
        if self.created[0]==911: self.created[1]=self.handle(self.read(CHILD+0xC,'<I')[0])
        fire=[self.handle(self.read(PED+0x730,'<I')[0]),self.read(FIRE,'<B')[0],
              self.handle(self.read(FIRE+0x10,'<I')[0]),self.handle(self.read(FIRE+0x14,'<I')[0]),
              self.read(FIRE+0x18,'<I')[0],int(self.read(FIRE+0x24,'<I')[0]!=0)]
        ped=[self.read(PED+0x540,'<I')[0],self.read(PED+0x548,'<I')[0],self.read(PED+0x760,'<B')[0],
             self.handle(self.read(PED+0x764,'<I')[0]),self.read(PED+0x768,'<I')[0],self.read(PED+0x72F,'<B')[0]]
        return [result,self.call(0x6333B0,this=TASK),self.handle(self.read(TASK+8,'<I')[0]),
                *ped,*fire,*snapshot,*self.created,len(self.trace),*self.trace]


def cases(seed):
    rng=random.Random(seed)
    for tag,n in [('C',256),('D',256),('K',256),('Q',512),('F',512),('N',512),('P',4096)]:
        for i in range(n):
            v=[rng.randrange(2) for _ in range(N)]
            v[1]=rng.choice([911,911,911,217,-1,0,910,0x7FFFFFFF])
            v[4]=rng.randrange(256)
            v[8]=bits(rng.choice([0.,.5,1.,1.001,2.,5.,100.,-1.,rng.uniform(.1,10.)]))
            v[9]=bits(rng.choice([0.,0.,.5,1.,5.,100.]))
            v[10]=bits(rng.choice([0.,.001,.03,1.,2.,3.,100.,rng.uniform(0.,3.)]))
            v[11]=bits(rng.choice([0.,.5,1.,2.,10.]))
            v[12]=bits(rng.choice([.5,1.,2.,3.]))
            v[13]=rng.getrandbits(32)
            v[15]=rng.choice([0,1,2,128,255])
            v[21]=rng.choice([-0x80000000,-1,0,1,1000,0x7FFFFFFF])
            v[22]=bits(rng.choice([0.,.5,1.,2.,1000.]))
            v[23]=rng.choice([217,911,0x516,-1,0,910,912,0x7FFFFFFF])
            v[24]=rng.getrandbits(32);v[25]=rng.randrange(60)
            if tag in ['P','N']:v[0]=1
            yield tag,v


def main():
    args=oracle_arguments(__doc__,seed=235);o=Oracle(args.exe)
    with Fixture(args.fixture) as f:
        f.comment('Synthetic NPC, fires and child-task services; full native damage calculator; x87 PC=24.')
        for tag,v in cases(args.seed):f.emit(tag,*v,*o.run_case(tag,v))

if __name__=='__main__':main()
