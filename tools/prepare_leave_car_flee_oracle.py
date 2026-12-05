"""LeaveCarAndFlee lifecycle, factories and boat-point math in the original executable."""
import itertools
import random
from exe_oracle import ExeOracle,Fixture,bits,oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
R,C,A,E,P,I,T,V,CODE,W,M,MODEL,COL,EM,VEC=(0x2010000,0x2010100,0x2020000,0x2030000,0x2040000,0x2050000,0x2060000,0x2070000,0x2080000,0x2090000,0x20A0000,0x20B0000,0x20C0000,0x20D0000,0x20E0000)
def ptr(h):return A if h==100 else T+h*128 if h else 0
def handle(p):return 100 if p==A else (p-T)//128 if p else 0

def main():
 args=oracle_arguments(__doc__);o=ExeOracle(args.exe);events=[];ok=True;wander_ok=True
 def snap(a):return [handle(o.read(a+4,'<I')[0]),handle(o.read(a+8,'<I')[0]),int(o.read(a+12,'<I')[0]!=0),*o.read(a+16,'<i'),*o.read(a+32,'<i'),*o.read(a+36,'<B'),*o.read(a+20,'<3I')]
 def ref(code,oracle,arg):
  base=arg(0)-12;assert base in [R,C,A];slot=0 if base==R else 1 if base==C else 100
  events.extend([code,slot,*(snap(base) if base!=A else [int(o.read(A+12,'<I')[0]!=0)])])
 def alloc(oracle,arg):
  size=arg(0);assert size in [40,52,68,48];events.extend([3,size]);a=C if size==40 else A;o.zero(a,128);return a if ok else 0
 def delete(oracle,arg):assert arg(0)==1;events.extend([4,handle(oracle.uc.reg_read(UC_X86_REG_ECX)),*snap(R)])
 def wander(oracle,arg):assert arg(0)==P;events.append(6);return ptr(7) if wander_ok else 0
 def install(oracle,arg):events.extend([7,handle(arg(0)),arg(1),arg(2)])
 def ctor(uc,a,z,u):
  sp=uc.reg_read(UC_X86_REG_ESP)
  if a==0x63B8C0:
   vehicle,door,delay,wait,force=o.read(sp+4,'<IiiII');events.extend([8,0,int(vehicle!=0),door,delay,wait,force])
  elif a==0x65BD20:
   p,scream,safe,time=o.read(sp+4,'<IIIi');events.extend([8,1,*o.read(p,'<3I'),scream,safe,time])
  else:
   move,p,radius,slow,overshoot=o.read(sp+4,'<iIIII');events.extend([8,2,move,*o.read(p,'<3I'),radius,slow,overshoot])
 o.service(0x571B70,lambda oracle,arg:ref(1,oracle,arg),pop=4);o.service(0x571A00,lambda oracle,arg:ref(2,oracle,arg),pop=4)
 o.service(0x61A5A0,alloc);o.service(CODE,delete,pop=4);o.service(0x673D00,wander);o.service(0x681AF0,install,pop=12)
 for address in [0x63B8C0,0x65BD20,0x667CD0]:o.uc.hook_add(UC_HOOK_CODE,ctor,begin=address,end=address)
 o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u:events.extend([9,1]),begin=0x63C19C,end=0x63C19C)
 o.uc.mem_write(CODE+16,b'\x8b\x41\x04\xc3');o.write(V,'<I',CODE);o.write(V+16,'<I',CODE+16)
 o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u:events.extend([5,handle(uc.reg_read(UC_X86_REG_ECX))]),begin=CODE+16,end=CODE+16)
 def reset(vehicle,door,delay,wait,point):
  o.zero(R,128);o.write(VEC,'<3I',*point);o.call(0x63BF90,E if vehicle else 0,VEC,door,delay,wait,this=R);o.write(R+4,'<II',ptr(9),ptr(3))
  o.write(P+0x47C,'<I',I);o.write(ptr(3),'<Ii',V,704);o.write(E+20,'<I',EM);o.write(EM+48,'<3f',11,12,13);events.clear()
 def emit(f,tag,inputs,value):f.emit(tag,*inputs,handle(value),*snap(R),len(events),*events)
 rng=random.Random(args.seed)
 with Fixture(args.fixture) as f:
  for vehicle,door,delay,wait,ok in itertools.product([0,1],[-2147483648,8,2147483647],[-2147483648,0,2147483647],[0,1],[False,True]):
   point=[rng.getrandbits(32) for _ in range(3)];o.zero(R,128);o.write(VEC,'<3I',*point);events.clear();o.call(0x63BF90,E if vehicle else 0,VEC,door,delay,wait,this=R);out=snap(R)
   o.write(R+4,'<II',ptr(9),ptr(3));o.write(ptr(3),'<I',V);copy=o.call(0x63DB40,this=R);out += [int(copy!=0),*(snap(C) if copy else [])]
   if copy:o.call(0x63C030,this=C)
   o.call(0x63C030,this=R);out+=snap(R);f.emit('L',vehicle,door,delay,wait,int(ok),*point,*out,len(events),*events)
  for typ,wait,ok in itertools.product([-1,0,704,900,910,1302],[0,1],[False,True]):
   reset(1,-2147483648,2147483647,wait,list(map(bits,[1,2,3])));o.write(0xC18CE8,'<f',60);o.write(0x86F66C,'<i',-1);o.write(0x86FC78,'<f',0.5)
   emit(f,'S',[typ,wait,int(ok)],o.call(0x63C0A0,typ,this=R))
  for inside,wait,ok in itertools.product([0,1],[0,1],[False,True]):
   reset(1,8,2000,wait,list(map(bits,[1,2,3])));o.write(P+0x46C,'<I',0x100 if inside else 0)
   emit(f,'F',[inside,wait,int(ok)],o.call(0x6424C0,P,this=R))
  for case in range(1200):
   typ=[704,900,910,706,0][case%5];present=case%3!=0;base=[0,5,6][(case//3)%3];wait=case%2;ok=case%7!=0;wander_ok=case%11!=0
   vals=[rng.uniform(-1e15,1e15) for _ in range(7)] if case>=40 else [0.0,1,-1,2,-2,1e38,1e38]
   if case==5:vals=[0,0,3.4e38,2,2,2,1e38]
   radius=abs(vals[6]);position=list(map(bits,vals[:3]));forward=list(map(bits,vals[3:6]));rb=bits(radius)
   reset(1,8,2000,wait,list(map(bits,[1,2,3])));o.write(ptr(3)+4,'<i',typ);o.write(P+0x58C,'<I',W if present else 0);o.write(W+0x590,'<i',base)
   o.write(W+0x14,'<I',M);o.write(M+16,'<3I',*forward);o.write(M+48,'<3I',*position);o.write(W+0x22,'<h',0);o.write(0xA9B0C8,'<I',MODEL);o.write(MODEL+20,'<I',COL);o.write(COL+36,'<I',rb)
   emit(f,'N',[typ,int(present),base,wait,int(ok),int(wander_ok),*position,*forward,rb],o.call(0x642390,P,this=R))
  for sub in [0,3,7]:reset(0,0,0,0,[0,0,0]);o.write(R+8,'<I',ptr(sub));f.emit('C',sub,handle(o.call(0x63C090,P,this=R)))
  f.emit('T',o.call(0x63C020,this=R))
if __name__=='__main__':main()
