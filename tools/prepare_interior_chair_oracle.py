"""Interior chair task: original state machine, timers, geometry, RNG and world queries.

Only allocation, animation blend, IK presentation, CRT TLS and C-locale stricmp are services.
Original animation lookup/loaded query, matrix math, interior group search and closest-info
query run on synthetic world objects. Fixtures stay in the build tree.
"""
import random
from exe_oracle import ExeOracle,Fixture,bits,oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP
A=ExeOracle.DATA
B,PED,MATRIX,INFO,ANIM0,ANIM1,OUT,CLUMP,CD,GROUP,INTERIOR,BOX,TLS=(A+n*0x1000 for n in range(1,14))


def main():
    args=oracle_arguments(__doc__,seed=259)
    o=ExeOracle(args.exe);rng=random.Random(args.seed);trace=[];looking=[False]
    o.service(0x61A5A0,lambda oracle,arg:B)
    o.service(0x827B3D,lambda oracle,arg:TLS)
    def string(p):
        data=bytearray()
        while True:
            b=o.read(p,'<B')[0]
            if not b:return bytes(data).lower()
            data.append(b);p+=1
    o.service(0x8229B6,lambda oracle,arg:(string(arg(0))>string(arg(1)))-(string(arg(0))<string(arg(1))))
    def blend(oracle,arg):
        assert arg(0)==CLUMP
        trace.extend([5,arg(1),arg(2),arg(3)])
        o.write(ANIM1+0x2C,'<h',arg(2))
        return ANIM1
    def is_looking(oracle,arg):trace.append(3);return int(looking[0])
    def abort(oracle,arg):trace.extend([4,arg(1)])
    def look(oracle,arg):
        assert [arg(i) for i in [2,4,6,7,8,9,10]]==[0,0xFFFFFFFF,0,bits(.25),500,3,0]
        trace.extend([7,arg(3),*o.read(arg(5),'<III')])
    o.service(0x4D4610,blend)
    o.service(0x6181A0,is_looking,pop=4)
    o.service(0x618280,abort,pop=8)
    o.service(0x618970,look,pop=44)
    def observe(uc,address,size,data):
        if address==0x5980F0:trace.append(1)
        elif address==0x598240:trace.append(6)
        else:trace.extend([2,o.read(uc.reg_read(UC_X86_REG_ESP)+8,'<I')[0]])
    for address in [0x5980F0,0x598240,0x4D68B0]:o.uc.hook_add(UC_HOOK_CODE,observe,begin=address,end=address)
    def task(p):
        return [o.call(0x675C80,this=p),int(o.read(p+4,'<I')[0]!=0),o.read(p+8,'<i')[0],
                int(o.read(p+12,'<I')[0]!=0),o.read(p+16,'<B')[0],
                {0:0,ANIM0:1,ANIM1:2}[o.read(p+20,'<I')[0]],o.read(p+24,'<i')[0],
                *o.read(p+28,'<IiBB'),*o.read(p+40,'<BBB')]
    def association(p):
        typ,cb,data=o.read(p+0x30,'<III')
        return [o.read(p+0x2C,'<h')[0],*o.read(p+0x1C,'<I'),*o.read(p+0x24,'<I'),typ,
                int(cb not in (0,0x4D1390)),int(data!=0)]
    def state():
        return [*task(A),o.read(PED+0x534,'<i')[0],*o.read(PED+0x558,'<II'),
                *o.read(PED+0x4D8,'<II'),*[v for offset in [0,16,32,48] for v in o.read(MATRIX+offset,'<III')],
                *association(ANIM0),*association(ANIM1),o.read(TLS+20,'<I')[0]]
    o.zero(0xB5D4A0,32);o.uc.mem_write(0xB5D4A0,b'int_house\0');o.write(0xB4EA30,'<I',1)
    with Fixture(args.fixture) as f:
        for i in range(384):
            duration=rng.choice([-2147483648,-1,0,1,1000,2147483647]);instant=i%2
            anim_id=[-1,343,344,345,123][(i//2)%5]
            previous=rng.choice([-1,343,344,345,123])
            update,finished,aborting=[rng.randrange(2) for _ in range(3)]
            loaded=(i//10)%2;has_out=rng.randrange(2);looking[0]=bool(rng.randrange(2));world=i%3
            now=rng.choice([0,1,1000,0xFFFFFFFE,0xFFFFFFFF]);start=rng.choice([0,1,999,0xFFFFFFF0]);interval=rng.choice([-1,0,1,1000])
            started,stopped=rng.randrange(2),rng.randrange(2)
            priority=rng.choice([-1,0,1,2,3]);callback=rng.randrange(2);dt=rng.choice([0,1,1001,16])
            seed=rng.getrandbits(32)
            if i%4==0:
                while (((seed*214013+2531011)&0xFFFFFFFF)>>16&32767)*1000//32768!=980:seed=rng.getrandbits(32)
            elif i%2:
                while (((seed*214013+2531011)&0xFFFFFFFF)>>16&32767)*1000//32768<=980:seed=rng.getrandbits(32)
            pose=(i//3)%3
            inputs=[duration,instant,anim_id,previous,update,finished,aborting,loaded,has_out,int(looking[0]),world,
                    now,start,interval,started,stopped,priority,callback,dt,seed,pose]
            for p,size in [(A,256),(B,256),(PED,0x600),(MATRIX,256),(INFO,64),(ANIM0,128),(ANIM1,128),
                           (OUT,128),(CLUMP,128),(CD,128),(GROUP,256),(INTERIOR,0x1000),(BOX,64),(TLS,256)]:o.zero(p,size)
            o.write(PED+0x14,'<I',MATRIX);o.write(PED+0x18,'<I',CLUMP)
            for offset,vec in [(0,(.6,.8,.2)),(16,(-.8,.6,-.1)),(32,(0.,0.,1.)),(48,(2.,-3.,7.))]:o.write(MATRIX+offset,'<fff',*vec)
            o.write(PED+0x558,'<ff',.4,-1.)
            o.write(INFO+4,'<fff',*([(5.,6.,9.),(2.,-3.,7.),(2.005,-2.994,7.007)][pose]));o.write(INFO+16,'<fff',1.,2.,0.)
            o.write(0xC18C78,'<fff',.25,-.2,.7)
            o.write(0xB7CB84,'<I',now);o.write(TLS+20,'<I',seed)
            o.write(0xB5D4B0,'<B',loaded)
            o.write(0xB5F878,'<I',0);o.write(CLUMP,'<I',CD);o.write(CD,'<I',OUT+4 if has_out else 0);o.write(OUT+0x2C,'<h',344)
            o.write(0xBAF670+0x428C,'<I',GROUP if world else 0)
            o.write(GROUP+0x36,'<b',1);o.write(GROUP+0x38,'<I',PED)
            if world==2:o.write(GROUP+0x10,'<I',INTERIOR)
            o.write(INTERIOR+0x14,'<I',BOX);o.write(BOX+2,'<BBB',255,255,255)
            for offset in [0x18,0x2C,0x40]:o.write(INTERIOR+offset,'<f',1.)
            o.write(INTERIOR+0x40D,'<b',1);o.write(INTERIOR+0x594,'<fff',3.,4.,1.)
            o.call(0x675C30,duration,INFO,instant,this=A)
            out=task(A)
            o.write(A+4,'<I',PED);o.write(A+20,'<I',ANIM0 if anim_id!=-1 else 0);o.write(A+24,'<i',previous)
            o.write(A+28,'<IiBB',start,interval,started,stopped);o.write(A+40,'<BBB',update,finished,aborting)
            o.write(ANIM0+0x2C,'<h',anim_id);o.write(ANIM0+0x24,'<f',1.);o.write(ANIM1+0x24,'<f',1.)
            if anim_id!=-1:o.call(0x4CEBE0,0x675DD0,A,this=ANIM0)
            trace.clear()
            out.extend([o.call(0x676D30,PED,this=A)&255,*state()])
            active_anim=o.read(A+20,'<I')[0]
            if callback and active_anim:o.call(0x675DD0,active_anim,A)
            out.extend([o.call(0x675D60,PED,priority,0,this=A)&255,*task(A)])
            o.write(0xB7CB84,'<I',(now+dt)&0xFFFFFFFF)
            out.extend([o.call(0x676D30,PED,this=A)&255,*state()])
            clone=o.call(0x675CF0,this=A);out.extend(task(clone));o.call(0x675C90,this=clone);o.call(0x675C90,this=A)
            out.extend([*association(ANIM0),*association(ANIM1),len(trace),*trace])
            f.emit('C',*inputs,*out)
    print('interior_chair: native animation/world queries, timers, math, callbacks and CRT RNG')


if __name__=='__main__':main()
