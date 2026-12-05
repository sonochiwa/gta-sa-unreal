"""LeaveCarAndWander bodies and real LeaveCar/None construction, synthetic state."""
import itertools
from exe_oracle import ExeOracle,Fixture,oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
R,C,A,E,P,I,T,V,CODE=0x2010000,0x2010100,0x2020000,0x2030000,0x2040000,0x2050000,0x2060000,0x2070000,0x2080000
def ptr(h): return A if h==100 else T+h*128 if h else 0
def handle(p): return 100 if p==A else (p-T)//128 if p else 0
def main():
    args=oracle_arguments(__doc__);o=ExeOracle(args.exe);events=[];ok=True;wander_ok=True
    def snap(a):
        parent,sub,vehicle,door,delay=o.read(a+4,'<IIIii');return [handle(parent),handle(sub),int(vehicle!=0),door,delay,*o.read(a+24,'<B')]
    def ref(code,oracle,arg):
        slot=next((x for x in [R,C,A] if x+12==arg(0)),None);assert slot is not None
        events.extend([code,0 if slot==R else 1 if slot==C else 100,*snap(slot),o.read(A+25,'<B')[0] if slot==A else 0])
    def alloc(oracle,arg):
        size=arg(0);assert size in [8,28,52];events.extend([3,size]);address=C if size==28 else A;o.zero(address,128);return address if ok else 0
    def delete(oracle,arg): assert arg(0)==1;events.extend([4,handle(oracle.uc.reg_read(UC_X86_REG_ECX)),*snap(R)])
    def wander(oracle,arg): assert arg(0)==P;events.append(6);return ptr(7) if wander_ok else 0
    def default(oracle,arg): assert oracle.uc.reg_read(UC_X86_REG_ECX)==I+4;events.extend([7,handle(arg(0)),arg(1),arg(2)])
    o.service(0x571B70,lambda oracle,arg:ref(1,oracle,arg),pop=4);o.service(0x571A00,lambda oracle,arg:ref(2,oracle,arg),pop=4)
    o.service(0x61A5A0,alloc);o.service(CODE,delete,pop=4);o.service(0x673D00,wander);o.service(0x681AF0,default,pop=12)
    o.uc.mem_write(CODE+16,b'\x8b\x41\x04\xc3');o.write(V,'<I',CODE);o.write(V+16,'<I',CODE+16)
    o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u:events.extend([5,handle(uc.reg_read(UC_X86_REG_ECX))]),begin=CODE+16,end=CODE+16)
    def leave_ctor(uc,a,z,u):
        vehicle,door,delay,sensible,force=o.read(uc.reg_read(UC_X86_REG_ESP)+4,'<IiiII');events.extend([8,int(vehicle!=0),door,delay,sensible,force])
    o.uc.hook_add(UC_HOOK_CODE,leave_ctor,begin=0x63B8C0,end=0x63B8C0)
    def reset(vehicle,door,delay,sensible):
        o.zero(R,128);o.call(0x63BDD0,E if vehicle else 0,door,delay,sensible,this=R);o.write(R+4,'<II',ptr(9),ptr(3))
        o.write(P+0x47C,'<I',I);o.write(ptr(3),'<Ii',V,704);o.write(ptr(4),'<Ii',V,912);events.clear()
    with Fixture(args.fixture) as f:
        for vehicle,door,delay,sensible,ok in itertools.product([0,1],[-2147483648,0,8,2147483647],[-2147483648,0,2000,2147483647],[0,1],[False,True]):
            o.zero(R,128);events.clear();o.call(0x63BDD0,E if vehicle else 0,door,delay,sensible,this=R);out=snap(R)
            o.write(R+4,'<II',ptr(9),ptr(3));o.write(ptr(3),'<I',V);copy=o.call(0x63DAD0,this=R)
            out += [int(copy!=0),*(snap(C) if copy else [])]
            if copy:o.call(0x63BE50,this=C)
            o.call(0x63BE50,this=R);out+=snap(R);f.emit('L',vehicle,door,delay,sensible,int(ok),*out,len(events),*events)
        for kind,vehicle,door,delay,sensible,ok in itertools.product([-1,0,200,704,707,1302],[0,1],[-2147483648,8,2147483647],[0,2147483647],[0,1],[False,True]):
            reset(vehicle,door,delay,sensible);value=o.call(0x63BEC0,kind,this=R)
            f.emit('S',kind,vehicle,door,delay,sensible,int(ok),handle(value),*snap(R),len(events),*events)
        for inside,ok in itertools.product([0,1],[False,True]):
            reset(1,8,2000,1);o.write(P+0x46C,'<I',0x100 if inside else 0);value=o.call(0x642340,P,this=R)
            f.emit('F',inside,int(ok),handle(value),*snap(R),len(events),*events)
        for sub,default_type,wander_ok in itertools.product([0,200,704,707,912,1302],[-1,0,200,911,912,913],[False,True]):
            reset(1,8,2000,1);o.write(ptr(3)+4,'<i',sub);o.write(ptr(4)+4,'<i',default_type);o.write(I+20,'<I',ptr(4) if default_type!=-1 else 0)
            value=o.call(0x6422C0,P,this=R);f.emit('N',sub,default_type,int(wander_ok),handle(value),*snap(R),len(events),*events)
        for sub in [0,3,7]:
            reset(0,0,0,0);o.write(R+8,'<I',ptr(sub));events.clear();f.emit('C',sub,handle(o.call(0x63BEB0,P,this=R)),len(events),*events)
        f.emit('T',o.call(0x63BE40,this=R))
if __name__=='__main__':main()
