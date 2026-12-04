"""Chase/flee lifetime, group command filtering and player collision construction."""
import random
from exe_oracle import ExeOracle,Fixture,oracle_arguments,s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP

EVENT=ExeOracle.DATA;CLONE=EVENT+0x1000;ENT=EVENT+0x3000;REFS=EVENT+0x6000
PED=EVENT+0x7000;GROUP=EVENT+0x8000;LEADER=EVENT+0x9000;MEMBERS=EVENT+0xA000
NORMAL=EVENT+0x12000;POSITION=EVENT+0x13000

def main():
 args=oracle_arguments(__doc__,seed=251);o=ExeOracle(args.exe);rng=random.Random(args.seed);trace=[];slots={};allow=True;attempts=0
 def pointer(h):return ENT+h*0x100 if h else 0
 def handle(p):return (p-ENT)//0x100 if p else 0
 def observe(uc,address,size,user):
  p=uc.reg_read(UC_X86_REG_ECX);sp=uc.reg_read(UC_X86_REG_ESP);field=o.read(sp+4,'<I')[0]
  trace.extend([1 if address==0x571B70 else 2,handle(p),slots[field],handle(o.read(field,'<I')[0])])
 for address in (0x571B70,0x571A00):o.uc.hook_add(UC_HOOK_CODE,observe,begin=address,end=address)
 def reset(fields):
  nonlocal attempts
  trace.clear();attempts=0;slots.clear();slots.update({field:i for i,field in enumerate(fields)})
  for h in (1,2):o.zero(pointer(h),0x100);o.write(pointer(h)+0x36,'<B',3)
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
 def basic(p):return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],handle(o.read(p+12,'<I')[0])]
 def response(p):return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],o.read(p+12,'<B')[0],*o.read(p+14,'<hh')]
 states=[-2147483648,-1,0,53,54,55,56,2147483647]
 with Fixture(args.fixture) as f:
  for kind,addresses in enumerate([(0x4AF130,0x4AF190,0x4AF1A0,0x4AF1B0,0x4AF220,0x4B7360,0x4AF1C0),(0x4AF240,0x4AF2A0,0x4AF2B0,0x4AF2C0,0x4AF330,0x4B73D0,0x4AF2D0)]):
   ctor,typ,life,priority,affects,clone_fn,dtor=addresses
   for case in range(256):
    ped=case%3;allow=bool((case//3)%2);lost=(case//6)%3;phase=(case//18)%3;order=(case//54)%2
    time=rng.randrange(-2147483648,2147483648);persistent=[0,1,2,255][case%4];state=states[case%8]
    reset([EVENT+12,CLONE+12]);o.call(ctor,pointer(ped),this=EVENT);expected=basic(EVENT)
    o.write(EVENT+4,'<i',time);o.write(EVENT+8,'<B',persistent)
    if phase==1 and lost:o.call(0x571A40,this=pointer(lost))
    o.write(PED+0x530,'<i',state)
    expected.extend([o.call(typ,this=EVENT),o.call(life,this=EVENT),o.call(priority,this=EVENT),o.call(affects,PED,this=EVENT)&255])
    clone=o.call(clone_fn,this=EVENT);expected.append(int(bool(clone)))
    if clone:expected.extend([*basic(clone),o.call(typ,this=clone),o.call(life,this=clone),o.call(priority,this=clone)])
    if phase==2 and lost:o.call(0x571A40,this=pointer(lost))
    expected.extend([*basic(EVENT),*(basic(clone) if clone else []),*active()])
    for p in ((EVENT,clone) if order else (clone,EVENT)):
     if p:o.call(dtor,this=p)
     expected.extend(active())
    f.emit('D',kind,ped,int(allow),lost,phase,order,time,persistent,state,*expected,attempts,len(trace),*trace)
  for case in range(256):
   ped=case%3;lost=(case//3)%2;command=rng.randrange(-2147483648,2147483648)
   leader_present=(case//8)%2;leader_type=[-1,0,1,7][(case//16)%4];leader_area=rng.randrange(256);mismatch=case%8
   areas=[]
   for slot in range(7):areas.append((leader_area+1)&255 if slot==mismatch else (leader_area if rng.randrange(2) else -1))
   if mismatch==7 and (case//64)%2==0:areas=[-1]*7
   reset([EVENT+24]);o.call(0x4B23D0,command,pointer(ped),this=EVENT)
   ctor=[*response(EVENT),o.read(EVENT+20,'<i')[0],handle(o.read(EVENT+24,'<I')[0])]
   o.zero(GROUP,0x100);o.write(GROUP+0x28,'<I',LEADER if leader_present else 0);o.write(LEADER+0x598,'<i',leader_type);o.write(LEADER+0x2F,'<B',leader_area)
   for slot,area in enumerate(areas):
    p=MEMBERS+slot*0x100;o.write(GROUP+0xC+slot*4,'<I',p if area>=0 else 0)
    if area>=0:o.write(p+0x2F,'<B',area)
   affects=o.call(0x4B24D0,GROUP,this=EVENT)&255
   if lost and ped:o.call(0x571A40,this=pointer(ped))
   after=handle(o.read(EVENT+24,'<I')[0]);o.call(0x4B2470,this=EVENT)
   f.emit('G',ped,lost,command,leader_present,leader_type,leader_area,*areas,*ctor,affects,after,*active(),len(trace),*trace)
  for case in range(256):
   ped=case%3;lost=(case//3)%2;piece=rng.getrandbits(32);payload=[rng.getrandbits(32) for _ in range(7)]
   move=[-2147483648,-65537,-32769,-32768,-1,0,32767,32768,65535,65536,2147483647][case%11]
   other_move=rng.randrange(-2147483648,2147483648)
   reset([EVENT+20]);o.write(NORMAL,'<3I',*payload[1:4]);o.write(POSITION,'<3I',*payload[4:7])
   o.call(0x5FEE40,piece,payload[0],pointer(ped),NORMAL,POSITION,move,other_move,this=EVENT)
   ctor=[o.read(EVENT+4,'<i')[0],o.read(EVENT+8,'<B')[0],o.read(EVENT+12,'<H')[0],o.read(EVENT+16,'<I')[0],handle(o.read(EVENT+20,'<I')[0]),
         *o.read(EVENT+24,'<6I'),s32(o.call(0x4B7F80,this=EVENT)),s32(o.call(0x4B7FA0,this=EVENT))]
   if lost and ped:o.call(0x571A40,this=pointer(ped))
   after=handle(o.read(EVENT+20,'<I')[0]);o.call(0x4ACA70,this=EVENT)
   f.emit('C',ped,lost,piece,*payload,move,other_move,*ctor,after,*active(),len(trace),*trace)

if __name__=='__main__':main()
