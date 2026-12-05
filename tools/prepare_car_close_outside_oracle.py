"""CarCloseDoorFromOutside: real ground, pad, references, damage and vehicle door processing."""
import random
from exe_oracle import ExeOracle,Fixture,oracle_arguments,bits,from_bits
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_ECX,UC_X86_REG_EAX
A=ExeOracle.DATA
TASK,CLONE,CAR,PED,ANIM,HAND,PMAT,VT,REFS,UTILITY,BUILD,BMAT,INFO,COL,DATA,SPHERE,NODE,OUT=[A+x for x in (0x1000,0x1100,0x2000,0x4000,0x5000,0x6000,0x7000,0x7100,0x7200,0x7300,0x8000,0x8200,0x8300,0x8400,0x8500,0x8600,0x8700,0x9000)]
PAD=0xB73458


def main():
 args=oracle_arguments(__doc__,seed=221);o=ExeOracle(args.exe);rng=random.Random(args.seed)
 events=[];active=TASK;allow=True;low=added=0;promotions=set();ground_pointer=0;ground_boundaries=set();gates=set()
 o.zero(0xB7D0B8,120*120*8);o.zero(0xB992B8,16*16*12)
 for guard,mask in ((0x9659F8,1),(0x965A28,1),(0x9689D0,0x1F),(0x9659A8,1)):
  o.write(guard,'<I',o.read(guard,'<I')[0]|mask)
 o.zero(BUILD,0x200);o.write(BUILD+0x14,'<I',BMAT);o.write(BUILD+0x1C,'<I',1);o.write(BUILD+0x22,'<h',1000);o.write(BUILD+0x36,'<B',1)
 o.write(BMAT,'<fff',1,0,0);o.write(BMAT+0x10,'<fff',0,1,0);o.write(BMAT+0x20,'<fff',0,0,1)
 o.write(0xA9B0C8+1000*4,'<I',INFO);o.write(INFO+0x14,'<I',COL)
 o.write(COL,'<10f',-50,-50,-100,50,50,0,0,0,-50,50);o.write(COL+0x2C,'<I',DATA)
 o.write(DATA,'<3hBB6I',1,0,0,0,0,SPHERE,0,0,0,0,0);o.write(SPHERE,'<4f4B',0,0,-50,50,0,0,0,0)
 o.write(NODE,'<II',BUILD,0);o.write(0xB7CD78,'<H',1)
 def state(at):return [int(o.read(at+0x10,'<I')[0]!=0),o.read(at+0x14,'<i')[0],int(o.read(at+0x18,'<I')[0]!=0),o.read(at+8,'<B')[0],int(o.read(at+0xC,'<I')[0]!=0)]
 def speeds():return list(o.read(CAR+0x44,'<6I'))
 def observe(uc,at,size,data):
  nonlocal low,ground_pointer
  sp=uc.reg_read(UC_X86_REG_ESP);arg=lambda n:o.read(sp+4+4*n,'<I')[0]
  if at in (0x571B70,0x571A00):
   values=state(arg(0)-0x10);values[-1]|=2 if o.read(ANIM+0x34,'<I')[0]!=0x4D1390 else 0;events.extend([1 if at==0x571B70 else 2,*values,0])
  elif at==0x4CEBE0:events.extend([5,int(arg(0)!=0x4D1390),int(arg(1)!=0),*state(active)[-2:],0,0])
  elif at==0x616920:
   ground_pointer=arg(0);events.extend([7,*speeds()])
  elif at==0x64B0B8:events.extend([8,*o.read(ground_pointer,'<3I'),uc.reg_read(UC_X86_REG_EAX)&255,0,0])
  elif at==0x64B0DE:low+=1
  elif at==0x6C21E0:promotions.add((arg(0),arg(1)-1))
  else:events.extend([6,int(arg(0)!=0),arg(1),arg(2),arg(3),arg(4),state(active)[3]])
 def allocate(oracle,arg):assert arg(0)==28;events.extend([3,int(allow),0,0,0,0,0]);return CLONE if allow else 0
 def add(oracle,arg):
  nonlocal added
  added+=1;events.extend([4,arg(1),arg(2),*state(active)[-2:],0,0]);return ANIM
 o.service(0x61A5A0,allocate);o.service(0x4D3AA0,add)
 for at in (0x571B70,0x571A00,0x4CEBE0,0x616920,0x6D56C0,0x6F0190,0x64B0DE,0x6C21E0,0x64B0B8):o.uc.hook_add(UC_HOOK_CODE,observe,begin=at,end=at)
 with Fixture(args.fixture) as f:
  for i in range(2560):
   op=i%8 if i<2048 else 5;n=i//8
   target,utility,anim,finished,allow=[bool(rng.randrange(2)) for _ in range(5)]
   if op in (3,5):target=True
   door=rng.choice([8,9,10,11]) if op>=3 else rng.choice([8,11,-1,-2147483648,2147483647])
   priority=rng.choice([-2147483648,-1,0,1,2,2147483647]);base=rng.choice([0,5]);ground=rng.randrange(2)
   z=rng.choice([0,1,2,from_bits(0x3FFFFFFF),from_bits(0x40000001),3,10])
   pedtype=rng.choice([0,1,4]);engine=rng.choice([0,224,225,255]);status=rng.choice([0,1,2,3,4,255])
   lock=rng.choice([0,6,-1,2147483647]);fire=rng.randrange(2);disabled=rng.choice([0,0,-1,1,-32768]);mode=rng.choice([0,1,2,3,-1])
   buttons=[0]*8
   channel=rng.randrange(9)
   if channel<8:buttons[channel]=rng.choice([-128,1,256])
   first,second,flags=rng.randrange(256),rng.randrange(256),rng.getrandbits(32);special=rng.getrandbits(32)
   if i>=2048:
    q=i-2048;target=True;anim=False;finished=False;base=0;pedtype=[0,1,4][(q//32)%3];ground=1;z=2
    disabled=-1 if q&1 else 0;lock=6 if q&2 else 0;fire=int(bool(q&4));engine=225 if q&8 else 224;buttons=[int(bool(q&16))]+[0]*7
   speed=[bits(rng.choice([0,-0.0,1,-1,10000000])) for _ in range(6)];static=rng.randrange(256)
   delta=rng.getrandbits(32);time=bits(rng.choice([0,0.5,1,-1]))
   for at,size in ((CAR,0x1200),(PED,0x1000),(HAND,0x100),(ANIM,0x100),(PMAT,0x100)):o.zero(at,size)
   o.zero(PAD,0x268)
   o.write(CAR,'<I',VT);o.write(CAR+0x36,'<B',2);o.write(CAR+0x384,'<I',HAND);o.write(CAR+0x590,'<i',base)
   o.write(CAR+0x44,'<6I',*speed);o.write(CAR+0xB8,'<B',static);o.write(CAR+0x4F8,'<i',lock);o.write(CAR+0x490,'<I',UTILITY if fire else 0)
   o.write(CAR+0x5A4,'<B',engine);o.write(CAR+0x5A9,'<6B',*[status]*6)
   o.write(VT+0x70,'<I',0x6D56C0 if base==0 else 0x6F0190);o.write(VT+0x98,'<I',0x6A2330);o.write(VT+0x6C,'<I',0x6A6AE0)
   o.write(PED+0x14,'<I',PMAT);o.write(PMAT+0x30,'<fff',0,0,z);o.write(PED+0x598,'<i',pedtype)
   selected=PAD+(0x134 if pedtype==1 else 0)
   for offset,value in zip((0,2,8,12,16,18,20,22),buttons):o.write(selected+offset,'<h',value)
   o.write(selected+0x10A,'<h',mode);o.write(selected+0x10E,'<h',disabled)
   o.write(0xB7D0B8+(60*120+60)*8,'<I',NODE if ground else 0)
   o.write(0xC1CDC0,'<BBHII',first,second,0,flags,special)
   o.write(0xC1CDC0+0x20,'<8f',*([0.25]*4+[0.75]*4))
   o.write(ANIM+0x1C,'<II',delta,time);o.write(ANIM+0x34,'<II',0x646680,TASK)
   for at in (TASK,CLONE):o.uc.mem_write(at,rng.randbytes(64))
   o.write(TASK,'<II',0x86ED2C,PED);o.write(TASK+8,'<B',int(finished));o.write(TASK+0xC,'<IIiI',ANIM if anim else 0,CAR if target else 0,door,UTILITY if utility else 0)
   for k in range(4):o.write(REFS+k*8,'<II',REFS+(k+1)*8 if k<3 else 0,0)
   o.write(0xBA1768,'<I',REFS)
   if target and op!=0:o.call(0x571B70,TASK+0x10,this=CAR)
   before=bytes(o.uc.mem_read(TASK,28));events.clear();active=TASK;out=TASK;result=0;computed=[0,0];before_low=low;before_added=added
   if op==0:result=o.call(0x6464F0,CAR if target else 0,door,UTILITY if utility else 0,this=TASK)
   elif op==1:
    out=active=CLONE;result=o.call(0x649B60,this=TASK);assert bytes(o.uc.mem_read(TASK,28))==before
   elif op==2:o.call(0x646570,this=TASK)
   elif op==3:o.call(0x646600,OUT,OUT+4,this=TASK);computed=list(o.read(OUT,'<II'))
   elif op==4:result=o.call(0x64B020,PED,priority,0,this=TASK)&255
   elif op==5:o.call(0x64B080,PED,this=TASK)
   elif op==6:result=o.call(0x64DA90,PED,this=TASK)&255
   else:o.call(0x646680,UTILITY,TASK)
   for e in range(0,len(events),7):
    if events[e]==8:
     road_z=from_bits(events[e+3]);cutoff=z-1.0
     relation=-1 if road_z<cutoff else 1 if road_z>cutoff else 0
     ground_boundaries.add((relation,low>before_low))
   if i>=2048:
    control=bool(buttons[0]);is_player=pedtype in (0,1)
    expected=is_player and ((disabled==0 and lock!=6 and control) or bool(fire) or engine>=225)
    assert (added>before_added)==(not expected),(i,pedtype,disabled,lock,fire,engine,control)
    gates.add((pedtype,disabled!=0,lock==6,bool(fire),engine>=225,control))
   present=bool(result) if op<2 else True;fields=state(out) if present else [0]*5
   callback=int(o.read(ANIM+0x34,'<I')[0]!=0x4D1390)
   resolve=n%7==0
   if resolve:o.call(0x571A40,this=CAR)
   head=o.read(CAR+0x24,'<I')[0];refs=0
   while head:refs+=1;assert refs<=2;head=o.read(head,'<I')[0]
   free=o.read(0xBA1768,'<I')[0];count=0
   while free:count+=1;assert count<=4;free=o.read(free,'<I')[0]
   assert refs+count==4
   f.emit('C',op,int(target),door,int(utility),int(anim),int(finished),int(allow),priority,base,ground,bits(z),pedtype,engine,status,lock,fire,disabled,mode,*buttons,first,second,flags,special,*speed,static,delta,time,
    int(bool(result)) if op<2 else result,o.call(0x646560,this=TASK),*fields,*computed,*speeds(),o.read(CAR+0xB8,'<B')[0],o.read(ANIM+0x1C,'<I')[0],callback,*o.read(CAR+0x5A9,'<6B'),int(resolve),int(o.read(TASK+0x10,'<I')[0]!=0),int(o.read(CLONE+0x10,'<I')[0]!=0) if op==1 and present else 0,refs,len(events)//7,*events)
 assert low>20 and added>20,(low,added)
 assert {(-1,True),(0,False),(1,False)} <= ground_boundaries,ground_boundaries
 assert len(gates)==3*2**5,gates
 assert promotions=={(d,s) for d in (8,9,10,11) for s in (0,2)},promotions
 print(f'car_close_outside: 2560 cases, 8 functions; real ground/pad/door/damage/refs, low-ground={low}, AddAnimation={added}')

if __name__=='__main__':main()
