"""Water cannon audio lifecycle and four sound channels against original instructions.

Only bank availability and sound-manager allocation are services. Scratch Initialise,
SetPosition, StopSound, callbacks, Service and destructors execute unchanged.
"""
import random
from exe_oracle import ExeOracle,Fixture,bits,oracle_arguments
A=ExeOracle.DATA
CANNON,POOL=(A+n*0x1000 for n in range(1,3))


def main():
    args=oracle_arguments(__doc__,seed=282);o=ExeOracle(args.exe);rng=random.Random(args.seed)
    trace=[];loaded=[0];fail=[0];requests=[0];mutate=[0]
    def sound(p):
        return [*o.read(p,'<hh'),int(o.read(p+4,'<I')[0]!=0),*o.read(p+12,'<iI'),
                *o.read(p+20,'<4I'),*o.read(p+36,'<6I'),*o.read(p+60,'<iii'),
                o.read(p+80,'<I')[0],o.read(p+84,'<B')[0],o.read(p+86,'<H')[0],
                o.read(p+92,'<h')[0],o.read(p+104,'<h')[0]]
    def bank(oracle,arg):
        trace.extend([1,arg(0),arg(1)]);return int(bool(loaded[0]&(1 if arg(1)==0 else 2)))
    def request(oracle,arg):
        scratch=arg(0);assert scratch==A+8
        n=requests[0];requests[0]+=1
        trace.extend([2,*sound(scratch)])
        if mutate[0] and n==0:
            o.write(CANNON+4,'<h',1)
            o.write(A+0x7D,'<B',1)
            o.write(A+0x80,'<fff',11.,12.,13.)
        if fail[0]&(1<<n):return 0
        p=POOL+n*0x100;o.uc.mem_write(p,bytes(o.uc.mem_read(scratch,0x74)));return p
    o.service(0x4D88C0,bank,pop=8);o.service(0x4EFB10,request,pop=4)
    def identity(p):return 0 if not p else 1+(p-POOL)//0x100
    def entity():
        return [o.read(A+0x7C,'<B')[0],o.read(A+0x7D,'<B')[0],*o.read(A+0x80,'<4I'),
                int(o.read(A+4,'<I')[0]!=0),*[identity(p) for p in o.read(A+0x90,'<4I')],
                o.read(CANNON+4,'<h')[0],o.read(CANNON,'<I')[0],requests[0]]
    def state():return [*entity(),*[v for n in range(8) for v in sound(POOL+n*0x100)]]
    o.write(0xB6F03C,'<I',0);o.write(0xB6F02C,'<fff',0.,0.,0.)
    o.write(0xB7CB4C,'<I',0);o.write(0xB7CB84,'<I',0)
    with Fixture(args.fixture) as f:
        for i in range(256):
            init=i%2;splash=(i//2)%2;loaded[0]=(i//4)%4;used=(i//16)%2;identifier=(i//32)%2
            fail[0]=rng.randrange(256);mutate[0]=(i//64)%2;clear=(i//128)%2
            existing=[rng.choice([0,0,1,2,3,4]) for _ in range(4)]
            callback=rng.choice([0,1,2,3,4]);playtime=rng.choice([-32768,-2,-1,0,1,32767])
            inputs=[init,splash,loaded[0],used,identifier,fail[0],mutate[0],clear,*existing,callback,playtime]
            o.zero(A,0x100);o.zero(CANNON,0x400);o.zero(POOL,0x1000);requests[0]=0;trace.clear()
            o.call(0x728A90,this=A)
            out=[o.read(A+0x7C,'<B')[0]]
            for n in range(8):
                p=POOL+n*0x100
                o.write(p,'<hh',-1,-1);o.write(p+4,'<I',A)
                o.write(p+12,'<iI',-1,bits(-1.));o.write(p+20,'<ffff',1.,2.,3.,0.)
                o.write(p+80,'<f',1.);o.write(p+86,'<H',0x84)
            o.write(CANNON,'<I',identifier);o.write(CANNON+4,'<h',0)
            o.write(CANNON+12,'<fff',2.,3.,4.);o.write(CANNON+24,'<fff',-5.,6.,7.)
            o.write(CANNON+0x30C,'<BB',used,1)
            o.write(A+0x90,'<4I',*[0 if not n else POOL+(n-1)*0x100 for n in existing])
            o.call(0x503060,CANNON,this=A);out.extend(entity())
            o.write(A+0x7C,'<B',init)
            if splash:o.call(0x502F50,bits(-2.),bits(5.),bits(9.),bits(-3.),this=A)
            else:o.call(0x502F20,this=A)
            out.extend(entity())
            o.call(0x5030D0,this=A);out.extend(state())
            o.call(0x502EF0,POOL+(callback-1)*0x100 if callback else 0,playtime,this=A)
            out.extend(entity())
            o.call(0x5030A0,this=A);out.extend(state())
            if clear:o.call(0x502F20,this=A)
            o.call(0x728AB0,this=A);out.extend(state())
            out.extend([len(trace),*trace]);f.emit('S',*inputs,*out)
        for i in range(96):
            slot=i%4;playing=(i//4)%2;present=(i//8)%2
            frequency=rng.choice([bits(-1.),bits(0.),bits(.5),bits(1.78),0x7FC12345])
            volume=rng.choice([bits(-100.),bits(-0.),bits(6.)]);roll=rng.choice([bits(.2),bits(2.)])
            o.zero(A,0x100);o.zero(CANNON,0x400);o.zero(POOL,0x1000);requests[0]=0;trace.clear();fail[0]=(i//16)%2;mutate[0]=0
            o.call(0x728A90,this=A)
            if present:
                o.write(A+0x90+slot*4,'<I',POOL)
                o.write(POOL+4,'<I',A);o.write(POOL+20,'<ffff',1.,7.,3.,0.);o.write(POOL+86,'<H',4)
            o.call(0x502F80,playing,slot,0x8001,0xFFFF,frequency,volume,bits(1.),bits(-2.),bits(3.),roll,this=A)
            f.emit('G',slot,playing,present,frequency,volume,roll,fail[0],*entity(),*sound(POOL),len(trace),*trace)
    print('water_cannon_audio: native sound initialisation, updates, stops, callbacks and four-channel service')


if __name__=='__main__':main()
