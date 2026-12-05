"""Dead-ped perception with native IK queries, reference lifecycle and x87 instruction order."""
import random
from exe_oracle import ExeOracle,Fixture,oracle_arguments,bits,from_bits,f32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP

EVENT=ExeOracle.DATA;CLONE=EVENT+0x1000;ENTITY=EVENT+0x3000;REFS=EVENT+0x7000
INTELLIGENCE=EVENT+0x9000;MANAGER=EVENT+0xA000;LOOK=EVENT+0xA100;MATRICES=EVENT+0xB000

def main():
 args=oracle_arguments(__doc__,seed=285);o=ExeOracle(args.exe);rng=random.Random(args.seed);trace=[];slots={};allow=True;attempts=0
 def pointer(h):return ENTITY+h*0x1000 if h else 0
 def handle(p):return (p-ENTITY)//0x1000 if p else 0
 def observe(uc,address,size,user):
  p=uc.reg_read(UC_X86_REG_ECX);sp=uc.reg_read(UC_X86_REG_ESP);field=o.read(sp+4,'<I')[0]
  trace.extend([1 if address==0x571B70 else 2,handle(p),slots[field],handle(o.read(field,'<I')[0])])
 for address in (0x571B70,0x571A00):o.uc.hook_add(UC_HOOK_CODE,observe,begin=address,end=address)
 def reset():
  nonlocal attempts
  trace.clear();attempts=0;slots.clear();slots.update({EVENT+20:0,CLONE+20:1})
  for h in (1,2):o.zero(pointer(h),0x800);o.write(pointer(h)+0x36,'<B',3)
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
 o.service(0x4B5570,allocate)
 def snapshot(p):return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],o.read(p+12,'<B')[0],*o.read(p+14,'<hh'),handle(o.read(p+20,'<I')[0]),o.read(p+24,'<B')[0],o.read(p+28,'<i')[0]]
 def set_response(values):
  o.write(EVENT+4,'<i',values[0]);o.write(EVENT+8,'<B',values[1]);o.write(EVENT+12,'<B',values[2]);o.write(EVENT+14,'<hh',*values[3:])
 def position(p,values,slot,matrix,forward):
  m=MATRICES+slot*0x100
  o.write(p+4,'<3f',*([-999.,-999.,-999.] if matrix else values));o.write(m+0x30,'<3f',*(values if matrix else [-888.,-888.,-888.]))
  o.write(m+0x10,'<3f',*forward);o.write(p+0x14,'<I',m if matrix else 0)
 def geometry(mode):
  a=[0.,0.,0.];b=[0.,0.,0.];forward=[1.,0.,0.];stealth=False
  if mode==1:a[0]=20.
  if mode==2:a[0]=from_bits(bits(20.)-1)
  if mode==3:a[0]=from_bits(bits(20.)+1)
  if mode in (4,5,6,7):
   stealth=True;a[0]=from_bits(bits(8.)+1) if mode==5 else (-8. if mode==6 else 8.)
   if mode==7:forward[0]=-1.
  if mode==8:a[2]=21.
  if mode==9:a[2]=19.
  if mode in (10,11):stealth=True;a[2]=8.;forward=[0.,0.,1. if mode==10 else -1.]
  if mode==12:a[0]=from_bits(2)
  if mode==13:a[0]=from_bits(0x7FC12345)
  if mode==14:stealth=True;a[0]=1.;forward[0]=from_bits(0x7FC12345)
  if mode==15:stealth=True;a=[4.,-2.**-22,-4.];forward=[4194304.]*3
  if mode==16:a=[-0.,0.,-0.]
  if mode==17:stealth=True;a[1]=8.;forward=[0.,1.,0.]
  if mode==18:a[0]=from_bits(0x7F7FFFFF)
  if mode==19:stealth=True;a=[4.,-2.**-22,-4.];forward=[from_bits(0x7F7FFFFF)]*3
  if mode==20:a=[20.,2.**-30,0.]
  if mode==21:stealth=True;a=[8.,2.**-30,0.]
  if mode==22:a[0]=float('inf')
  if mode==23:
   a=[rng.uniform(-25,25) for _ in range(3)];b=[rng.uniform(-25,25) for _ in range(3)];forward=[rng.uniform(-1,1) for _ in range(3)];stealth=bool(rng.randrange(2))
  return [[f32(v) for v in x] for x in (a,b,forward)],stealth
 states=[-2147483648,-1,0,53,54,55,56,2147483647]
 with Fixture(args.fixture) as f:
  for case in range(1024):
   vectors,stealth=geometry(case%24 if case<512 else 0);body_position,observer_position,forward=vectors
   if case<512:present,observer,state,look_mode,water=1,2,0,0,False
   else:present,observer,state,look_mode,water=(case//80)%2,(1 if (case//40)%3==0 else 2),states[(case//5)%8],case%5,bool((case//40)%2)
   drowned=0 if case>=512 and (case//5)%2==0 else case%256;time_of_death=rng.randrange(-2147483648,2147483648);allow=bool((case//3)%2);lost=(case//6)%3;phase=(case//18)%3;order=(case//54)%2
   mutation=[rng.randrange(-2147483648,2147483648),rng.randrange(256),rng.randrange(256),rng.randrange(-32768,32768),rng.randrange(-32768,32768)]
   reset();o.write(pointer(1)+0x40,'<I',(rng.getrandbits(32)&~0x100)|(int(water)<<8));o.write(pointer(1)+0x474,'<I',(rng.getrandbits(32)&~0x100)|(int(stealth)<<8))
   position(pointer(1),body_position,0,bool(case&1),[1.,0.,0.]);position(pointer(observer),observer_position,1,bool(case&2) or stealth,forward)
   o.write(pointer(observer)+0x530,'<i',state);o.write(pointer(observer)+0x47C,'<I',INTELLIGENCE)
   o.zero(INTELLIGENCE,0x100);o.zero(MANAGER,0x100);o.zero(LOOK,0x100)
   if look_mode>=1:o.write(INTELLIGENCE+0x2C,'<I',MANAGER)
   if look_mode>=2:o.write(MANAGER+8,'<I',LOOK)
   o.write(LOOK+0x28,'<I',pointer([1,1,0,2,1][look_mode]))
   o.call(0x4ADEA0,pointer(1) if present else 0,drowned,time_of_death,this=EVENT);expected=snapshot(EVENT);set_response(mutation)
   expected.extend([o.call(0x4ADF20,this=EVENT),o.call(0x4ADF30,this=EVENT),handle(o.call(0x4ADF40,this=EVENT)),o.call_float(0x4ADF50,this=EVENT),o.call(0x4ADF60,this=EVENT),o.call(0x4B4830,pointer(observer),this=EVENT)&255])
   if phase==1 and lost:o.call(0x571A40,this=pointer(lost))
   clone=o.call(0x4B6E70,this=EVENT);expected.append(int(bool(clone)))
   if clone:expected.extend([*snapshot(clone),o.call(0x4B4830,pointer(observer),this=clone)&255])
   if phase==2 and lost:o.call(0x571A40,this=pointer(lost))
   expected.extend([*snapshot(EVENT),*(snapshot(clone) if clone else []),*active()])
   for p in ((EVENT,clone) if order else (clone,EVENT)):
    if p:o.call(0x4ADF70,this=p)
    expected.extend(active())
   f.emit('C',present,observer,state,look_mode,int(water),int(stealth),drowned,time_of_death,int(allow),lost,phase,order,*mutation,
          *[bits(v) for vector in vectors for v in vector],*expected,attempts,len(trace),*trace)

if __name__=='__main__':main()
