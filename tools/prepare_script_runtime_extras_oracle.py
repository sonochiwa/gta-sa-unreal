"""Script runtime extras: original functions over synthetic resources and host boundaries.
Includes named-brain wrappers and real streamed-script start; no game content is copied.
"""
import itertools
import random
from exe_oracle import ExeOracle,Fixture,oracle_arguments,bits
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX
R,E,M,NAME1,NAME2=0x2010000,0x2020000,0x2030000,0x2040000,0x2040100

def main():
 args=oracle_arguments(__doc__);o=ExeOracle(args.exe);o.skip(0xCB73F2,2);events=[];find_results=[False,False];find_calls=0;actual=-1;within=False
 def modify(oracle,arg):events.extend([arg(0)&65535,arg(1)])
 def find(oracle,arg):
  nonlocal find_calls
  assert arg(0)==7;events.extend([7,0 if arg(1)==NAME1 else 1]);value=find_results[find_calls];find_calls+=1;return int(value)
 def resolve(oracle,arg):assert arg(1)==2;events.extend([1,arg(0),arg(1)]);return actual
 def point(oracle,arg):events.extend([3,*o.read(arg(0),'<3I'),arg(1)]);return int(within)
 o.service(0x55D090,modify);o.service(0x49AE70,find);o.service(0x4839A0,resolve);o.service(0x493280,point)
 o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u:events.extend([2,1]),begin=0x156C016,end=0x156C016)
 o.uc.mem_write(NAME1,b'parent\0');o.uc.mem_write(NAME2,b'child\0');rng=random.Random(args.seed)
 with Fixture(args.fixture) as f:
  for case in range(600):
   entries=[[rng.randrange(-2,5),rng.randrange(4),rng.choice([0,1,2,65535])] for _ in range(75)]
   index=rng.randrange(-2,5);typ=rng.choice([0,1,2,65535,65536,0xFFFFFFFF]);owner=rng.randrange(4)
   if case%10==0:entries=[[index,owner,typ&65535] for _ in range(75)]
   if case%10==1:entries=[[-1,0,0] for _ in range(75)]
   for op,address in enumerate([0x470480,0x4704B0,0x470510,0x470620]):
    for i,(idx,who,t) in enumerate(entries):o.write(R+12*i,'<iIHH',idx,who,t,0xABCD)
    callargs=[] if op==0 else [index,typ,owner] if op in [1,2] else [index,typ]
    result=o.call(address,*callargs,this=R)&255 if op in [2,3] else (o.call(address,*callargs,this=R) and 0)
    out=[]
    for i in range(75):
     idx,who,t,padding=o.read(R+12*i,'<iIHH');assert padding==0xABCD;out.extend([idx,who,t])
    f.emit('R',op,index,typ,owner,*[x for e in entries for x in e],result,*out)
  for stat,change in itertools.product([-2,-1,0,21,66,80,349,65535,65536],[-2147483648,-214748365,-1,0,1,214748364,214748365,2147483647]):
   events.clear();o.call(0x49AFD0,stat,change);f.emit('S',stat,change,len(events),*events)
  for first,second in itertools.product([False,True],repeat=2):
   find_results=[first,second];find_calls=0;events.clear();value=o.call(0x49AF90,7,NAME1,NAME2)&255;f.emit('F',int(first),int(second),value,len(events),*events)
  for property in [0,1,0x7FFFFFFF,0x80000000,0xFFFFFFFF,*[rng.getrandbits(32) for _ in range(200)]]:
   o.call(0x49B1F0,property);f.emit('P',property,*o.read(0xA97294,'<I'))
  for actual,matrix,within in itertools.product([-1,-2147483648,0,1,31,2147483647],[False,True],[False,True]):
   position=[rng.getrandbits(32) for _ in range(3)];o.write(E+20,'<I',M if matrix else 0);o.write(M+48 if matrix else E+4,'<3I',*position)
   events.clear();value=o.call(0x493900,0x12345678,E)&255;f.emit('L',actual,int(matrix),int(within),*position,value,len(events),*events)
  brain_cases(o,f,rng)
