"""Decision primitives and maker lifecycle against GTA SA 1.0 US, synthetic tables."""
import random
import re
from exe_oracle import ExeOracle,Fixture,oracle_arguments,bits,s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP,UC_X86_REG_EBX
M,D,S,P,F=0x2010000,0x2020000,0x2020100,0x2030000,0x2030100

def main():
 args=oracle_arguments(__doc__);o=ExeOracle(args.exe);rng=random.Random(args.seed)
 def write_dec(a,d):o.write(a,'<6i24B12B',*d)
 def read_dec(a):return list(o.read(a,'<6i24B12B'))
 def decision(case):
  tasks=[rng.choice([-1,200,600]) for _ in range(6)];probs=[rng.randrange(256) for _ in range(24)];flags=[rng.randrange(2) for _ in range(12)]
  if case%4==0:tasks=[-1]*6;probs=[0]*24;flags=[0]*12
  if case%4==1:tasks=[200]*6
  if case%4==2:
   slot=case%6;tasks[slot]=-1;probs[4*slot:4*slot+4]=[0]*4;flags[2*slot:2*slot+2]=[0]*2
  return tasks+probs+flags
 with Fixture(args.fixture) as f:
  for case in range(512):
   state=decision(case);source=decision(case+1);alias=case%2;task=rng.choice([-2147483648,-1,0,200,32768,2147483647])
   ps=[rng.getrandbits(32) for _ in range(4)] if case>=40 else [bits(x) for x in [case/4-5,-1.9,256.75,float('nan')]]
   flags=[rng.choice([-2147483648,-1,0,1,256,2147483647]) for _ in range(2)]
   for op,address in enumerate([0x600530,0x6040C0,0x6006B0,0x600600,0x600710]):
    write_dec(D,state);write_dec(S,source);o.write(P,'<4I',*ps);o.write(F,'<2i',*flags)
    callargs=[] if op in [0,1,4] else [D if alias else S] if op==2 else [task,P,F]
    result=o.call(address,*callargs,this=D)&255 if op==4 else (o.call(address,*callargs,this=D) and 0)
    f.emit('D',op,alias,task,*ps,*flags,*state,*source,result,*read_dec(D))
  for op,address in [(0,0x604490),(1,0x6044C0)]:
   for case in range(128):
    state=decision(case);ps=[bits(x) for x in [12.5,-1.5,256.0,99.9]];flags=[case%3-1,case%2]
    o.zero(M,0xF1C0);o.write(M+0xC034+7*4,'<i',9);a=M+4+(3*41+9)*60;write_dec(a,state);o.write(P,'<4I',*ps);o.write(F,'<2i',*flags)
    o.call(address,*([3,7] if op==0 else [3,7,900,P,F]),this=M)
    f.emit('E',op,*state,*ps,*flags,*read_dec(a))
  for seed in [0,1,0xFFFFFFFF,0xA5A5A5A5]:
   o.uc.mem_write(D,seed.to_bytes(4,'little')*(41*60//4));o.call(0x4650A0,this=D)
   f.emit('K',seed,*[v for i in range(41) for v in read_dec(D+60*i)])
  catalog_cases(o,f,rng,write_dec,read_dec,decision)
def catalog_cases(o,f,rng,write_dec,read_dec,decision):
 ACTIVE,TYPES,REFS,INSTANCE=0xC0B01C,0xC0AFE0,0xC0AFF4,0xC0B030
 PED,INTEL,STATS,POOL,FLAGS,GROUP=0x2040000,0x2050000,0x2060000,0x2070000,0x2071000,0x2080000
 NAMES,OUTPUT,FILENAME=0x20E0000,0x20E1000,0x20E2000
 trace=[];allocate_ok=True;seed=0;mutate=False;current_lines=[];line_at=0;missing=''
 files=['RANDOM.ped','m_norm.ped','m_plyr.ped','RANDOM.grp','MISSION.grp','GangMbr.ped','Cop.ped','R_Norm.ped','R_Tough.ped','R_Weak.ped','Fireman.ped','m_empty.ped','Indoors.ped','RANDOM2.grp','SYNTH.ped']
 def string(a):return bytes(o.uc.mem_read(a,512)).split(bytes([0]))[0].decode('ascii')
 def allocate(oracle,arg):assert arg(0)==0xF1C0;trace.append(3);return M if allocate_ok else 0
 def meta():return [*o.read(M,'<i'),*o.read(ACTIVE,'<20B'),*o.read(TYPES,'<20B'),*o.read(REFS,'<20H')]
 def setup(mask=0,count=None):
  o.zero(M,0xF1C0);o.write(INSTANCE,'<I',M);o.write(M,'<i',mask.bit_count() if count is None else count)
  o.write(ACTIVE,'<20B',*[(mask>>i)&1 for i in range(20)]);o.write(TYPES,'<20B',*[i%3 for i in range(20)]);o.write(REFS,'<20H',*[100+i for i in range(20)])
  o.write(M+0xC034+7*4,'<i',9)
 def setter(uc,a,z,u):
  slot=uc.reg_read(UC_X86_REG_EBX);value=s32(o.read(uc.reg_read(UC_X86_REG_ESP)+4,'<I')[0]);this=uc.reg_read(UC_X86_REG_ECX)
  handle=(this-INTEL)//0x400+1 if a==0x600B50 else 100+(this-0xC09950)//0x2D4
  trace.extend([1 if a==0x600B50 else 2,handle,value,slot,o.read(ACTIVE+slot,'<B')[0],o.read(TYPES+slot,'<B')[0],o.read(M,'<i')[0]])
  if mutate:o.write(M,'<I',(o.read(M,'<I')[0]+3)&0xFFFFFFFF)
 def random_number(oracle,arg):
  nonlocal seed
  seed=(seed*214013+2531011)&0xFFFFFFFF;return (seed>>16)&32767
 def sprintf(oracle,arg):
  text=string(arg(1)).encode('ascii');o.uc.mem_write(arg(0),text+bytes([0]));return len(text)
 def open_file(oracle,arg):
  nonlocal current_lines,line_at
  name=string(arg(0));assert name in files;index=files.index(name);trace.extend([4,index]);line_at=0
  numbers=[7,6]
  for i in range(6):numbers += [1000+100*index+i,20+i,40+i,10+i,30+i,i%2,1,0,0,0,0,0,0]
  current_lines=['header',' '.join(map(str,numbers))];return 0 if name==missing else 7
 def read_line(oracle,arg):
  nonlocal line_at
  assert arg(0)==7
  if line_at==len(current_lines):return 0
  text=current_lines[line_at].encode('ascii');line_at+=1;o.uc.mem_write(arg(1),text+bytes([0]));return 1
 def scan(oracle,arg):
  tokens=string(arg(0)).split();formats=re.findall(r'%([df])',string(arg(1)));assert len(tokens)==len(formats)==80
  for i,(token,fmt) in enumerate(zip(tokens,formats)):o.write(arg(i+2),'<i' if fmt=='d' else '<f',int(token) if fmt=='d' else float(token))
  return 80
 o.service(0x82119A,allocate);o.service(0x821B1E,random_number);o.service(0x821BB5,sprintf)
 o.service(0x5387D0,lambda oracle,arg:None);o.service(0x538900,open_file);o.service(0x5389B0,read_line);o.service(0x5389D0,lambda oracle,arg:None);o.service(0x8220AD,scan)
 o.service(0x600840,lambda oracle,arg:None)
 for a in [0x600B50,0x5F7340]:o.uc.hook_add(UC_HOOK_CODE,setter,begin=a,end=a)
 for existing in [False,True]:
  for allocate_ok in [False,True]:
   setup(0x55555,17);o.write(INSTANCE,'<I',M if existing else 0);trace.clear();value=o.call(0x4684F0)
   f.emit('I',int(existing),int(allocate_ok),int(value==M),*meta(),len(trace),*trace)
 for case in range(360):
  index=case%20;op=(case//20)%3;mask=rng.getrandbits(20);count=mask.bit_count();typ=[0,1,7][case%3];mutate=case%2!=0;setup(mask,count);o.write(TYPES+index,'<B',typ)
  peds=[];groups=[]
  o.write(0xB74490,'<I',POOL);o.write(POOL,'<IIii',PED,FLAGS,3,-1)
  for i in range(3):
   present=bool(rng.randrange(2));current=rng.choice([index,index+1,0]);default=rng.choice([-2,-1,0,7,10,19]);peds += [int(present),current,default]
   o.zero(PED+i*0x7C4,0x7C4);o.write(PED+i*0x7C4+0x47C,'<I',INTEL+i*0x400);o.write(PED+i*0x7C4+0x59C,'<I',STATS+i*0x100);o.write(INTEL+i*0x400+0xB4,'<ii',current,31+i);o.write(STATS+i*0x100+0x32,'<b',default);o.write(FLAGS+i,'<B',0 if present else 0x80)
  for i in range(8):
   active=bool(rng.randrange(2));current=rng.choice([index,index+1,-1]);groups += [int(active),current];o.write(0xC098E0+i,'<B',int(active));o.write(0xC09950+i*0x2D4+0x298,'<i',current)
  trace.clear();o.call([0x6043A0,0x607A70,0x607D00][op],*([index] if op<2 else []),this=M)
  out=meta()+[v for i in range(3) for v in o.read(INTEL+i*0x400+0xB4,'<2i')]+[o.read(0xC09950+i*0x2D4+0x298,'<i')[0] for i in range(8)]
  f.emit('R',op,index,mask,count,typ,int(mutate),*peds,*groups,*out,len(trace),*trace)
 for case in range(512):
  typ=[-1,2,15][case%3];created=[0,1,2][(case//3)%3];source=case%4;inside=(case//4)%2;avoid=[-1,200,600,700][case%4];seek=[-1,600,200][case%3];seed=rng.getrandbits(32);initial_seed=seed;d=decision(case)
  setup();o.write(GROUP+0x2C8,'<i',typ);o.write(GROUP+0x2D0,'<B',created)
  base=M+0xE824 if typ==-1 and created==1 else M+0xDE88 if typ==-1 else M+4+typ*41*60;write_dec(base+9*60,d)
  value=o.call(0x606F80,GROUP,7,source,inside,avoid,-1,-1,seek,this=M)
  f.emit('G',typ,created,source,inside,avoid,seek,initial_seed,*d,s32(value),seed)
 for i in range(8):
  text=('SYNTH'+str(i)).encode('ascii');o.uc.mem_write(NAMES+i*64,text+bytes([0]));o.write(0x8D2364+i*4,'<I',NAMES+i*64)
  o.call(0x600860,i,OUTPUT);text=string(OUTPUT).encode('ascii');f.emit('N',i,len(text),*text)
 missing=''
 for case in range(64):
  mask=[0,0x7FFF,0xFFFFF,0xAAAAA][case%4];typ=[0,1,7,255][case%4];mission=case%2;missing='SYNTH.ped' if case%3==0 else '';setup(mask);trace.clear();o.uc.mem_write(FILENAME,b'SYNTH.ped'+bytes([0]))
  value=s32(o.call(0x607D30,FILENAME,typ,mission))
  maker=M+4+value*41*60 if value>=0 else None
  f.emit('F',mask,typ,mission,int(bool(missing)),value,*meta(),*[v for i in range(41) for v in read_dec(maker+i*60)] if maker else [],len(trace),*trace)
 for absent in ['', 'RANDOM.grp','Cop.ped']:
  missing=absent;setup();o.call(0x4650F0,this=M);o.write(M+0xC034+7*4,'<i',9);trace.clear();o.call(0x5BF400)
  all_makers=[M+4+i*41*60 for i in range(20)]+[M+x for x in [0xC1B4,0xCB50,0xD4EC,0xDE88,0xE824]]
  f.emit('Z',0 if not absent else files.index(absent)+1,*meta(),*[v for base in all_makers for i in range(41) for v in read_dec(base+i*60)],len(trace),*trace)

if __name__=='__main__':main()
