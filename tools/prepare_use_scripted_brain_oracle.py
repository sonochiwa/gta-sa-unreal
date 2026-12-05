"""UseScriptedBrain and its 48-slot store: original executable, synthetic state.
The store lookup/clear and Pause Clone run original bodies. Task virtual deletion,
abort, allocation and entity reference cleanup are host services.
"""
import itertools
import random
from exe_oracle import ExeOracle, Fixture, oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX

ROOT,COPY,PED,TASKS,ALLOC,NAME,VT,CODE,EVENT,EVT = (0x2010000,0x2010100,0x2020000,0x2030000,0x2040000,0x2050000,0x2060000,0x2070000,0x2080000,0x2081000)
STORE=0xC188F0

def tp(h): return 0 if not h else ALLOC if h==100 else TASKS+h*256
def th(p): return 0 if not p else 100 if p==ALLOC else (p-TASKS)//256
def pp(h): return 0 if not h else PED+h*256
def ph(p): return 0 if not p else (p-PED)//256

def main():
    args=oracle_arguments(__doc__);o=ExeOracle(args.exe);events=[];allocation=True;abort_ok=True
    def state(a=ROOT):
        name=list(o.uc.mem_read(a+13,8));end=name.index(0);name[end:]=[0]*(8-end)
        return [th(o.read(a+4,'<I')[0]),th(o.read(a+8,'<I')[0]),*o.read(a+12,'<B'),*name,th(o.read(a+24,'<I')[0])]
    def store():
        out=[]
        for i in range(48):
            ped,n1,n2,task=o.read(STORE+i*16,'<4I');out += [ph(ped),th(task),n1,n2]
        return out
    def performed(): return th(o.read(ROOT+24,'<I')[0])
    def delete(oracle,arg):
        assert arg(0)==1
        h=th(oracle.uc.reg_read(UC_X86_REG_ECX));index=next((i for i in range(48) if o.read(STORE+16*i+12,'<I')[0]==tp(h)),-1)
        pair=[ph(o.read(STORE+16*index,'<I')[0]),h] if index!=-1 else [0,0]
        events.extend([1,h,performed(),index,*pair])
        return oracle.uc.reg_read(UC_X86_REG_ECX)
    def clean(oracle,arg):
        index=(arg(0)-STORE)//16;assert arg(0)==STORE+index*16
        events.extend([2,index,ph(o.read(arg(0),'<I')[0]),th(o.read(arg(0)+12,'<I')[0]),performed()])
    def allocate(oracle,arg):
        size=arg(0);assert size in [24,28]
        events.extend([3,size,performed()]);a=COPY if size==28 else ALLOC;o.zero(a,128)
        return a if allocation else 0
    def abort(oracle,arg):
        events.extend([6,th(oracle.uc.reg_read(UC_X86_REG_ECX)),ph(arg(0)),arg(1) if arg(1)<0x80000000 else arg(1)-0x100000000,int(arg(2)!=0),performed()]);return int(abort_ok)
    o.service(CODE,delete,pop=4);o.service(0x571A00,clean,pop=4);o.service(0x61A5A0,allocate);o.service(CODE+32,abort,pop=12)
    o.uc.mem_write(CODE+16,b'\x8b\x41\x04\xc3');o.uc.mem_write(CODE+48,b'\x8b\x41\x04\xc3')
    o.write(VT,'<I',CODE);o.write(VT+4,'<I',0x48E780);o.write(VT+0x10,'<I',CODE+16);o.write(VT+0x18,'<I',CODE+32);o.write(EVT+4,'<I',CODE+48)
    o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u:events.extend([5,th(uc.reg_read(UC_X86_REG_ECX))]),begin=CODE+16,end=CODE+16)
    o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u:events.extend([4,th(uc.reg_read(UC_X86_REG_ECX)),performed()]),begin=0x48E780,end=0x48E780)
    def reset(name=b'BRAIN',old=0,sub=3,aborting=0,slot=0,new=0,duplicate=False):
        o.zero(ROOT,128);o.uc.mem_write(NAME,name+b'\0');o.call(0x6358B0,NAME,this=ROOT)
        o.write(ROOT+4,'<II',tp(9),tp(sub));o.write(ROOT+12,'<B',aborting);o.write(ROOT+24,'<I',tp(old))
        for i in range(48): o.write(STORE+16*i,'<4I',0,0x41410000+i,0x89890000+i,0)
        if slot<48: o.write(STORE+16*slot,'<I',pp(1));o.write(STORE+16*slot+12,'<I',tp(new))
        if duplicate:
            o.write(STORE+47*16,'<I',pp(1));o.write(STORE+47*16+12,'<I',tp(2 if new!=2 else 1))
        for h in [1,2,3,4]:
            o.zero(tp(h),64);o.write(tp(h),'<Ii',VT,1801 if h==3 else 233 if h==4 else 202)
            o.write(tp(h)+8,'<iiBB',111,222,1,1);o.write(tp(h)+20,'<i',123 if h==1 else -2147483648)
        o.zero(ALLOC,128);o.zero(COPY,128);events.clear()
    def result(f,tag,inputs,value=None,copy=None):
        out=[] if value is None else [value]
        out += state()
        if copy is not None: out += [int(copy!=0),*(state(copy) if copy else [])]
        out += store()
        pause=[*o.read(ALLOC+4,'<I'),*o.read(ALLOC+8,'<iiBB'),*o.read(ALLOC+20,'<i')] if value==100 else [0]*6
        out += pause
        f.emit(tag,*inputs,*out,len(events),*events)
    rng=random.Random(args.seed)
    with Fixture(args.fixture) as f:
        names=[b'',b'A',b'BRAIN',b'1234567',bytes([0x80,0xFE,0xFF])]
        names += [bytes(rng.randrange(1,256) for _ in range(rng.randrange(8))) for _ in range(32)]
        for name,allocation in itertools.product(names,[False,True]):
            reset(name,1,3,1)
            inputs=[*name,0,*([0]*(7-len(name))),int(allocation)]
            # Constructor is also compared directly; the later clone starts fresh.
            o.call(0x6358B0,NAME,this=ROOT);initial=state();o.write(ROOT+4,'<II',tp(9),tp(3));o.write(ROOT+12,'<B',1);o.write(ROOT+24,'<I',tp(1))
            copy=o.call(0x6371F0,this=ROOT)
            f.emit('C',*inputs,*initial,*state(),int(copy!=0),*(state(copy) if copy else []),len(events),*events)
        for event_type,event_task,command_type,priority,abort_ok,flag in itertools.product([-1,0,31,32,33],[0,4],[232,233,234],[-2147483648,0,1,2,2147483647],[False,True],[0,1]):
            reset(old=1,aborting=flag);o.write(EVENT,'<Ii',EVT,event_type);o.write(EVENT+0x10,'<I',tp(event_task));o.write(tp(4)+4,'<i',command_type)
            value=o.call(0x635970,pp(1),priority,EVENT if event_type!=-1 else 0,this=ROOT)&255
            f.emit('A',event_type,event_task,command_type,priority,int(abort_ok),flag,value,*state(),len(events),*events)
        for op,slot,new,old,allocation,abort_ok,finish,flag in itertools.product(['F','N','K'],[0,1,46,47,48],[0,1,2],[0,1,2],[False,True],[False,True],[0,1],[0,1]):
            reset(old=old,slot=slot,new=new,aborting=flag);o.write(tp(3)+4,'<i',1801 if finish else 202)
            inputs=[slot,new,old,int(allocation),int(abort_ok),finish,flag,0]
            address={'F':0x635A90,'N':0x6359C0,'K':0x635B60}[op]
            value=th(o.call(address,pp(1),this=ROOT));result(f,op,inputs,value)
        for op in ['F','N','K']:
            for old,abort_ok in itertools.product([0,1,2],[False,True]):
                allocation=True;reset(old=old,slot=0,new=0,duplicate=True);o.write(tp(3)+4,'<i',202)
                result(f,op,[0,0,old,1,int(abort_ok),0,0,1],th(o.call({'F':0x635A90,'N':0x6359C0,'K':0x635B60}[op],pp(1),this=ROOT)))
        for old,sub,slot,new in itertools.product([0,1,2],[0,3],[0,47,48],[0,1,2]):
            reset(old=old,sub=sub,slot=slot,new=new);o.call(0x635900,this=ROOT);result(f,'D',[old,sub,slot,new])
        f.emit('T',o.call(0x6358F0,this=ROOT))

if __name__=='__main__': main()
