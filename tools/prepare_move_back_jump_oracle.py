"""MoveBackAndJump: original factories, transitions, clone and owned child destruction.

Only allocation/deallocation are substituted. RunAnim, ComplexJump, Pause constructors,
vtables, SetSubTask and scalar destructors execute unchanged on synthetic objects.
"""
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments

A=ExeOracle.DATA
B,C,J,N,PED,ASSOC1,ASSOC2=(A+n*0x1000 for n in range(1,8))


def main():
    args=oracle_arguments(__doc__)
    o=ExeOracle(args.exe)
    destination=[C]
    freed=[]
    o.service(0x61A5A0,lambda oracle,arg:destination[0])
    o.service(0x61A5B0,lambda oracle,arg:freed.append(arg(0)))

    def reset(pattern=0):
        for address in (A,B,C,J,N):o.write(address,'<128B',*([pattern]*128))
        o.zero(PED,0x600);o.zero(ASSOC1,0x100);o.zero(ASSOC2,0x100)
        destination[0]=C;freed.clear()
    def kind(task):return o.call(o.read(o.read(task,'<I')[0]+16,'<I')[0],this=task)
    def snapshot(parent):
        return [kind(parent),int(o.read(parent+4,'<I')[0]!=0),int(o.read(parent+8,'<I')[0]!=0)]
    def child(task):
        if not task:return [0]*10
        t=kind(task)
        simple=o.call(o.read(o.read(task,'<I')[0]+12,'<I')[0],this=task)&255
        result=[1,t,simple,int(o.read(task+4,'<I')[0]!=0)]
        if t==411:
            flags=o.read(task+12,'<B')[0]
            return [*result,*o.read(task+16,'<iiI'),int(bool(flags&4)),int(bool(flags&1)),int(o.read(task+8,'<I')[0]!=0)]
        if t==211:
            return [*result,int(o.read(task+8,'<I')[0]!=0),o.read(task+12,'<i')[0],o.read(task+16,'<B')[0],0,0,0]
        assert t==202,t
        return [*result,o.read(task+20,'<i')[0],0,0,0,0,0]
    def destroy(task):
        if task:o.call(o.read(o.read(task,'<I')[0],'<I')[0],1,this=task)
    def association(address):
        typ,cb,data=o.read(address+0x30,'<III')
        return [*o.read(address+0x18,'<II'),o.read(address+0x2E,'<H')[0],typ,
                int(cb not in (0,0x4D1390)),int(data!=0)]
    def attach(task,association,amount,delta,flags):
        o.write(task+8,'<I',association)
        o.write(association+0x18,'<II',amount,delta)
        o.write(association+0x2E,'<H',flags)
        o.call(0x4CEBE0,0x61A8A0,task,this=association)

    with Fixture(args.fixture) as f:
        for pattern in [0,0x5A,0xA5,0xFF]:
            for requested in [211,411,1302,0,-1,511,902,400]:
                reset(pattern);o.call(0x655340,this=A)
                out=snapshot(A)
                task=o.call(0x655390,requested,this=A)
                out.extend(child(task));destroy(task);o.call(0x655370,this=A)
                f.emit('R',pattern,requested,*out)
        for i in range(72):
            phase=i%3
            amount=bits([0.,.5,1.][(i//3)%3])
            delta=bits([-4.,-0.,0.,4.][(i//9)%4])
            flags=[0,0x11][(i//36)%2]
            reset();o.call(0x655340,this=A)
            first=o.call(0x6577C0,PED,this=A)
            out=child(first)
            o.call(0x61A430,first,this=A)
            attach(first,ASSOC1,amount,delta,flags)
            if phase==1:
                destination[0]=J
                jump=o.call(0x657770,PED,this=A)
                o.call(0x61A430,jump,this=A)
                destination[0]=N
                nested=o.call(0x655390,411,this=A)
                o.call(0x61A430,nested,this=jump)
                attach(nested,ASSOC2,amount,delta,flags)
            elif phase==2:
                o.call(0x61A430,0,this=A)
                o.call(0x48E750,123,this=J)
                o.call(0x61A430,J,this=A)
            current=o.read(A+8,'<I')[0]
            out.extend([*child(current),*association(ASSOC1)])
            o.write(A+4,'<I',PED)
            destination[0]=B
            clone=o.call(0x655C80,this=A)
            out.extend(snapshot(clone));o.call(0x655370,this=clone)
            out.append(int(o.call(0x655380,PED,this=A)==current))
            destination[0]=B
            following=o.call(0x657770,PED,this=A)
            out.extend(child(following));destroy(following)
            o.call(0x655370,this=A)
            assert current in freed
            if phase==1:assert N in freed and freed.index(N)<freed.index(J)
            out.extend([*association(ASSOC1),*association(ASSOC2)])
            f.emit('L',phase,amount,delta,flags,*out)
    print('move_back_jump: native children, fresh clone, transitions and nested animation cleanup; allocation only')


if __name__=='__main__':main()
