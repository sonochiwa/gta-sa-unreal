"""SeekEntityAnyMeansXYOffset task against GTA SA 1.0 US.

576 sequences: creation, defaults-only Clone, timed retargeting, entity removal,
allocation failures and reference cleanup. Only allocation and the world adjustment
0x5F5D80 are services. Native XY calculator, child constructors and timer logic run.
Clone failure is excluded: native Clone unconditionally writes through a null result.
C lines contain generated inputs then native states, child fields and ordered traces.
"""
import random
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP
from exe_oracle import ExeOracle,Fixture,oracle_arguments,bits

TASK=ExeOracle.DATA
CLONE,DRIVE,LEAVE,TARGET,PED,MATRIX,REFS=[TASK+n for n in (0x1000,0x2000,0x3000,0x4000,0x5000,0x6000,0x7000)]
NOW=0xB7CB84


def main():
    args=oracle_arguments(__doc__,seed=260)
    o=ExeOracle(args.exe);rng=random.Random(args.seed)
    phase=[''];first_fail=[False];leave_fail=[False];trace=[];returned=[(0,0,0)];after=[0]
    def allocate(oracle,arg):
        if phase[0]=='clone':
            assert arg(0)==52
            return CLONE
        if phase[0]=='first':
            assert arg(0)==60
            return 0 if first_fail[0] else DRIVE
        assert phase[0]=='control' and arg(0)==20
        trace.extend([5,0,1,0])
        return 0 if leave_fail[0] else LEAVE
    o.service(0x61A5A0,allocate)
    def adjust(oracle,arg):
        assert arg(0)==PED
        trace.extend([3,*oracle.read(arg(1),'<3I')])
        oracle.write(arg(2),'<3I',*returned[0]);oracle.write(NOW,'<I',after[0])
    o.service(0x5F5D80,adjust)
    def observe(uc,pc,size,user):
        sp=uc.reg_read(UC_X86_REG_ESP)
        if pc in (0x571B70,0x571A00):
            slot=o.read(sp+4,'<I')[0]
            assert slot in (TASK+12,CLONE+12)
            trace.extend([1 if pc==0x571B70 else 2,int(slot==CLONE+12),1])
        elif pc==0x6960FD:
            trace.extend([4,0,*o.read(sp+12,'<3I'),0x41F00000,0,-1,o.read(TASK+20,'<I')[0],0])
        else:
            trace.extend([6,1,*o.read(sp+12,'<3I')])
    for pc in (0x571B70,0x571A00,0x6960FD,0x696232):
        o.uc.hook_add(UC_HOOK_CODE,observe,begin=pc,end=pc)
    def active():
        p=o.read(TARGET+0x24,'<I')[0];n=0
        while p:
            n+=1;assert n<=8;p=o.read(p,'<I')[0]
        return n
    def state(p):
        entity=o.read(p+12,'<I')[0];child=o.read(p+8,'<I')[0]
        assert entity in (0,TARGET) and child in (0,DRIVE)
        return [int(bool(entity)),o.read(p+16,'<i')[0],o.read(p+20,'<I')[0],
                *o.read(p+24,'<2I2B'),*o.read(p+40,'<3I'),int(bool(child))]
    def drive(p):
        if not p:
            return [-999]*10
        return [o.read(p+12,'<I')[0],*o.read(p+36,'<3I'),o.read(p+16,'<I')[0],
                o.read(p+48,'<i')[0],o.read(p+20,'<i')[0],o.read(p+52,'<I')[0],o.read(p+24,'<i')[0],o.read(p+56,'<B')[0]]
    def pose(values,matrix):
        o.write(TARGET+4,'<3I',*values)
        o.write(TARGET+0x14,'<I',MATRIX if matrix else 0)
        o.write(MATRIX+48,'<3I',*values)

    with Fixture(args.fixture) as f:
        for case in range(576):
            o.zero(TASK,0x8000);trace.clear();phase[0]=''
            o.write(TARGET+0x36,'<B',3)
            for i in range(8):
                o.write(REFS+i*8,'<II',REFS+(i+1)*8 if i<7 else 0,0)
            o.write(0xBA1768,'<I',REFS)
            matrix=case%2;first_fail[0]=case>=512;remove=case//2%2;clone_after=case//4%2;leave_fail[0]=bool(case//32%2)
            period=rng.choice([0,1,-1,1000,0x7FFFFFFF,-0x80000000])
            radius=rng.choice([bits(-1.0),0,0x80000000,bits(8.0),bits(1000.0),0x7FC12345])
            vectors=[[bits(rng.uniform(-1000,1000)) for _ in range(3)] for _ in range(5)]
            offset,pos1,pos2,ret1,ret2=vectors
            if case%11==0:
                ret2=[0x80000000,0x7F800000,0x7FC12345]
            first_now=rng.getrandbits(32);first_after=(first_now+7)&0xFFFFFFFF
            start=rng.getrandbits(32);interval=rng.choice([0,1,1000,0xFFFFFFFF,rng.getrandbits(32)])
            deadline=(start+interval)&0xFFFFFFFF
            control_now=[(deadline-1)&0xFFFFFFFF,deadline,(deadline+1)&0xFFFFFFFF,0xFFFFFFFF][case//64%4]
            control_after=(control_now+11)&0xFFFFFFFF
            enabled=case//8%2;stopped=case//16%2
            inputs=[matrix,int(first_fail[0]),remove,clone_after,int(leave_fail[0]),period,radius,
                    *offset,*pos1,*pos2,*ret1,*ret2,first_now,first_after,control_now,control_after,start,interval,enabled,stopped]
            o.call(0x695600,TARGET,period,radius,this=TASK);o.write(TASK+40,'<3I',*offset)
            pose(pos1,matrix);o.write(NOW,'<I',first_now);returned[0]=ret1;after[0]=first_after;phase[0]='first'
            child=o.call(0x6960B0,PED,this=TASK);assert child in (0,DRIVE)
            o.write(TASK+8,'<I',child)
            out=[o.call(0x695690,this=TASK),o.call(0x6956A0,PED,this=TASK),*state(TASK),*drive(child),active()]
            o.write(TASK+24,'<2I2B',start,interval,enabled,stopped)
            if remove and clone_after:
                o.call(0x571A40,this=TARGET)
            phase[0]='clone';clone=o.call(0x696030,this=TASK);assert clone==CLONE
            out.extend([*state(CLONE),active()])
            if remove and not clone_after:
                o.call(0x571A40,this=TARGET)
            pose(pos2,matrix);o.write(NOW,'<I',control_now);returned[0]=ret2;after[0]=control_after;phase[0]='control'
            result=o.call(0x696160,PED,this=TASK) if child else -999
            assert result in (-999,0,DRIVE,LEAVE)
            out.extend([result if result==-999 else 1 if result==DRIVE else 2 if result==LEAVE else 0,
                        *state(TASK),*drive(child),*state(CLONE),active()])
            # Child lifetime is a host scheduler responsibility in the portable wrapper;
            # detach it here so these calls compare only matching reference cleanup.
            o.write(TASK+8,'<I',0)
            o.call(0x6956D0,this=CLONE);o.call(0x6956D0,this=TASK)
            out.extend([active(),len(trace),*trace])
            f.emit('C',*inputs,*out)


if __name__=='__main__':
    main()
