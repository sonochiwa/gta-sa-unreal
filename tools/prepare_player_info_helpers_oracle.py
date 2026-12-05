"""Run the eleven PlayerInfo entry points on synthetic motion, vehicles and repeat sectors.
The original world scan reset, remote release, Darkel reset and CRT floor bodies execute.
Only reference ownership, HUD rendering and the final vehicle explosion are services.
"""
import math
import random
from exe_oracle import ExeOracle,Fixture,bits,f32,oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_EDI,UC_X86_REG_ESP
PI,PED,VMAT,PMAT,OUT=0x2000000,0x2040000,0x2041000,0x2041100,0x2042000
V1,V2,VT,BLOW=0x2050000,0x2051000,0x20f0000,0x20f0100
P1,P2=0x2060000,0x2061000
HP={0:0,1:V1,2:V2,11:P1,12:P2};HH={v:k for k,v in HP.items()}
OBJ,NODES,MATS=0x2010000,0x2020000,0x2030000
SECTORS,REPEAT=0xb7d0b8,0xb992b8

def main():
    args=oracle_arguments(__doc__,seed=205);o=ExeOracle(args.exe);rng=random.Random(args.seed)
    events=[];clean_clear=register_clear=mutate_remote=False
    def info():return [HH[o.read(PI+0xd8,'<I')[0]],HH[o.read(PI+0xb0,'<I')[0]],o.read(PI+0xdd,'<B')[0]]
    def game():return [o.read(PI+0xdc,'<B')[0],o.read(0x96a8b0,'<B')[0],o.read(0x96a8ac,'<I')[0]]
    def reference(_o,arg):
        assert arg(0)==PI+0xd8
        events.extend([2,*info()])
        if register_clear:o.write(PI+0xd8,'<I',0)
    def clean(_o,arg):
        assert arg(0)==PI+0xd8
        events.extend([1,*info()])
        if clean_clear:o.write(PI+0xd8,'<I',0)
    def blow(_o,arg):
        events.extend([5,HH[o.uc.reg_read(UC_X86_REG_ECX)],HH[arg(0)],arg(1)]);return 0
    o.service(0x571b70,reference,pop=4);o.service(0x571a00,clean,pop=4)
    o.service(0x588be0,lambda _o,a:None);o.service(BLOW,blow,pop=8)
    def observe(uc,address,_size,_user):
        if address==0x43dc10:events.extend([3,*game()])
        elif address==0x45ae80:
            sp=uc.reg_read(UC_X86_REG_ESP);events.extend([4,o.read(sp+4,'<I')[0],*info()])
            if mutate_remote:o.write(PI+0xb0,'<I',V2)
        elif address==0x563470:events.extend([7,o.read(0xb7cd78,'<H')[0]])
        else:
            assert address==0x56ddfc
            sp=uc.reg_read(UC_X86_REG_ESP);x=uc.reg_read(UC_X86_REG_EDI);y=o.read(sp+0x1c,'<i')[0]
            events.extend([8,x&15,y&15])
    for address in (0x43dc10,0x45ae80,0x563470,0x56ddfc):o.uc.hook_add(UC_HOOK_CODE,observe,begin=address,end=address)
    with Fixture(args.fixture) as f:
        for case in range(512):
            o.zero(PI,0x200);o.zero(PED,0x800)
            for v in (V1,V2):o.zero(v,0x800);o.write(v,'<I',VT)
            o.write(VT+0xa4,'<I',BLOW)
            old=case%3;new=(case//3)%3;remote=(case//9)%3;after=[0,1,128,255][case%4]
            clean_clear=case%7==0;register_clear=case%5==0;inside=(case//11)%2;vehicle=(case//13)%3
            player_state=case%256;logic_state=rng.randrange(256);last=rng.getrandbits(32);now=rng.getrandbits(32)
            remove=0x800 if case%7==0 else 0;cause=(case//17)%2;mutate_remote=case%3==0;focus=case%2
            # Extra playing cases exercise the guarded critical-mission path repeatedly.
            if case%9==0:player_state=0
            vectors=[rng.getrandbits(32) for _ in range(12)];matrix=case%4
            inputs=[old,new,remote,after,int(clean_clear),int(register_clear),inside,vehicle,player_state,logic_state,last,now,
                    remove,cause,int(mutate_remote),focus,*vectors,matrix]
            o.write(PI,'<I',PED);o.write(PI+0xb0,'<I',HP[remote]);o.write(PI+0xd8,'<IBB',HP[old],player_state,after)
            o.write(PED+0x46c,'<I',inside*0x100);o.write(PED+0x58c,'<I',HP[vehicle])
            o.write(PED+4,'<3I',*vectors[0:3]);o.write(V1+4,'<3I',*vectors[3:6]);o.write(V2+4,'<3I',*vectors[3:6])
            o.write(PED+0x44,'<3I',*vectors[6:9]);o.write(V1+0x44,'<3I',*vectors[9:12]);o.write(V2+0x44,'<3I',*vectors[9:12])
            for address,mat,pos,flag in ((PED,PMAT,vectors[:3],1),(V1,VMAT,vectors[3:6],2),(V2,VMAT,vectors[3:6],2)):
                if matrix&flag:
                    o.write(address+20,'<I',mat);o.write(mat+0x30,'<3I',*pos);o.write(address+4,'<3I',bits(99.),bits(88.),bits(77.))
            for address in (V1,V2):o.write(address+0x1c,'<I',remove)
            o.write(0x96a8b0,'<B',logic_state);o.write(0x96a8ac,'<I',last);o.write(0xb7cb84,'<I',now)
            o.write(0x96a704,'<H',0) # native Darkel reset still clears the HUD; no active frenzy
            o.write(0xb7cd74,'<B',focus)
            for idx,player in enumerate((P1,P2)):
                o.write(0xb7cd98+idx*0x190,'<I',player);o.write(0xb7ce48+idx*0x190,'<I',V1)
            events.clear();o.call(0x56da80,HP[new],this=PI);out=[info()[0],o.call(0x56dab0,this=PI)&255]
            o.call(0x56df50,OUT,this=PI);out.extend(o.read(OUT,'<3I'))
            o.call(0x56dfb0,OUT,this=PI);out.extend(o.read(OUT,'<3I'))
            out.extend(o.call(address,this=PI)&255 for address in (0x56e550,0x56e560,0x56e570))
            o.call(0x56e830,this=PI);out.extend(game());o.call(0x56e860,HP[new],this=PI)
            o.call(0x56ea30,cause,this=PI);out.extend(info())
            f.emit('H',*inputs,*out,len(events),*events)
        for case in range(1024):
            o.zero(SECTORS,0xb99eb8-SECTORS);o.zero(PED,0x100);o.zero(PMAT,0x100)
            scan=[0,1,65534,65535][case%4] if case<512 else rng.randrange(65536)
            # Boundary positions include all four world edges, repeat-sector wrapping and
            # sectors whose search rectangle is empty after one-sided clamping.
            bases=[-3050.,-3003.,-3000.,-2997.,-50.,-3.,0.,3.,47.,50.,2997.,3000.,3003.,3050.]
            px=bases[case%len(bases)] if case<512 else rng.uniform(-3100,3100)
            py=bases[(case//14)%len(bases)] if case<512 else rng.uniform(-3100,3100)
            pz=rng.uniform(-20,20);right=[1.,0.,0.];forward=[0.,1.,0.]
            if case%5==0:right=[1000.,0.,0.]
            if case%7==0:right=[0.6,0.8,0.];forward=[-0.8,0.6,0.]
            if case%11==0:forward=[0.25,0.5,0.75];right=[0.5,0.25,-0.75]
            pos=list(map(f32,[px,py,pz]));right=list(map(f32,right));forward=list(map(f32,forward))
            target=[f32(pos[i]+f32(f32(forward[i]*0.5)*3.)) for i in range(3)]
            objects=[]
            offsets=[(0.,0.,0.),(1.,0.,0.),(1.5,1.5,0.),(1.49999988,1.5,0.),(0.,-1.,0.),(0.,0.,3.),(2.,0.,0.),(-1.,0.,0.)]
            for idx,delta in enumerate(offsets):
                point=[f32(target[i]+delta[i]) for i in range(3)]
                if case>=512:point=[f32(target[i]+rng.uniform(-2.2,2.2)) for i in range(3)]
                stamp=[0,(scan+1)&65535,scan,17][(case+idx)%4];stealable=int((case+idx)%5!=0);matrix=int((case+idx)%2==0)
                objects.append([*map(bits,point),stamp,stealable,matrix])
                address=OBJ+idx*0x400;o.zero(address,0x200);o.write(address+4,'<3I',*map(bits,point))
                if matrix:
                    mat=MATS+idx*0x100;o.write(address+20,'<I',mat);o.write(mat+0x30,'<3I',*map(bits,point));o.write(address+4,'<3I',bits(9999.),bits(8888.),bits(7777.))
                o.write(address+0x2c,'<H',stamp);o.write(address+0x140,'<I',0x2000 if stealable else 0)
            # Four repeat lists around the input position; nodes deliberately repeat entities.
            bx=math.floor(f32(f32(pos[0]*0.02)+60.));by=math.floor(f32(f32(pos[1]*0.02)+60.))
            lists=[];node=0
            for dy in (-1,0,1):
                for dx in (-1,0,1):
                    x,y=(bx+dx)&15,(by+dy)&15
                    handles=[(case+dx+dy)%8+1,(case+dx+dy+3)%8+1,(case+dx+dy+6)%8+1]
                    lists.append([x,y,len(handles),*handles])
                    head=NODES+node*8;o.write(REPEAT+(y*16+x)*12+8,'<I',head)
                    for n,handle in enumerate(handles):
                        o.write(NODES+node*8,'<2I',OBJ+(handle-1)*0x400,NODES+(node+1)*8 if n+1<len(handles) else 0);node+=1
            inputs=[scan,*map(bits,pos),*map(bits,right),*map(bits,forward),len(objects),*(v for ob in objects for v in ob),len(lists),*(v for li in lists for v in li)]
            o.write(PED+20,'<I',PMAT);o.write(PMAT,'<3I',*map(bits,right));o.write(PMAT+16,'<3I',*map(bits,forward));o.write(PMAT+48,'<3I',*map(bits,pos))
            o.write(0xb7cd78,'<H',scan);events.clear();result=o.call(0x56dbd0,PED)
            handle=0 if result==0 else (result-OBJ)//0x400+1
            stamps=[o.read(OBJ+i*0x400+0x2c,'<H')[0] for i in range(len(objects))]
            f.emit('S',*inputs,handle,o.read(0xb7cd78,'<H')[0],*stamps,len(events),*events)
if __name__=='__main__':main()
