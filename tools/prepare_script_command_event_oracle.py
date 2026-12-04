"""Script-command event logic with native task type getters and a real task clone."""
import random
from exe_oracle import ExeOracle,Fixture,oracle_arguments

EVENT=ExeOracle.DATA;OTHER=EVENT+0x1000;TASK=EVENT+0x2000;TASK_COPY=EVENT+0x3000
EVENT_COPY=EVENT+0x4000;PED=EVENT+0x5000;VTABLE=EVENT+0x7000;OTHER_VTABLE=EVENT+0x7100

def main():
 args=oracle_arguments(__doc__,seed=287);o=ExeOracle(args.exe);rng=random.Random(args.seed);trace=[];task_ok=True;event_ok=True
 def allocate_task(oracle,arg):
  trace.extend([1,arg(0)]);assert arg(0)==12;return TASK_COPY if task_ok else 0
 def allocate_event(oracle,arg):trace.extend([2,0]);return EVENT_COPY if event_ok else 0
 o.service(0x61A5A0,allocate_task);o.service(0x4B5570,allocate_event)
 getters=[(0x61AA90,401),(0x62FA50,212),(0x6889F0,1304),(0x6348D0,1600),(0x6300B0,217),(0x4746A0,1033)]
 def event_snapshot(p):
  return [o.read(p+4,'<i')[0],o.read(p+8,'<B')[0],o.read(p+12,'<i')[0],int(o.read(p+16,'<I')[0]!=0),o.read(p+20,'<B')[0]]
 with Fixture(args.fixture) as f:
  for case in range(768):
   get_type,typ=getters[case%6];present=(case//6)%2;accept=[0,1,2,255][(case//12)%4];flags=[0,1,2,3,128,255][(case//48)%6]
   priority=rng.randrange(-2147483648,2147483648);time=[-2147483648,-1,0,1,2147483647][case%5];persistent=[0,1,2,255][(case//5)%4]
   state=[-2147483648,-1,0,53,54,55,56,2147483647][(case//20)%8];ped_present=(case//160)%2
   o.zero(TASK,0x100);o.write(VTABLE+16,'<I',get_type);o.write(TASK,'<I',VTABLE);o.write(TASK+12,'<B',flags)
   o.call(0x4B0A00,priority,TASK if present else 0,accept,this=EVENT);ctor=event_snapshot(EVENT)
   o.write(EVENT+4,'<i',time);o.write(EVENT+8,'<B',persistent);o.write(PED+0x530,'<i',state)
   results=[o.call(0x4B0A30,this=EVENT),o.call(0x4B0AB0,PED if ped_present else 0,this=EVENT)&255,
            o.call(0x4B0AF0,PED,this=EVENT)&255,o.call(0x4B0B20,this=EVENT)]
   # Synthetic interface tables point to unchanged native event getter bodies.
   other_type_fn,other_type=[(0x4ADE20,10),(0x4AD910,9),(0x4B0A30,32)][case%3]
   other_accept=(case//3)%2
   o.call(0x4B0A00,0,0,other_accept,this=OTHER)
   o.write(OTHER_VTABLE+4,'<II',other_type_fn,0x4B0B20);o.write(OTHER,'<I',OTHER_VTABLE)
   other_priority=o.call(0x4B0B20,this=OTHER)
   results.append(o.call(0x4B0BA0,OTHER,this=EVENT)&255)
   f.emit('Q',present,typ,flags,priority,accept,time,persistent,ped_present,state,other_type,other_priority,*ctor,*results)
  for case in range(256):
   present=case%2;task_ok=bool((case//2)%2);event_ok=bool((case//4)%2);value=case
   priority=rng.randrange(-2147483648,2147483648);accept=[0,1,2,255][(case//8)%4]
   o.call(0x474620,value,this=TASK);o.call(0x4B0A00,priority,TASK if present else 0,accept,this=EVENT)
   o.write(EVENT+4,'<i',12345);o.write(EVENT+8,'<B',255)
   trace.clear();direct=o.call(0x4B0AA0,this=EVENT)
   direct_state=[int(bool(direct)),o.read(direct+8,'<B')[0] if direct else 0]
   direct_trace=list(trace);trace.clear();cloned=o.call(0x4B6490,this=EVENT)
   # The event allocator failure does not roll back its preceding task clone.
   copied_task=TASK_COPY if present and task_ok else 0
   clone_state=event_snapshot(cloned) if cloned else []
   f.emit('L',present,int(task_ok),int(event_ok),value,priority,accept,*direct_state,len(direct_trace),*direct_trace,
          int(bool(cloned)),*clone_state,int(bool(copied_task)),o.read(copied_task+8,'<B')[0] if copied_task else 0,len(trace),*trace)

if __name__=='__main__':main()
