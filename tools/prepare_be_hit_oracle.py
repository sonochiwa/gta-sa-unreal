"""CTaskSimpleBeHit against 1.0 US: task lifecycle, animation selection, speech and callbacks.

Only task allocation, animation blending and speech output are substituted. Fighting-task
lookup, entity references, animation lookup, SetCurrentTime and callbacks execute in the EXE.
Synthetic state and derived fixtures remain in the build tree.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP

A = ExeOracle.DATA
B, ATTACKER, PED, INTELLIGENCE, FIGHT, VTABLE, ANIM, HIERARCHY, CLUMP, CLUMPDATA, REFS, EVENT, EVENTVT, MATRIX = (A+n*0x1000 for n in range(1,15))


def main():
    args = oracle_arguments(__doc__,seed=335)
    o = ExeOracle(args.exe)
    rng = random.Random(args.seed)
    trace = []
    speech_result = [0]

    def allocate(oracle,arg):
        assert arg(0) == 0x28
        return B

    def blend(oracle,arg):
        assert arg(0) == CLUMP
        trace.extend([3,arg(1),arg(2),arg(3)])
        return ANIM

    def disable(oracle,arg):
        trace.extend([5,arg(0)])

    def say(oracle,arg):
        assert [arg(i) for i in range(2,6)] == [bits(1.),0,0,0]
        trace.extend([7,arg(0),arg(1)])
        return speech_result[0]

    o.service(0x61A5A0,allocate)
    o.service(0x4D4610,blend)
    o.service(0x5EFF60,disable,pop=4)
    o.service(0x5EFF70,lambda oracle,arg: trace.append(6))
    o.service(0x5EFFE0,say,pop=24)

    def observe(uc,address,size,data):
        sp=uc.reg_read(UC_X86_REG_ESP)
        arg=o.read(sp+4,'<I')[0]
        if address == 0x4D68B0:
            trace.extend([4,o.read(sp+8,'<I')[0]])
        else:
            assert arg in (A+8,B+8)
            trace.extend([1 if address == 0x571B70 else 2,int(arg == B+8)])

    for address in (0x571B70,0x571A00,0x4D68B0):
        o.uc.hook_add(UC_HOOK_CODE,observe,begin=address,end=address)

    def active():
        head=o.read(ATTACKER+0x24,'<I')[0]
        count=0
        while head:
            count+=1
            assert count <= 8
            head=o.read(head,'<I')[0]
        return count

    def snapshot(task):
        return [o.call(0x620800,this=task),int(o.read(task+4,'<I')[0]!=0),
                int(o.read(task+8,'<I')[0]!=0),*o.read(task+12,'<BB'),
                *o.read(task+16,'<iiiii'),int(o.read(task+36,'<I')[0]!=0)]

    def association():
        cbtype,cb,data=o.read(ANIM+0x30,'<III')
        kind=1 if cb==0x620900 else 0
        owner=1 if data==A else 2 if data==B else 0
        return [*o.read(ANIM+0x1C,'<II'),o.read(ANIM+0x2E,'<H')[0],cbtype,kind,owner]

    with Fixture(args.fixture) as f:
        for i in range(768):
            present=i%2
            zone=rng.choice([0,2,3,4,9,-1,2147483647])
            direction=rng.choice([0,0,0,1,2,3,4,-1,-2147483648])
            power=rng.choice([-2147483648,-1,0,4,5,6,7,2147483647])
            attacker_type=rng.choice([0,1,4,8,-1])
            ped_type=rng.choice([0,1,4,8,8,8])
            fight_mode=rng.randrange(3)
            combo=rng.choice([-128,-1,0,3,4,5,10,127])
            move=rng.choice([-128,-1,0,1,2,3,127])
            group=rng.randrange(-1000,1000)
            anim_id=rng.choice([191,191,191,32,33,219,-1,32768])
            anim_group=rng.randrange(-1000,1000)
            added=rng.randrange(2)
            finished=int(i%11==0)
            existing_id=rng.choice([32,33,34,35,37,219,220,221,-1,-32768])
            flags=rng.choice([0,1,2,4,8,0xFFFF,0x8000])
            time=bits(rng.choice([0.,.25,1.5]))
            delta=bits(rng.choice([-8.,-0.,0.,4.]))
            speech=rng.choice([0,1,0x7FFF,0x8000,0xFFFF,0xFFFF0001,0x7FFF8000])
            phase=rng.randrange(3)
            operation=(i//2)%2
            priority=rng.choice([-1,0,1,2,3,2147483647])
            event_priority=rng.choice([-1,61,62,65])
            finish=int(i%3==0)
            matrix=(i//4)%2
            positions=rng.choice([(0.,0.,0.,0.),(1.,2.,-3.,4.),(-0.,0.,0.,-0.),
                                  (1e30,-2e30,-1e30,2e30),(1e-30,-2e-30,3e-30,4e-30),
                                  tuple(rng.uniform(-1e4,1e4) for _ in range(4))])
            inputs=[present,zone,direction,power,attacker_type,ped_type,fight_mode,combo,move,group,
                    anim_id,anim_group,added,finished,existing_id,flags,time,delta,speech,phase,
                    operation,priority,event_priority,finish,matrix,*map(bits,positions)]
            for address,size in ((A,0x100),(B,0x100),(ATTACKER,0x600),(PED,0x600),(INTELLIGENCE,0x100),
                                 (FIGHT,0x100),(VTABLE,0x100),(ANIM,0x100),(HIERARCHY,0x100),
                                 (CLUMP,0x100),(CLUMPDATA,0x100),(EVENT,0x100),(EVENTVT,0x100),(MATRIX,0x100)):
                o.zero(address,size)
            o.write(ATTACKER+0x36,'<B',3)
            o.write(ATTACKER+0x598,'<i',attacker_type)
            o.write(ATTACKER+0x47C,'<I',INTELLIGENCE)
            o.write(INTELLIGENCE+0x18,'<I',FIGHT if fight_mode else 0)
            o.write(FIGHT,'<I',VTABLE)
            o.write(VTABLE+16,'<I',0x61C520 if fight_mode==1 else 0x620800)
            o.write(FIGHT+0x24,'<bb',combo,move)
            if combo>=4: o.write(0xC170D0+(combo-4)*0x88,'<i',group)
            o.write(PED+0x598,'<i',ped_type)
            o.write(PED+0x18,'<I',CLUMP)
            o.write(PED+0x55C,'<I',bits(.75))
            o.write(ATTACKER+0x14,'<I',MATRIX if matrix else 0)
            o.write(MATRIX+0x30 if matrix else ATTACKER+4,'<ff',*positions[:2])
            o.write(PED+4,'<ff',*positions[2:])
            o.write(CLUMP,'<I',CLUMPDATA)
            o.write(0xB5F878,'<I',0) # synthetic plugin offset
            o.write(CLUMPDATA,'<I',ANIM+4)
            o.write(ANIM+0x2C,'<h',existing_id)
            o.write(ANIM+0x14,'<I',HIERARCHY)
            o.write(HIERARCHY+0x10,'<f',2.)
            o.write(ANIM+0x1C,'<II',delta,time)
            o.write(ANIM+0x2E,'<H',flags)
            for n in range(8): o.write(REFS+8*n,'<II',REFS+8*(n+1) if n<7 else 0,0)
            o.write(0xBA1768,'<I',REFS)
            o.write(EVENT,'<I',EVENTVT)
            o.write(EVENTVT+8,'<I',{-1:0x4B0CF0,61:0x4B0CF0,62:0x4B13B0,65:0x4AD950}[event_priority])
            speech_result[0]=speech
            trace.clear()
            o.call(0x620780,ATTACKER if present else 0,zone,direction,power,this=A)
            out=[*snapshot(A),active()]
            o.write(A+4,'<I',PED)
            o.write(A+12,'<BB',finished,added)
            o.write(A+16,'<ii',anim_id,anim_group)
            if phase==1: o.call(0x571A40,this=ATTACKER)
            result=o.call(0x620A20 if operation else 0x620910,PED,this=A)
            out.append((result&255) if operation else -1)
            out.extend([*snapshot(A),*association(),o.read(PED+0x55C,'<I')[0]])
            clone=o.call(0x623290,this=A)
            assert clone==B
            out.extend([*snapshot(B),active()])
            if phase==2: o.call(0x571A40,this=ATTACKER)
            out.extend([int(o.read(A+8,'<I')[0]!=0),int(o.read(B+8,'<I')[0]!=0),active()])
            o.call(0x620810,this=B)
            result=o.call(0x620890,PED,priority,EVENT if event_priority!=-1 else 0,this=A)&255
            out.extend([result,*snapshot(A),*association()])
            cbtype,cb,data=o.read(ANIM+0x30,'<III')
            if finish and cb==0x620900:
                o.call(cb,ANIM,data)
            out.extend([*snapshot(A),*association(),o.call(0x620A20,PED,this=A)&255])
            o.call(0x620810,this=A)
            out.extend([*association(),active(),len(trace),*trace])
            f.emit('B',*inputs,*out)
    print('be_hit: constructors/clone/abort/start/process/finish/destructor; original references, fight lookup and animation helpers')


if __name__=='__main__':
    main()
