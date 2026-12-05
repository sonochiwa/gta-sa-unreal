"""Five hit reaction constructors, Clone and IsInterruptable against GTA SA 1.0 US.

40 cases: five derived types, clone success/failure, four source histories. Native
RunAnim construction executes unchanged; only task-pool allocation is replaced.
H lines contain generated source mutations then native construction, source/clone
states and interruption results. Unspecified high flag bits/padding are excluded.
"""
import random
from exe_oracle import ExeOracle, Fixture, oracle_arguments

TASK=ExeOracle.DATA
CLONE,ASSOC=TASK+0x1000,TASK+0x2000
FUNCTIONS=[(0x62EF20,0x62EF50,0x62EFC0),(0x62F080,0x62F0B0,0x62F120),
           (0x62EC60,0x62EC90,0x62ED00),(0x652EE0,0x652F10,0x652F80),
           (0x637250,0x637290,0x637280)]


def main():
    args=oracle_arguments(__doc__,seed=262)
    o=ExeOracle(args.exe)
    rng=random.Random(args.seed)
    fail=[False]
    allocations=[]
    def allocate(oracle,arg):
        allocations.append(arg(0))
        return 0 if fail[0] else CLONE
    o.service(0x61A5A0,allocate)

    def state(p):
        if not p:
            return [-999]*8
        association=o.read(p+8,'<I')[0]
        assert association in (0,ASSOC)
        flags=o.read(p+12,'<B')[0]
        return [*o.read(p+16,'<2i'),o.read(p+24,'<I')[0],o.read(p+28,'<H')[0],
                flags&1,(flags>>1)&1,(flags>>2)&1,int(bool(association))]

    with Fixture(args.fixture) as f:
        for kind,(ctor,clone_fn,interrupt) in enumerate(FUNCTIONS):
            for history in range(8):
                fail[0]=bool(history%2)
                mutation=[rng.randint(-0x80000000,0x7FFFFFFF),rng.randint(-0x80000000,0x7FFFFFFF),
                          rng.getrandbits(32),rng.randrange(65536),rng.randrange(256),history//2%2]
                o.uc.mem_write(TASK,bytes([rng.randrange(256)])*32)
                o.uc.mem_write(CLONE,bytes([rng.randrange(256)])*32)
                allocations.clear()
                o.call(ctor,this=TASK)
                out=state(TASK)
                o.write(TASK+16,'<2iIH',*mutation[:4])
                o.write(TASK+12,'<B',mutation[4])
                o.write(TASK+8,'<I',ASSOC if mutation[5] else 0)
                out.extend([o.call(interrupt,ASSOC,this=TASK)&255,o.call(interrupt,0,this=TASK)&255])
                clone=o.call(clone_fn,this=TASK)
                assert clone in (0,CLONE)
                out.extend([int(bool(clone)),*state(TASK),*state(clone)])
                if clone:
                    out.extend([o.call(interrupt,ASSOC,this=clone)&255,o.call(interrupt,0,this=clone)&255])
                else:
                    out.extend([-999]*2)
                assert allocations==[32]
                f.emit('H',kind,int(fail[0]),*mutation,*out)


if __name__=='__main__':
    main()