def brain_cases(o,f,rng):
 B,WAIT,STREAM=0xA90CF0,0xA476B0,0xA47B60
 PED,OBJ,POOLP,POOLO,IDP,IDO,SCRIPT,MEM,NAME=0x2050000,0x2060000,0x2070000,0x2070100,0x2070200,0x2070300,0x2080000,0x2090000,0x20A0000
 trace=[];started=-1;rewrite=False;target=0
 def compare(oracle,arg):
  a=bytes(o.uc.mem_read(arg(0),32)).split(b'\0')[0].lower();b=bytes(o.uc.mem_read(arg(1),32)).split(b'\0')[0].lower();return (a>b)-(a<b)
 def request(oracle,arg):
  index=arg(0)-0x6676;trace.extend([1,index,arg(1)])
  if rewrite:o.write(B+target*20,'<h',3)
 def mark(oracle,arg):trace.extend([2,arg(0)-0x6676])
 def new_script(oracle,arg):
  nonlocal started
  started=(arg(0)-MEM)//32;assert 0<=started<8;o.zero(SCRIPT,0xE0);return SCRIPT
 o.service(0x8229B6,compare);o.service(0x4087E0,request);o.service(0x409C90,mark);o.service(0x464C20,new_script)
 o.service(0x571B70,lambda oracle,arg:None,pop=4);o.service(0x571A00,lambda oracle,arg:None,pop=4)
 o.write(0xB74490,'<I',POOLP);o.write(0xB7449C,'<I',POOLO)
 o.write(POOLP,'<IIii',PED,IDP,1,-1);o.write(POOLO,'<IIii',OBJ,IDO,1,-1);o.write(IDP,'<B',1);o.write(IDO,'<B',1)
 for case in range(1600):
  op=case%5;kind=[0,1,3,5][(case//5)%4] if op==4 else 5;mode=(case//20)%4;loaded=(case//80)%2;flags=(case//160)%4
  active=case%7!=0;created=case%3!=0;users=[0,1,252,253,254,255][(case//7)%6];missing=case%11==0;rewrite=op==0 and case%13==0;target=1 if mode==2 else 0
  if op==3 and not loaded and not flags and not missing and mode:loaded=1
  o.zero(PED,0x800);o.zero(OBJ,0x800);o.write(PED+0x474,'<I',flags<<23);o.write(PED+0x794,'<h',-1);o.write(OBJ+0x140,'<I',flags<<20);o.write(OBJ+0x168,'<h',-1)
  for i in range(70):o.write(B+i*20,'<hbbB3xf8s',-1,-1,-1,1,5.0,bytes(8))
  for i in range(2):
   name=b'WRONG' if mode==0 or (mode==1 and i==1) else b'TEST';attach=(kind+1)%6 if mode==2 and i==0 else kind
   o.write(B+i*20,'<hbbB3xf8s',2+i,attach,-1,int(active),5.0,name)
  for i in range(150):o.write(WAIT+i*8,'<IhH',0,-1,0)
  for i in range(8):o.write(STREAM+32*i,'<IB',MEM+i*32 if loaded else 0,(users+i)&255);o.write(0x964E08+i*20,'<B',loaded)
  o.uc.mem_write(NAME,(b'missing' if missing else b'tEsT')+b'\0');trace.clear();started=-1
  callargs=[NAME] if op<3 else [NAME,PED,int(created)] if op==3 else [NAME,OBJ if kind==1 else PED,kind]
  value=o.call([0x46AA80,0x46AAE0,0x46AB20,0x46B390,0x46CED0][op],*callargs,this=B)&255 if op==2 else (o.call([0x46AA80,0x46AAE0,0x46AB20,0x46B390,0x46CED0][op],*callargs,this=B) and 0)
  out=[value,*[o.read(STREAM+i*32+4,'<B')[0] for i in range(8)],o.read(B,'<h')[0],o.read(B+20,'<h')[0]]
  pf=o.read(PED+0x474,'<I')[0];out += [(pf>>23)&1,(pf>>24)&1,*o.read(PED+0x794,'<h'),(o.read(OBJ+0x140,'<I')[0]>>20)&3,*o.read(OBJ+0x168,'<h')]
  waiting=[]
  for i in range(150):
   entity,brain=o.read(WAIT+i*8,'<Ih')
   if entity:waiting.extend([i,int(entity==OBJ),1,brain])
  out += [len(waiting)//4,*waiting,int(started!=-1)]
  if started!=-1:out += [started,*o.read(SCRIPT+0xC9,'<b'),*o.read(SCRIPT+0x3C,'<2i')]
  f.emit('B',op,kind,mode,int(loaded),flags,int(active),int(created),users,int(missing),int(rewrite),*out,len(trace),*trace)

if __name__=='__main__':main()
