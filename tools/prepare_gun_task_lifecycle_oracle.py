"""UseGun Reset/Clone plus Turn180, ATM and Uninterruptable, against original instructions.

Only allocation, animation blending and IK presentation boundaries are substituted.
Reference chains, constructors, Reset, AbortIK, callbacks and destructors execute unchanged.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments

A=ExeOracle.DATA
B,PED,STATS,ENTITY1,ENTITY2,REFS,ASSOC,INFO=(A+n*0x1000 for n in range(1,9))


def main():
    args=oracle_arguments(__doc__,seed=9)
    o=ExeOracle(args.exe)
    rng=random.Random(args.seed)
    trace=[]
    active=[0]
    o.service(0x61A5A0,lambda oracle,arg:B)

    def prepared():
        return [*o.read(A+0x34,'<HhB'),o.read(A+12,'<B')[0]]
    def arm_query(oracle,arg):
        assert arg(1)==PED
        trace.extend([1,arg(0),*prepared()])
        return int(bool(active[0]&(1<<arg(0))))
    def arm_abort(oracle,arg):
        assert arg(1)==PED
        trace.extend([2,arg(0),arg(2)])
    def look_query(oracle,arg):
        assert arg(0)==PED
        trace.extend([3,*prepared()])
        return int(bool(active[0]&4))
    def look_abort(oracle,arg):
        assert arg(0)==PED
        trace.extend([4,arg(1)])
    def blend(oracle,arg):
        assert arg(0)==PED+0x800
        trace.extend([5,arg(1),arg(2),arg(3)])
        return ASSOC
    o.service(0x6182B0,arm_query,pop=8)
    o.service(0x6182F0,arm_abort,pop=12)
    o.service(0x6181A0,look_query,pop=4)
    o.service(0x618280,look_abort,pop=8)
    o.service(0x4D4610,blend)

    def reset():
        for address,size in ((A,0x100),(B,0x100),(PED,0x1000),(STATS,0x100),
                             (ENTITY1,0x100),(ENTITY2,0x100),(ASSOC,0x100)):
            o.zero(address,size)
        for e in (ENTITY1,ENTITY2):o.write(e+0x36,'<B',3)
        for n in range(8):o.write(REFS+8*n,'<II',REFS+8*(n+1) if n<7 else 0,0)
        o.write(0xBA1768,'<I',REFS)
        o.write(PED+0x59C,'<I',STATS)
        o.write(STATS+0x20,'<f',4.)
        o.write(PED+0x560,'<f',1.)
        o.write(PED+0x18,'<I',PED+0x800)
        trace.clear()

    def entity(mode):return [0,ENTITY1,ENTITY2][mode]
    def target_id(pointer):return {0:-1,ENTITY1:11,ENTITY2:22}[pointer]
    def gun(task):
        return [o.call(0x61DF20,this=task),*o.read(task+8,'<7Bbb'),*o.read(task+20,'<II'),
                target_id(o.read(task+28,'<I')[0]),*o.read(task+32,'<III'),
                int(o.read(task+44,'<I')[0]!=0),int(o.read(task+48,'<I')[0]!=0),
                *o.read(task+52,'<HhBBBB')]
    def turn(task):
        return [o.call(0x631CE0,this=task),int(o.read(task+4,'<I')[0]!=0),
                o.read(task+8,'<B')[0],int(o.read(task+12,'<I')[0]!=0)]
    def assoc():
        typ,cb,data=o.read(ASSOC+0x30,'<III')
        return [*o.read(ASSOC+0x18,'<II'),o.read(ASSOC+0x2E,'<H')[0],typ,
                int(cb not in (0,0x4D1390)),int(data!=0)]
    def atm(task):
        flags=o.read(task+12,'<B')[0]
        vtable=o.read(task,'<I')[0]
        return [o.call(o.read(vtable+16,'<I')[0],this=task),int(o.read(task+4,'<I')[0]!=0),
                *o.read(task+16,'<iiI'),int(bool(flags&4)),int(bool(flags&1)),
                int(o.read(task+8,'<I')[0]!=0),o.call(0x48E080,PED,this=task)&255]
    with Fixture(args.fixture) as f:
        for i in range(384):
            flags=[rng.randrange(2) for _ in range(7)];flags[5]=rng.randrange(256)
            cmds=[rng.choice([-128,-1,0,1,2,4,7,127]) for _ in range(2)]
            vector_bits=[bits(rng.choice([0.,-0.,.5,-17.,1e30])) for _ in range(8)]
            old_burst=rng.choice([0,1,32767,32768,65535])
            old_shots=rng.choice([-32768,-1,0,1,32767])
            old_count=rng.randrange(256)
            arm,look,aim=[rng.randrange(2) for _ in range(3)]
            new_burst=rng.choice([0,1,32767,32768,65535])
            new_cmd=rng.choice([-128,-1,0,1,2,4,7,127])
            ikflags=rng.randrange(0x100000000)
            old_mode,new_mode=i%3,(i//3)%3
            mask=(i//9)%8
            has_anim,has_info=(i//72)%2,(i//144)%2
            inputs=[old_mode,new_mode,*flags,*cmds,*vector_bits[:2],*vector_bits[2:5],
                    old_burst,old_shots,old_count,arm,look,aim,*vector_bits[5:8],new_burst,new_cmd,
                    ikflags,mask,has_anim,has_info]
            assert len(inputs)==31
            reset();active[0]=mask
            o.call(0x61DE60,entity(old_mode),*vector_bits[2:5],cmds[0],old_burst,aim,this=A)
            o.write(A+8,'<7Bbb',*flags,*cmds)
            o.write(A+20,'<II',*vector_bits[:2])
            o.write(A+44,'<II',ASSOC if has_anim else 0,INFO if has_info else 0)
            o.write(A+52,'<HhBBBB',old_burst,old_shots,old_count,arm,look,aim)
            o.write(PED+0x528,'<I',ikflags)
            o.call(0x624DC0,PED,entity(new_mode),*vector_bits[5:8],new_cmd,new_burst,this=A)
            out=[*gun(A),o.read(PED+0x528,'<I')[0]]
            clone=o.call(0x622F20,this=A)
            assert clone==B
            out.extend(gun(B))
            o.call(0x61DF30,this=B);o.call(0x61DF30,this=A)
            assert o.read(ENTITY1+0x24,'<I')[0]==o.read(ENTITY2+0x24,'<I')[0]==0
            out.extend([*assoc(),len(trace),*trace])
            f.emit('G',*inputs,*out)
        for i in range(96):
            reset()
            finished,existing,finish=i%2,(i//2)%2,(i//4)%2
            o.call(0x631CC0,this=A)
            out=turn(A)
            o.write(A+8,'<B',finished)
            o.write(A+4,'<I',PED)
            if existing:
                o.write(A+12,'<I',ASSOC)
                o.call(0x4CEBE0,0x631D60,A,this=ASSOC)
            out.extend([o.call(0x631CF0,PED,i-3,0,this=A)&255,o.call(0x639990,PED,this=A)&255,
                        *turn(A),bits(o.read(PED+0x560,'<f')[0]/4.)])
            o.write(PED+0x560,'<f',2.)
            out.extend([o.call(0x639990,PED,this=A)&255,bits(o.read(PED+0x560,'<f')[0]/4.)])
            if finish and o.read(ASSOC+0x34,'<I')[0]==0x631D60:o.call(0x631D60,ASSOC,A)
            clone=o.call(0x636570,this=A)
            out.extend([*turn(A),*turn(clone),o.call(0x639990,PED,this=A)&255,bits(o.read(PED+0x560,'<f')[0]/4.)])
            o.call(0x631D00,this=clone);o.call(0x631D00,this=A)
            out.extend([*assoc(),len(trace),*trace])
            f.emit('T',finished,existing,finish,i-3,*out)
        for i in range(32):
            reset()
            amount=bits([0.,.5,1.,2.][i%4]);delta=bits([-4.,-0.,0.,4.][(i//4)%4])
            o.call(0x48DFE0,this=A)
            out=atm(A)
            o.write(A+4,'<I',PED)
            o.write(A+16,'<iiI',123,456,bits(8.))
            o.write(A+12,'<B',1)
            o.write(A+8,'<I',ASSOC)
            o.write(ASSOC+0x18,'<II',amount,delta)
            o.call(0x4CEBE0,0x61A8A0,A,this=ASSOC)
            clone=o.call(0x48E010,this=A)
            out.extend(atm(clone))
            o.call(0x48E960,this=clone);o.call(0x48E960,this=A)
            out.extend(assoc())
            f.emit('A',amount,delta,*out)
        for priority in [-2147483648,-1,0,1,2,3,2147483647]:
            reset();o.call(0x43E2E0,this=A)
            f.emit('U',priority,o.read(A+4,'<I')[0],o.call(0x43E380,this=A),
                   o.call(0x43E390,PED,priority,0,this=A)&255,o.call(0x43E3A0,PED,this=A)&255)
    print('gun_task_lifecycle: Reset/Clone and simple tasks; native references, AbortIK, callback/animation cleanup')


if __name__=='__main__':main()
