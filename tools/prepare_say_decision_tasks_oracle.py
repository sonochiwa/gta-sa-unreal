"""Say/ScratchHead/SetCharDecisionMaker against the reviewed 1.0 US executable.

512 Say sequences, 256 decision-maker transitions, 64 ScratchHead recipes.
Only task allocation and CPed::Say (audio boundary) are substituted. The audio
observer records all six arguments and advances the clock to the case's after
value; timer and decision-maker logic run natively. S/D/H lines contain generated
inputs then native states, results and audio trace. Fixtures stay in build tree.
"""
import random
from exe_oracle import ExeOracle, Fixture, oracle_arguments, s32

TASK=ExeOracle.DATA
CLONE,PED,INTELLIGENCE=[TASK+n for n in (0x1000,0x2000,0x3000)]
NOW=0xB7CB84


def main():
    args=oracle_arguments(__doc__,seed=163)
    o=ExeOracle(args.exe)
    rng=random.Random(args.seed)
    fail=[False]
    after=[0]
    audio=[]
    allocations=[]

    def allocate(oracle,arg):
        allocations.append(arg(0))
        return 0 if fail[0] else CLONE
    o.service(0x61A5A0,allocate)

    def say(oracle,arg):
        audio.extend([arg(i) for i in range(6)])
        oracle.write(NOW,'<I',after[0])
    o.service(0x5EFFE0,say,pop=24)

    def reset():
        o.zero(TASK,0x4000)
        o.write(PED+0x47C,'<I',INTELLIGENCE)
        audio.clear()
        allocations.clear()

    def timer(p):
        return list(o.read(p+16,'<2I2B'))

    def say_state(p):
        if not p:
            return [-999]*7
        return [*o.read(p+8,'<2i'),*timer(p),o.call(0x48E420,this=p)]

    def tick(p,before,post):
        if not p:
            return [-999]*5
        o.write(NOW,'<I',before)
        after[0]=post
        result=o.call(0x48E440,PED,this=p)&255
        return [result,*timer(p)]

    def decision_state():
        return [*o.read(INTELLIGENCE+0xB4,'<2i'),o.read(INTELLIGENCE+0xC4,'<i')[0],o.read(INTELLIGENCE+0xC8,'<I')[0]]

    def scratch(p):
        if not p:
            return [-999]*8
        return [*o.read(p+16,'<2i'),o.read(p+24,'<I')[0],o.read(p+28,'<H')[0],
                o.read(p+12,'<B')[0]&7,int(o.read(p+8,'<I')[0]!=0),
                o.call(0x48DFD0,PED,this=p)&255,o.call(0x48DFD0,0,this=p)&255]

    edges=[-0x80000000,-65537,-65536,-1,0,1,65535,65536,0x7FFFFFFF]
    with Fixture(args.fixture) as f:
        for case in range(512):
            reset()
            fail[0]=bool(case%2)
            ident=rng.choice(edges+[rng.randint(-0x80000000,0x7FFFFFFF)])
            duration=rng.choice(edges+[rng.randint(-0x80000000,0x7FFFFFFF)])
            start=rng.getrandbits(32)
            interval=rng.getrandbits(32)
            active=case//2%2
            stopped=case//4%2
            before=rng.getrandbits(32)
            deadline=(start+interval)&0xFFFFFFFF
            post=[(deadline-1)&0xFFFFFFFF,deadline,(deadline+1)&0xFFFFFFFF,0,0xFFFFFFFF,before][case//8%6]
            # Unset timers also cover exact expiry and unsigned wrap.
            if not active:
                before=[0,0xFFFFFFFF,0x7FFFFFFF,0xFFFFFFFE][case//48%4]
                deadline=(before+duration)&0xFFFFFFFF
                post=[(deadline-1)&0xFFFFFFFF,deadline,(deadline+1)&0xFFFFFFFF][case//16%3]
            o.call(0x48E360,ident,duration,this=TASK)
            out=say_state(TASK)
            o.write(TASK+16,'<2I2B',start,interval,active,stopped)
            out.extend(tick(TASK,before,post))
            clone=o.call(0x48E390,this=TASK)
            assert clone in (0,CLONE)
            out.extend([int(bool(clone)),*say_state(TASK),*say_state(clone),o.call(0x48E430,PED,ident,0,this=TASK)&255])
            out.extend(tick(TASK,post,(post+1)&0xFFFFFFFF))
            out.extend(tick(clone,0xFFFFFFFE,1))
            for p in (clone,TASK):
                if p:
                    o.call(0x48E4E0,this=p)
            assert allocations==[28]
            f.emit('S',ident,duration,int(fail[0]),start,interval,active,stopped,before,post,*out,len(audio),*audio)

        for case in range(256):
            reset()
            fail[0]=bool(case%2)
            old=[0,7,-1,2,0x7FFFFFFF,-0x80000000][case//2%6]
            incoming=[0,7,-1,2,0x7FFFFFFF,-0x80000000][case//12%6]
            saved=rng.randint(-0x80000000,0x7FFFFFFF)
            count=rng.randint(-0x80000000,0x7FFFFFFF)
            radius=rng.getrandbits(32)
            o.write(INTELLIGENCE+0xB4,'<2i',old,saved)
            o.write(INTELLIGENCE+0xC4,'<iI',count,radius)
            o.call(0x46A470,incoming,this=TASK)
            out=[o.read(TASK+8,'<i')[0],o.call(0x46A4F0,this=TASK),o.call(0x46A500,PED,old,0,this=TASK)&255,
                 o.call(0x635430,PED,this=TASK)&255,*decision_state()]
            clone=o.call(0x46A490,this=TASK)
            assert clone in (0,CLONE)
            out.append(int(bool(clone)))
            if clone:
                out.extend([o.read(clone+8,'<i')[0],o.call(0x635430,PED,this=clone)&255,*decision_state()])
                o.call(0x46AF10,this=clone)
            else:
                out.extend([-999]*6)
            o.call(0x46AF10,this=TASK)
            assert allocations==[12]
            f.emit('D',old,incoming,saved,count,radius,int(fail[0]),*out)

        for case in range(64):
            reset()
            fail[0]=bool(case%2)
            o.uc.mem_write(TASK,bytes([case*3%256])*32)
            o.uc.mem_write(CLONE,bytes([case*5%256])*32)
            o.call(0x48DF30,this=TASK)
            out=scratch(TASK)
            # Clone is a fresh fixed recipe, not a copy of a running animation.
            o.write(TASK+16,'<2iI',case+1,-case-1,rng.getrandbits(32))
            o.write(TASK+12,'<B',255)
            clone=o.call(0x48DF60,this=TASK)
            assert clone in (0,CLONE)
            out.extend([int(bool(clone)),*scratch(clone)])
            assert allocations==[32]
            f.emit('H',int(fail[0]),*out)


if __name__=='__main__':
    main()
