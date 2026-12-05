"""Danger x87 range predicates, partner references/clones and death timestamp cloning."""
import random
from exe_oracle import ExeOracle,Fixture,oracle_arguments,bits,from_bits,f32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP

EVENT=ExeOracle.DATA;CLONE=EVENT+0x1000;ENTITY=EVENT+0x3000;REFS=EVENT+0x7000
PED=EVENT+0x9000;LEADER=EVENT+0xA000;GROUP=EVENT+0xB000;MATRICES=EVENT+0xC000

def main():
 args=oracle_arguments(__doc__,seed=253);o=ExeOracle(args.exe);rng=random.Random(args.seed);trace=[];slots={};allow=True;attempts=0
 def pointer(h):return ENTITY+h*0x1000 if h else 0
 def handle(p):return (p-ENTITY)//0x1000 if p else 0
 def observe(uc,address,size,user):
  p=uc.reg_read(UC_X86_REG_ECX);sp=uc.reg_read(UC_X86_REG_ESP);field=o.read(sp+4,'<I')[0]
  trace.extend([1 if address==0x571B70 else 2,handle(p),slots[field],handle(o.read(field,'<I')[0])])
 for address in (0x571B70,0x571A00):o.uc.hook_add(UC_HOOK_CODE,observe,begin=address,end=address)
 def reset(fields):
  nonlocal attempts
  trace.clear();attempts=0;slots.clear();slots.update({field:i for i,field in enumerate(fields)})
  for h in (1,2):
   o.zero(pointer(h),0x800);o.write(pointer(h)+0x36,'<B',3);o.write(pointer(h)+0x2E,'<B',1)
  for i in range(32):o.write(REFS+i*8,'<II',REFS+(i+1)*8 if i<31 else 0,0)
  o.write(0xBA1768,'<I',REFS)
 def active():
  result=[]
  for h in (1,2):
   p=o.read(pointer(h)+0x24,'<I')[0];n=0
   while p:n+=1;p=o.read(p,'<I')[0];assert n<=32
   result.append(n)
  return result
 def allocate(oracle,arg):
  nonlocal attempts
  attempts+=1;return CLONE if allow else 0
 def allocate_partner(oracle,arg):
  assert arg(0)==28
  return allocate(oracle,arg)
 o.service(0x4B5570,allocate);o.service(0x4B5620,allocate_partner)
 def partner(p):return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],o.read(p+12,'<i')[0],handle(o.read(p+16,'<I')[0]),o.read(p+20,'<B')[0],o.read(p+24,'<I')[0]]
 def response(p):return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],o.read(p+12,'<B')[0],*o.read(p+14,'<hh')]
 def death(p):return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],o.read(p+12,'<B')[0],o.read(p+16,'<i')[0]]
 def position(p,values,slot,matrix):
  m=MATRICES+slot*0x100
  o.write(p+4,'<3f',*([-999.,-999.,-999.] if matrix else values));o.write(m+0x30,'<3f',*(values if matrix else [-888.,-888.,-888.]))
  o.write(p+0x14,'<I',m if matrix else 0)
 def geometry(mode):
  a=[0.,0.,1e30];b=[3.,4.,-1e30];c=b.copy();r=5.
  if mode==0:b=[0.,0.,-1e30];c=b.copy();r=0.
  if mode==2:r=from_bits(bits(5.)-1)
  if mode==3:r=from_bits(bits(5.)+1)
  if mode==4:r=-5.
  if mode==5:b=[1e30,0.,-1e30];c=b.copy();r=1e20
  if mode==6:b=[1e20,0.,-1e30];c=b.copy();r=1e30
  if mode==7:b=[from_bits(2),0.,-1e30];c=b.copy();r=from_bits(1)
  if mode==8:b=[0.,0.,-1e30];c=b.copy();r=from_bits(1)
  if mode==9:a[0]=from_bits(0x7F7FFFFF);b=[-a[0],0.,-1e30];c=b.copy();r=a[0]
  if mode==10:r=from_bits(0x7FC12345)
  if mode==11:r=float('inf')
  if mode==12:b[0]=from_bits(0x7FC12345);c=b.copy()
  if mode==13:b=[-0.,0.,-1e30];c=b.copy();r=-0.
  if mode==14:r=-float('inf')
  if mode==15:
   a=[rng.uniform(-1e5,1e5) for _ in range(3)];b=[rng.uniform(-1e5,1e5) for _ in range(3)];c=[rng.uniform(-1e5,1e5) for _ in range(3)];r=rng.uniform(-2e5,2e5)
  return [[f32(v) for v in x] for x in (a,b,c)],f32(r)
 with Fixture(args.fixture) as f:
  for case in range(512):
   present=(case//16)%2;kind=((case//8)%8)|(0xF8 if case%2 else 0);driver=[0,2,1][(case//64)%3]
   driver_kind=[3,2,7][(case//128)%3]|0x80
   if driver==1:driver_kind=kind
   own_vehicle=(case//4)%3;state=[-2147483648,-1,0,53,54,55,56,2147483647][(case//32)%8];leader_present=(case//64)%2;lost=(case//256)%2
   vectors,radius=geometry(case%16);a,b,c=vectors
   reset([EVENT+20]);o.write(pointer(1)+0x36,'<B',kind);o.write(pointer(2)+0x36,'<B',driver_kind);o.write(pointer(1)+0x460,'<I',pointer(driver))
   position(pointer(1),a,0,bool(case&1));position(PED,b,1,bool(case&2));position(LEADER,c,2,bool(case&4))
   position(pointer(2),[-1e20,-1e20,1e30],3,bool(case&8)) # driver position is a decoy, not the range origin
   o.write(PED+0x58C,'<I',pointer(own_vehicle));o.write(PED+0x530,'<i',state);o.write(GROUP+0x28,'<I',LEADER if leader_present else 0)
   o.write(LEADER+0x530,'<i',54) # group applicability deliberately does not require a live leader
   o.call(0x4B2600,pointer(1) if present else 0,bits(radius),this=EVENT)
   ctor=[*response(EVENT),handle(o.read(EVENT+20,'<I')[0]),o.read(EVENT+24,'<I')[0]]
   if lost:o.call(0x571A40,this=pointer(1))
   result=[handle(o.call(0x4B2700,this=EVENT)),o.call(0x4B5470,PED,this=EVENT)&255,o.call(0x4B54E0,GROUP,this=EVENT)&255,handle(o.read(EVENT+20,'<I')[0])]
   o.call(0x4B26A0,this=EVENT)
   f.emit('R',present,kind,driver,driver_kind,own_vehicle,state,leader_present,lost,bits(radius),*[bits(v) for vec in vectors for v in vec],*ctor,*result,*active(),len(trace),*trace)
  for case in range(256):
   ped=case%3;allow=bool((case//3)%2);lost=(case//6)%3;phase=(case//18)%3;order=(case//54)%2
   typ=rng.randrange(-2147483648,2147483648);is_leader=case;meet=rng.getrandbits(32);time=rng.randrange(-2147483648,2147483648);persistent=[0,1,2,255][case%4]
   reset([EVENT+16,CLONE+16]);o.call(0x5F6190,typ,pointer(ped),is_leader,meet,this=EVENT);expected=partner(EVENT)
   o.write(EVENT+4,'<i',time);o.write(EVENT+8,'<B',persistent)
   if phase==1 and lost:o.call(0x571A40,this=pointer(lost))
   expected.extend([o.call(0x5F6260,this=EVENT),o.call(0x5F6270,this=EVENT),o.call(0x5F6410,this=EVENT),o.call(0x5F62F0,0,this=EVENT)&255])
   clone=o.call(0x5F6280,this=EVENT);expected.append(int(bool(clone)))
   if clone:expected.extend(partner(clone))
   if phase==2 and lost:o.call(0x571A40,this=pointer(lost))
   expected.extend([*partner(EVENT),*(partner(clone) if clone else []),*active()])
   for p in ((EVENT,clone) if order else (clone,EVENT)):
    if p:o.call(0x5F6200,this=p)
    expected.extend(active())
   f.emit('P',ped,int(allow),lost,phase,order,typ,is_leader,meet,time,persistent,*expected,attempts,len(trace),*trace)
  for case in range(256):
   drowned=case;now=[0,1,0x7FFFFFFF,0x80000000,0xFFFFFFFF,rng.getrandbits(32)][case%6];allow=bool(case%2)
   time=rng.randrange(-2147483648,2147483648);persistent=[0,1,2,255][(case//2)%4]
   reset([]);o.write(0xB7CB84,'<I',now);o.call(0x4ADDF0,drowned,this=EVENT);ctor=death(EVENT)
   o.write(EVENT+4,'<i',time);o.write(EVENT+8,'<B',persistent);o.write(0xB7CB84,'<I',(now+12345)&0xFFFFFFFF)
   queries=[o.call(0x4ADE20,this=EVENT),o.call(0x4ADE30,this=EVENT),o.call(0x4ADE40,this=EVENT),o.call(0x4ADE80,0,this=EVENT)&255]
   clone=o.call(0x4B6E30,this=EVENT);assert attempts==1
   f.emit('D',drowned,now,int(allow),time,persistent,*ctor,*queries,int(bool(clone)),*(death(clone) if clone else []),*death(EVENT))

if __name__=='__main__':main()
