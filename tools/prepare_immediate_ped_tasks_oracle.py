"""Immediate task lifecycle and auto-driver setup: real EXE entries/callees, CW=0x7F.

Only task allocation is serviced. Road joining runs on an empty native path graph;
its general graph behavior is outside this fixture. Reference lifecycle runs natively.
"""
import random
from exe_oracle import ExeOracle, Fixture, oracle_arguments
from unicorn import UC_HOOK_CODE

TASK, CLONE, PED, CAR, REFS, MATRIX = [ExeOracle.DATA + i * 0x1000 for i in range(6)]


def main():
    args = oracle_arguments(__doc__, seed=29)
    o, rng = ExeOracle(args.exe), random.Random(args.seed)
    allowed, size = True, 12
    trace = []
    def allocate(_, arg):
        assert arg(0) == size
        trace.append(3)
        return CLONE if allowed else 0
    o.service(0x61A5A0, allocate)
    for address, tag in [(0x571B70, 1), (0x571A00, 2), (0x42F5A0, 4)]:
        o.uc.hook_add(UC_HOOK_CODE, lambda uc, a, n, user, tag=tag: trace.append(tag), begin=address, end=address)

    def setup():
        for at in [TASK, CLONE, PED, CAR]: o.zero(at, 0x1000)
        o.write(0xBA1768, '<I', REFS)
        for i in range(4): o.write(REFS + 8*i, '<II', REFS + 8*(i+1) if i<3 else 0, 0)
        trace.clear()

    def references():
        at, = o.read(CAR + 0x24, '<I')
        count = 0
        while at:
            count += 1
            assert count < 5
            at, = o.read(at, '<I')
        return count

    with Fixture(args.fixture) as f:
        for i in range(256):
            setup(); size = 12; allowed = bool(i&1)
            enabled, flags = (i>>1)&1, rng.getrandbits(32)
            o.write(TASK+4, '<I', PED)
            o.call(0x62F590, enabled, this=TASK)
            o.write(PED+0x46C, '<I', flags)
            result = o.call(0x62F5E0, PED, this=TASK)&255
            initial_parent = o.read(TASK+4, '<I')[0]
            o.write(TASK+4, '<I', PED)
            cloned = o.call(0x635BD0, this=TASK)
            clone_parent, clone_enabled = (o.read(CLONE+4, '<I')[0], o.read(CLONE+8, '<B')[0]) if cloned else (0,0)
            priority = [0,1,2,-1,-2147483648,2147483647][i%6]
            f.emit('S', enabled, flags, int(allowed), priority, initial_parent, o.call(0x62F5B0, this=TASK),
                result, o.read(PED+0x46C, '<I')[0], o.call(0x62F5C0, PED, priority, 0, this=TASK)&255,
                int(bool(cloned)), int(bool(clone_parent)), clone_enabled)
        for i in range(128):
            setup(); size = 12; allowed = bool(i&1)
            present, disappear = bool(i&2), bool(i&4)
            o.call(0x648F40, CAR if present else 0, this=TASK)
            parent = int(bool(o.read(TASK+4, '<I')[0]))
            refs = references()
            o.write(TASK+4, '<I', PED)
            cloned = o.call(0x64A2F0, this=TASK)
            cp = int(bool(o.read(CLONE+4, '<I')[0])) if cloned else 0
            cv = int(bool(o.read(CLONE+8, '<I')[0])) if cloned else 0
            refs_clone = references()
            if disappear: o.call(0x571A40, this=CAR)
            target = int(bool(o.read(TASK+8, '<I')[0]))
            if cloned: o.call(0x648FC0, this=CLONE)
            after_clone = references()
            o.call(0x648FC0, this=TASK)
            priority = [0,1,2,-1,-2147483648,2147483647][i%6]
            f.emit('L', int(present), int(allowed), int(disappear), priority, parent, refs, int(bool(cloned)), cp, cv,
                refs_clone, target, after_clone, references(), o.call(0x648FA0, this=TASK),
                o.call(0x648FB0, PED, priority, 0, this=TASK)&255, len(trace), *trace)
        for i in range(256):
            setup(); size = 16; allowed = bool(i&1)
            finished, anim = bool(i&2), bool(i&4)
            o.write(TASK, '<IIB', 0x870A94, PED, int(finished))
            o.write(TASK+12, '<I', CAR if anim else 0)
            cloned = o.call(0x6927B0, this=TASK)
            output = [int(bool(o.read(CLONE+4, '<I')[0])), o.read(CLONE+8, '<B')[0],
                int(bool(o.read(CLONE+12, '<I')[0]))] if cloned else [0]*3
            f.emit('F', int(allowed), int(finished), int(anim), int(bool(cloned)), *output,
                o.call(0x690BA0, this=TASK), o.read(TASK+8, '<B')[0], int(bool(o.read(TASK+12, '<I')[0])))
        for i in range(256):
            setup()
            packed, flags, lower = rng.getrandbits(8), rng.getrandbits(32), rng.getrandbits(32)
            mission, cruise = rng.getrandbits(8), rng.getrandbits(8)
            nodes = [rng.getrandbits(16) for _ in range(6)]
            navi = [rng.getrandbits(16) for _ in range(3)]
            count = rng.randrange(9)
            o.write(TASK+8, '<I', CAR)
            o.write(CAR+0x14, '<I', MATRIX)
            o.zero(MATRIX, 64)
            o.write(MATRIX+0x10, '<f', 1.0)
            o.write(MATRIX+0x30, '<fff', float(i%8), float(i%11), 0.0)
            o.write(CAR+0x36, '<B', packed)
            o.write(CAR+0x428, '<II', flags, lower)
            o.write(CAR+0x3BA, '<B', mission); o.write(CAR+0x3D0, '<B', cruise)
            o.write(CAR+0x390, '<6H', *nodes); o.write(CAR+0x3A4, '<3H', *navi)
            o.write(CAR+0x418, '<H', count)
            trace.clear()
            result = o.call(0x649020, PED, this=TASK)&255
            f.emit('P', packed, flags, lower, mission, cruise, *nodes, *navi, count, result,
                o.read(CAR+0x36, '<B')[0], *o.read(CAR+0x428, '<II'), o.read(CAR+0x3BA, '<B')[0],
                o.read(CAR+0x3D0, '<B')[0], *o.read(CAR+0x390, '<6H'), *o.read(CAR+0x3A4, '<3H'),
                o.read(CAR+0x418, '<H')[0], len(trace), *trace)

if __name__ == '__main__':
    main()
