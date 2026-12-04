"""Ped context events: native reference operations, active-task search and group/player lookup."""
import random
from exe_oracle import ExeOracle,Fixture,oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP

EVENT=ExeOracle.DATA;CLONE=EVENT+0x1000;ENTITY=EVENT+0x3000;REFS=EVENT+0x6000
PED=EVENT+0x7000;GROUP=EVENT+0x8000;INTELLIGENCE=EVENT+0x9000;TASK=EVENT+0xA000;VTABLE=EVENT+0xB000;POSITION=EVENT+0xC000

def main():
 args=oracle_arguments(__doc__,seed=214);o=ExeOracle(args.exe);rng=random.Random(args.seed);trace=[];slots={};allow=True;attempts=0
 def pointer(h):return ENTITY+h*0x100 if h else 0
 def handle(p):return (p-ENTITY)//0x100 if p else 0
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
  counts=[]
  for h in (1,2):
   p=o.read(pointer(h)+0x24,'<I')[0];n=0
   while p:n+=1;p=o.read(p,'<I')[0];assert n<=32
   counts.append(n)
  return counts
 def allocate(oracle,arg):
  nonlocal attempts
  attempts+=1;return CLONE if allow else 0
 o.service(0x4B5570,allocate)
 def response(p):return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],o.read(p+12,'<B')[0],*o.read(p+14,'<hh')]
 def set_response(p,values):
  o.write(p+4,'<i',values[0]);o.write(p+8,'<B',values[1]);o.write(p+12,'<B',values[2]);o.write(p+14,'<hh',*values[3:])
 def dragged(p):return [*response(p),handle(o.read(p+24,'<I')[0]),handle(o.read(p+20,'<I')[0]),o.read(p+28,'<B')[0]]
 states=[-2147483648,-1,0,53,54,55,56,2147483647]
 with Fixture(args.fixture) as f:
  for case in range(256):
   vehicle=case%3;dragging=(case//3)%3;driver=case;allow=bool((case//9)%2)
   lost=(case//18)%3;phase=(case//54)%3;order=(case//162)%2;state=states[case%8]
   leader=(case//8)%3;player=(case//24)%3;player_index=case%2
   mutation=[rng.randrange(-2147483648,2147483648),rng.randrange(256),rng.randrange(256),rng.randrange(-32768,32768),rng.randrange(-32768,32768)]
   reset([EVENT+24,EVENT+20,CLONE+24,CLONE+20]);o.call(0x4AD250,pointer(vehicle),pointer(dragging),driver,this=EVENT);ctor=dragged(EVENT)
   set_response(EVENT,mutation)
   if phase==1 and lost:o.call(0x571A40,this=pointer(lost))
   o.write(PED+0x530,'<i',state);o.write(GROUP+0x28,'<I',pointer(leader));o.write(0xB7CD74,'<B',player_index);o.write(0xB7CD98+player_index*0x190,'<I',pointer(player))
   queries=[o.call(0x4AD2E0,this=EVENT),o.call(0x4AD2F0,this=EVENT),handle(o.call(0x4AD300,this=EVENT)),o.call_float(0x4AD310,this=EVENT),
            o.call(0x4AD3A0,PED,this=EVENT)&255,o.call(0x4AD3C0,GROUP,this=EVENT)&255,o.call(0x4AD320,this=EVENT)]
   clone=o.call(0x4B6DC0,this=EVENT);clone_state=dragged(clone) if clone else []
   if phase==2 and lost:o.call(0x571A40,this=pointer(lost))
   after=[*dragged(EVENT),*(dragged(clone) if clone else []),*active()]
   for p in ((EVENT,clone) if order else (clone,EVENT)):
    if p:o.call(0x4AD330,this=p)
    after.extend(active())
   f.emit('D',vehicle,dragging,driver,int(allow),lost,phase,order,state,leader,player,*mutation,*ctor,*queries,int(bool(clone)),*clone_state,*after,attempts,len(trace),*trace)
  for case in range(128):
   ped=case%3;lost=case%2
   reset([EVENT+12]);o.call(0x6090E0,pointer(ped),this=EVENT)
   ctor=[o.read(EVENT+4,'<i')[0],o.read(EVENT+8,'<B')[0],handle(o.read(EVENT+12,'<I')[0])]
   if lost and ped:o.call(0x571A40,this=pointer(ped))
   after=handle(o.read(EVENT+12,'<I')[0]);o.call(0x609140,this=EVENT)
   f.emit('N',ped,lost,*ctor,after,*active(),len(trace),*trace)
  for case in range(256):
   state=states[case%8];active_task=bool((case//8)%2);allow=bool((case//16)%2);slot=[0,4,5,10][(case//32)%4]
   position=[rng.getrandbits(32) for _ in range(3)];mutation=[rng.randrange(-2147483648,2147483648),rng.randrange(256),rng.randrange(256),rng.randrange(-32768,32768),rng.randrange(-32768,32768)]
   reset([]);o.write(POSITION,'<3I',*position);o.call(0x4B1F10,POSITION,this=EVENT);set_response(EVENT,mutation)
   o.zero(INTELLIGENCE,0x100);o.write(PED+0x47C,'<I',INTELLIGENCE);o.write(PED+0x530,'<i',state)
   o.write(TASK,'<I',VTABLE);o.write(VTABLE+8,'<I',0x43E300);o.write(VTABLE+16,'<I',0x6975E0)
   if active_task:o.write(INTELLIGENCE+4+slot*4,'<I',TASK)
   queries=[o.call(0x4B1F50,this=EVENT),o.call(0x4B1F60,this=EVENT),o.call(0x4B1F70,this=EVENT),o.call(0x4B1F90,PED,this=EVENT)&255,o.call(0x4B1FC0,0,this=EVENT)&255]
   clone=o.call(0x4B7A70,this=EVENT)
   f.emit('F',state,int(active_task),int(allow),*position,*mutation,*queries,int(bool(clone)),*(response(clone)+list(o.read(clone+20,'<3I')) if clone else []),*response(EVENT),*o.read(EVENT+20,'<3I'))
   assert attempts==1
  for case in range(384):
   state=states[case%8];ped_type=[-1,0,1,7][(case//8)%4];present=(case//32)%2
   model=[-32768,-1,0,1,32767,123][case//64]
   step=(model&65535) if (case//8)%2 else ((model+17)&65535)
   step8=((model+19)&65535) if (case//8)%2 else (model&65535)
   if model==123:step,step8=999,1000
   o.write(PED+0x530,'<i',state);o.write(PED+0x598,'<i',ped_type);o.write(PED+0x584,'<I',ENTITY if present else 0);o.write(ENTITY+0x22,'<h',model)
   o.write(0x8CD674,'<H',step);o.write(0x8CD678,'<H',step8)
   f.emit('E',state,ped_type,present,model,step,step8,o.call(0x4B2580,PED,this=EVENT)&255)

if __name__=='__main__':main()
