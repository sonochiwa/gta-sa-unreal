"""Cross-road look task: native child construction, state transitions, abort and destruction.

Only allocation/deallocation are substituted. Real AchieveHeading, RunAnim and Pause
constructors, vtables, abort methods and destructors execute on synthetic state.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments

A=ExeOracle.DATA
B,CHILD,NEXT,PED,STATS,ASSOC=(A+n*0x1000 for n in range(1,7))


def main():
    args=oracle_arguments(__doc__,seed=296)
    o=ExeOracle(args.exe)
    rng=random.Random(args.seed)
    allocation=[CHILD]
    freed=[]
    def allocate(oracle,arg):
        assert arg(0) in (0x14,0x18,0x20)
        return allocation[0]
    o.service(0x61A5A0,allocate)
    o.service(0x61A5B0,lambda oracle,arg: freed.append(arg(0)))

    def reset():
        for address,size in ((A,0x100),(B,0x100),(CHILD,0x100),(NEXT,0x100),
                             (PED,0x600),(STATS,0x100),(ASSOC,0x100)):
            o.zero(address,size)
        freed.clear()
        o.write(PED+0x59C,'<I',STATS)
        o.write(STATS+0x20,'<f',4.)
        o.write(PED+0x558,'<I',bits(.7))
        o.write(PED+0x55C,'<I',bits(1.3))
        o.write(PED+0x560,'<f',1.)
        allocation[0]=CHILD

    def snapshot(parent):
        return [o.call(0x631B10,this=parent),int(o.read(parent+4,'<I')[0]!=0),
                int(o.read(parent+8,'<I')[0]!=0),o.read(parent+12,'<i')[0],o.read(parent+16,'<I')[0]]

    def task_type(task):
        return o.call(o.read(o.read(task,'<I')[0]+16,'<I')[0],this=task)

    def child(task):
        if not task: return [0]*10
        kind=task_type(task)
        simple=o.call(o.read(o.read(task,'<I')[0]+12,'<I')[0],this=task)&255
        result=[1,kind,simple,int(o.read(task+4,'<I')[0]!=0)]
        if kind==902:
            return [*result,*o.read(task+8,'<III'),0,0,0]
        if kind==400:
            flags=o.read(task+12,'<B')[0]
            return [*result,*o.read(task+16,'<iiI'),int(bool(flags&4)),int(bool(flags&1)),int(o.read(task+8,'<I')[0]!=0)]
        assert kind==202,kind
        return [*result,o.read(task+20,'<i')[0],0,0,0,0,0]

    def destroy(task):
        if task:
            fn=o.read(o.read(task,'<I')[0],'<I')[0]
            o.call(fn,1,this=task)

    def association():
        cbtype,cb,data=o.read(ASSOC+0x30,'<III')
        return [*o.read(ASSOC+0x18,'<II'),o.read(ASSOC+0x2E,'<H')[0],cbtype,
                int(cb not in (0,0x4D1390)),int(data!=0)]

    durations=[-2147483648,-1,0,1,1000,2147483647]
    headings=[0,0x80000000,bits(.7),bits(-5.),0x7F800000,0x7FC12345]
    groups=[-2147483648,-32769,-1,0,1,32767,32768,65537,2147483647]
    with Fixture(args.fixture) as f:
        for i in range(216):
            duration=durations[i%6]
            heading=headings[(i//6)%6]
            group=groups[i%9]
            rate=rng.choice([bits(.5),bits(-0.),bits(2.),0x7FC12345])
            tolerance=rng.choice([bits(.2),bits(0.),bits(-.2)])
            requested=[400,902,1302,401,0,-1][i%6]
            reset()
            o.call(0x631AE0,duration,heading,this=A)
            out=snapshot(A)
            o.write(PED+0x4D4,'<i',group)
            o.write(0x86FC7C,'<II',rate,tolerance)
            made=o.call(0x631B60,requested,PED,this=A)
            out.extend(child(made))
            destroy(made)
            o.call(0x631B50,this=A)
            f.emit('R',duration,heading,group,rate,tolerance,requested,*out)

        for i in range(144):
            duration=durations[i%6]
            heading=headings[(i//6)%6]
            group=groups[(i//3)%9]
            rate=bits(rng.choice([.5,2.,-1.]))
            tolerance=bits(rng.choice([.2,-.2,0.]))
            phase=i%3
            priority=[-2147483648,-1,0,1,2,3][(i//3)%6]
            if phase==2: priority=0 # unknown-child transition, no inherited Pause abort proof
            amount=bits([0.,.5,1.][(i//18)%3])
            delta=bits([-4.,-0.,4.][(i//9)%3])
            reset()
            o.call(0x631AE0,duration,heading,this=A)
            o.write(PED+0x4D4,'<i',group)
            o.write(0x86FC7C,'<II',rate,tolerance)
            first=o.call(0x631C90,PED,this=A)
            out=child(first)
            o.call(0x61A430,first,this=A)
            # The next stage reads the current motion group, not construction-time state.
            changed_group=group ^ 0x1234
            if changed_group>=0x80000000: changed_group-=0x100000000
            o.write(PED+0x4D4,'<i',changed_group)
            if phase==1:
                allocation[0]=NEXT
                following=o.call(0x631C40,PED,this=A)
                o.call(0x61A430,following,this=A)
            elif phase==2:
                o.call(0x61A430,0,this=A)
                o.call(0x48E750,123,this=NEXT)
                o.call(0x61A430,NEXT,this=A)
            current=o.read(A+8,'<I')[0]
            out.extend(child(current))
            o.write(A+4,'<I',PED)
            allocation[0]=B
            clone=o.call(0x636500,this=A)
            assert clone==B
            out.extend(snapshot(clone))
            o.call(0x631B50,this=clone)
            out.append(int(o.call(0x631CB0,PED,this=A)==current))
            allocation[0]=B
            next_task=o.call(0x631C40,PED,this=A)
            out.extend(child(next_task))
            destroy(next_task)
            if phase==1:
                o.write(current+8,'<I',ASSOC)
                o.write(ASSOC+0x18,'<II',amount,delta)
                o.write(ASSOC+0x2E,'<H',0x11) # playing, partial: no idle blending boundary
                o.call(0x4CEBE0,0x61A8A0,current,this=ASSOC)
            answer=o.call(0x631B20,PED,priority,0,this=A)&255
            out.extend([answer,*child(current),o.read(PED+0x55C,'<I')[0],
                        bits(o.read(PED+0x560,'<f')[0]/4.),*association()])
            o.call(0x631B50,this=A)
            out.extend(association())
            assert current in freed # actual child scalar destructor and deallocation
            f.emit('L',duration,heading,group,rate,tolerance,phase,priority,amount,delta,*out)
    print('cross_road_look: original children and abort/destructor bodies; allocation boundaries only')


if __name__=='__main__':
    main()
