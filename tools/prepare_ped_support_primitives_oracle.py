"""Ped support rows, reference lifecycle, cover occupancy, gang selection and motion streaming."""
import random
from exe_oracle import ExeOracle, Fixture, oracle_arguments, bits
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP

OBJ=ExeOracle.DATA; ENT=OBJ+0x1000; REFS=OBJ+0x5000; OUT=OBJ+0x6000

def main():
 args=oracle_arguments(__doc__,seed=2);o=ExeOracle(args.exe);rng=random.Random(args.seed)
 trace=[];slots={}
 def handle(p): return (p-ENT)//0x100 if p else 0
 def observe(uc,address,size,user):
  p=uc.reg_read(UC_X86_REG_ECX);sp=uc.reg_read(UC_X86_REG_ESP);field=o.read(sp+4,'<I')[0]
  trace.extend([1 if address==0x571B70 else 2,handle(p),slots[field],handle(o.read(field,'<I')[0])])
 for address in (0x571B70,0x571A00): o.uc.hook_add(UC_HOOK_CODE,observe,begin=address,end=address)
 def reset_refs(fields):
  slots.clear();slots.update({field:i for i,field in enumerate(fields)})
  for i in range(1,4):
   o.zero(ENT+i*0x100,0x100);o.write(ENT+i*0x100+0x36,'<B',3)
  for i in range(64):o.write(REFS+i*8,'<II',REFS+(i+1)*8 if i<63 else 0,0)
  o.write(0xBA1768,'<I',REFS);trace.clear()
 def install(fields,values):
  for field,value in zip(fields,values):
   p=ENT+value*0x100 if value else 0;o.write(field,'<I',p)
   if p:o.call(0x571B70,field,this=p)
  trace.clear()
 def active():
  result=[]
  for i in range(1,4):
   count=0;p=o.read(ENT+i*0x100+0x24,'<I')[0]
   while p:count+=1;p=o.read(p,'<I')[0];assert count<=64
   result.append(count)
  return result
 def snapshot(fields):return [handle(o.read(field,'<I')[0]) for field in fields]
 with Fixture(args.fixture) as f:
  for case in range(256):
   masks=[rng.getrandbits(32) for _ in range(5)];kind=case%5;mask=rng.getrandbits(32);op=case%4
   o.write(OBJ,'<5I',*masks)
   if op==0:o.call(0x608960,kind,mask,this=OBJ)
   if op==1:o.call(0x608980,kind,mask,this=OBJ)
   if op==2:o.call(0x6089A0,kind,this=OBJ)
   if op==3:o.call(0x608AE0,this=OBJ)
   f.emit('A',op,kind,mask,*masks,*o.read(OBJ,'<5I'),o.call(0x608970,kind,this=OBJ))
  for case in range(256):
   typ=[-128,-1,0,1,2,3,127][case%7];initial=[rng.randrange(4),rng.randrange(4)]
   ped=case%4;op=(case//4)%2;fields=[OBJ+0x14,OBJ+0x18]
   reset_refs(fields);o.write(OBJ,'<b',typ);install(fields,initial)
   before=o.call(0x698E70,this=OBJ)&255
   o.call(0x698EB0 if op==0 else 0x698EF0,ENT+ped*0x100 if ped else 0,this=OBJ)
   after=o.call(0x698E70,this=OBJ)&255
   f.emit('C',typ,*initial,ped,op,before,after,*snapshot(fields),*active(),len(trace),*trace)
  for case in range(128):
   o.uc.mem_write(OBJ,bytes([0xA5])*0x50);o.call(0x5FF990,this=OBJ)
   fields=[OBJ+0xC+i*4 for i in range(16)]+[OBJ+0x4C]
   ctor=[*o.read(OBJ+4,'<ii'),*snapshot(fields)]
   values=[rng.randrange(4) for _ in fields];start=rng.randrange(-1000,1000);period=rng.randrange(-1000,1000);destroy=case%2
   reset_refs(fields);install(fields,values);o.write(OBJ+4,'<ii',start,period)
   o.call(0x603480 if destroy else 0x5FF9D0,this=OBJ)
   expected=[*o.read(OBJ+4,'<ii'),*snapshot(fields),*active(),len(trace),*trace]
   trace.clear();o.call(0x5FF9D0,this=OBJ);assert not trace
   f.emit('S',destroy,start,period,*values,*ctor,*expected)
  for case in range(256):
   gang=case%10;group=30+(case%5);count=case%22;models=[rng.randrange(1,64) for _ in range(count)];states=[rng.randrange(4) for _ in range(64)]
   cursor=rng.randrange(-1,22);model=-777
   o.write(0x8D2618+gang*12,'<i',group);o.write(0xC0ECC0+group*2,'<h',count)
   for i,m in enumerate(models):o.write(0xC0F358+(group*21+i)*2,'<H',m)
   for i,state in enumerate(states):o.write(0x8E4CD0+i*20,'<B',state)
   o.write(0x96ABD4,'<i',cursor);o.write(OUT,'<i',model)
   any_loaded=o.call(0x4439D0,gang)&255;found=o.call(0x443A20,gang,OUT)&255
   f.emit('G',count,cursor,model,*models,*states,any_loaded,found,o.read(0x96ABD4,'<i')[0],o.read(OUT,'<i')[0])
  stream=[]
  def request(oracle,arg):stream.extend([1,arg(0),arg(1)])
  def deletable(oracle,arg):stream.extend([2,arg(0),0])
  o.service(0x4087E0,request);o.service(0x409C10,deletable)
  # Native block lookup runs; the CRT stricmp boundary otherwise initializes
  # the Windows locale through an unavailable ntdll import. Names here are ASCII.
  def stricmp(oracle,arg):
   def string(p):
    out=bytearray()
    while True:
     c=o.read(p,'<B')[0];p+=1
     if not c:return bytes(out).lower()
     out.append(c)
   a,b=string(arg(0)),string(arg(1));return (a>b)-(a<b)
  o.service(0x8229B6,stricmp)
  for case in range(128):
   names=['ped']+[['other','fat','muscular'],['MUSCULAR','other','FAT'],['other'],[]][case%4]
   o.write(0xB4EA30,'<i',len(names));o.zero(0xB5D4A0,0x100)
   for i,name in enumerate(names):o.uc.mem_write(0xB5D4A0+i*32,name.encode()+b'\0')
   fat=[0.,500.,500.0001,501.,1000.,-1.,999.][(case//4)%7];muscle=[0.,500.,500.0001,501.,1000.,-1.,999.][(case//28)%7]
   o.write(0xB79380+21*4,'<f',fat);o.write(0xB79380+23*4,'<f',muscle)
   stream.clear();o.call(0x5A8120)
   f.emit('M',case%4,bits(fat),bits(muscle),len(stream),*stream)

if __name__=='__main__':main()
