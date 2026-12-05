"""Run original car-set tasks with their real CarDrive, reference and animation-list callees.

Only CTask allocation is a service. Synthetic NPC mission ped, empty task manager /
clump, upright car, neither driver nor passenger: real CarDrive returns false in
vehicle and true out of vehicle. Base results are recorded as explicit delegate
inputs for the portable derived wrapper, not replaced inside the native execution.
"""
import itertools
import random
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX
from exe_oracle import ExeOracle, Fixture, oracle_arguments, s32

TASK, CLONE, VEHICLE, PED, REFS, INTELLIGENCE, MATRIX = [ExeOracle.DATA + i * 0x1000 for i in range(7)]
CTOR, DTOR, CLONER, TYPE = [0x6483B0, 0x63D6F0], [0x648430, 0x63D730], [0x64A0B0, 0x63DF10], [0x648410, 0x63D720]


def main():
    args = oracle_arguments(__doc__, seed=226)
    o = ExeOracle(args.exe)
    trace, base_results, base_targets = [], [], []
    allocation = [CLONE]
    expected_size = [16]
    def allocate(_, arg):
        assert arg(0) == expected_size[0]
        trace.append(3)
        return allocation[0]
    o.service(0x61A5A0, allocate)
    for address, tag in [(0x571B70, 1), (0x571A00, 2), (0x63C340, 4), (0x63C460, 5), (0x644470, 6), (0x63C670, 7)]:
        o.uc.hook_add(UC_HOOK_CODE, lambda uc, a, n, user, tag=tag: trace.append(tag), begin=address, end=address)
    for address in [0x64539D, 0x63D759]:
        o.uc.hook_add(UC_HOOK_CODE, lambda uc, a, n, user: base_results.append(uc.reg_read(UC_X86_REG_EAX) & 255), begin=address, end=address)
    o.uc.hook_add(UC_HOOK_CODE, lambda *args: base_targets.append(int(bool(o.read(TASK + 8, '<I')[0]))), begin=0x644470, end=0x644470)

    def setup():
        for p in [VEHICLE, PED, INTELLIGENCE]: o.zero(p, 0x1000)
        o.write(VEHICLE + 0x36, '<B', 2)
        o.write(VEHICLE + 0x14, '<I', MATRIX)
        o.zero(MATRIX, 64)
        o.write(MATRIX + 0x28, '<f', 1.0)
        o.write(PED + 0x47C, '<I', INTELLIGENCE)
        o.write(PED + 0x598, '<i', 4)
        o.write(PED + 0x484, '<B', 2)
        clump, blend = ExeOracle.DATA + 0x7000, ExeOracle.DATA + 0x8000
        o.write(0xB5F878, '<I', 0)
        o.write(PED + 0x18, '<I', clump)
        o.write(clump, '<I', blend)
        o.zero(blend, 0x40)
        o.write(0xBA1768, '<I', REFS)
        for i in range(4): o.write(REFS + 8 * i, '<2I', REFS + 8 * (i + 1) if i < 3 else 0, 0)
        trace.clear(); base_results.clear(); base_targets.clear()

    def construct(kind, present, param, duration, at=TASK):
        # Zero is a valid base object's initial nonsemantic padding; no dirty utility or anim.
        o.zero(at, 0x100)
        o.call(CTOR[kind], VEHICLE if present else 0, *([param] if kind == 0 else [param, duration]), this=at)

    def references():
        p, = o.read(VEHICLE + 0x24, '<I')
        count = 0
        while p:
            count += 1
            assert count < 5
            p, = o.read(p, '<I')
        return count

    def process(ped_has_vehicle, in_vehicle, now):
        o.write(PED + 0x58C, '<I', VEHICLE if ped_has_vehicle else 0)
        o.write(PED + 0x46C, '<I', in_vehicle * 0x100)
        o.write(0xB7CB84, '<I', now)
        base_results.clear(); base_targets.clear()
        result = o.call(0x645370, PED, this=TASK) & 255
        assert len(base_results) == len(base_targets) == 1
        return [base_results[0], base_targets[0], result, int(bool(o.read(TASK + 8, '<I')[0])),
                s32(o.read(TASK + 0x60, '<I')[0]), *o.read(VEHICLE + 0x3BB, '<BI')]

    edges = [-2147483648, -1, 0, 1, 8, 10, 18, 255, 256, 511, 65536, 2147483647]
    times = [0, 1, 100, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFE, 0xFFFFFFFF]
    with Fixture(args.fixture) as f:
        for kind, present, success, disappear, param in itertools.product(range(2), range(2), range(2), range(2), edges):
            setup(); expected_size[0] = 16 if kind == 0 else 104
            duration = (param * 17) & 0xFFFFFFFF
            construct(kind, present, param, duration)
            before = [o.call(TYPE[kind], this=TASK), int(bool(o.read(TASK + 4, '<I')[0])), int(bool(o.read(TASK + 8, '<I')[0])),
                      s32(o.read(TASK + (12 if kind == 0 else 0x60), '<I')[0]), o.read(TASK + 0x64, '<I')[0] if kind else 0, references()]
            o.write(TASK + 4, '<I', 0x12345678)
            allocation[0] = CLONE if success else 0
            clone = o.call(CLONER[kind], this=TASK)
            copied = [int(bool(clone)), int(bool(o.read(CLONE + 4, '<I')[0])) if clone else 0,
                      int(bool(o.read(CLONE + 8, '<I')[0])) if clone else 0,
                      s32(o.read(CLONE + (12 if kind == 0 else 0x60), '<I')[0]) if clone else 0,
                      o.read(CLONE + 0x64, '<I')[0] if clone and kind else 0, references()]
            if disappear: o.call(0x571A40, this=VEHICLE)
            if clone: o.call(DTOR[kind], this=clone)
            after_clone = references()
            o.call(DTOR[kind], this=TASK)
            f.emit('L', kind, present, success, disappear, param, duration, *before, *copied, after_clone, references(), len(trace), *trace)
        rng = random.Random(args.seed)
        cases = list(itertools.product(range(2), range(2), range(2), edges, times))
        cases += [(rng.randrange(2), rng.randrange(2), rng.randrange(2), s32(rng.getrandbits(32)), rng.getrandbits(32)) for _ in range(1024)]
        for index, (present, ped_vehicle, in_vehicle, action, now) in enumerate(cases):
            setup()
            duration = times[index % len(times)]
            initial_action, initial_finish = [0, 7, 128, 255][index % 4], (now - 100) & 0xFFFFFFFF
            construct(1, present, action, duration)
            o.write(VEHICLE + 0x3BB, '<BI', initial_action, initial_finish)
            trace.clear()
            values = process(ped_vehicle, in_vehicle, now)
            f.emit('P', present, ped_vehicle, in_vehicle, action, duration, initial_action, initial_finish, now, *values, len(trace), *trace)
        for present, priority, getting_in, now in itertools.product(range(2), [-2147483648, -1, 0, 1, 2, 3, 2147483647], range(2), times):
            setup(); construct(1, present, 7, 100)
            o.write(TASK + 0x5C, '<B', 8 | (32 if getting_in else 0))
            o.write(0xB7CB84, '<I', now)
            o.write(VEHICLE + 0x3BB, '<BI', 127, 0xFFFFFFFE)
            trace.clear(); base_results.clear()
            result = o.call(0x63D740, PED, priority, 0, this=TASK) & 255
            f.emit('A', present, priority, getting_in, now, base_results[0], result, *o.read(VEHICLE + 0x3BB, '<BI'), len(trace), *trace)
        for priority in [-2147483648, -1, 0, 1, 2, 2147483647]:
            setup(); construct(0, 1, 10, 0)
            f.emit('S', priority, o.call(0x648420, PED, priority, 0, this=TASK) & 255)
        for case, action in enumerate([1, 7, 255, 256, -1, -2147483648]):
            setup(); construct(1, 0, action, 100)
            for step in range(5):
                now = (0xFFFFFFFE + step) & 0xFFFFFFFF
                clear = step == 3
                if clear: o.write(VEHICLE + 0x3BB, '<B', 0)
                trace.clear()
                values = process(step != 0, step != 0, now)
                f.emit('T', case, step, action, 100, int(clear), int(step != 0), int(step != 0), now, *values, len(trace), *trace)
            # Successful base abort clears at now, even while another action is active.
            o.write(VEHICLE + 0x3BB, '<BI', 7, 123)
            o.write(PED + 0x46C, '<I', 0)
            o.write(0xB7CB84, '<I', 77)
            trace.clear(); base_results.clear()
            result = o.call(0x63D740, PED, 1, 0, this=TASK) & 255
            f.emit('U', case, base_results[0], result, *o.read(VEHICLE + 0x3BB, '<BI'), len(trace), *trace)

if __name__ == '__main__':
    main()
