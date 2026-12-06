"""CTaskComplexFacial: all nine #302 entries, real native constructors and ped predicates.

Targets 690D20/690D80/690DA0/690DC0/690F30/690FC0/691230/691250/6928B0.
Also executes 61A390/61A3B0, 690C70, 48E750 (1562630), 5E0170, 5DF8F0,
and x87 conversion 821B40. Only allocation, CRT rand, RenderWare association lookup
and host-owned child virtual metadata/abort callbacks are services. No protection skips.

R: 22 input integers, then normalized result, RNG, task state, two current-child timers,
new-child description, clone state, callback trace length/trace and task type.
All objects are synthetic; output is ignored build data for facial_task_comparison.cpp.
"""
import random
from exe_oracle import ExeOracle, Fixture, oracle_arguments, s32
from unicorn.x86_const import UC_X86_REG_ECX

TASK, PED, CHILD, OTHER, NEW = (0x2000000 + 0x1000 * i for i in range(5))
VTABLE, GET_TYPE, ABORT = 0x2005000, 0x2006000, 0x2006010


class FacialOracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.seed, self.trace, self.mask = 1, [], 0
        self.service(0x821B1E, self.rand)
        self.service(0x61A5A0, self.allocate)
        self.service(0x4D68B0, self.animation)
        self.service(GET_TYPE, self.child_type)
        self.service(ABORT, self.abort, pop=12)
        self.write(VTABLE + 0x10, '<I', GET_TYPE)
        self.write(VTABLE + 0x18, '<I', ABORT)

    def rand(self, o, arg):
        self.seed = (self.seed * 214013 + 2531011) & 0xFFFFFFFF
        return (self.seed >> 16) & 32767

    def allocate(self, o, arg):
        self.trace.extend((1, arg(0)))
        if self.mask & 1:
            self.write(TASK + 0x14, '<i', -313)
            self.write(TASK + 0x1C, '<i', -727)
        self.size = arg(0)
        self.zero(NEW, 0x40)
        return 0 if self.fail else NEW

    def animation(self, o, arg):
        assert arg(0) == 0x1234
        self.trace.extend((4, arg(1)))
        return 0x123456 if self.animations & (1 if arg(1) == 12 else 2) else 0

    @staticmethod
    def handle(address):
        return {0: 0, CHILD: 1, OTHER: 2, NEW: 3}[address]

    def child_type(self, o, arg):
        child = self.uc.reg_read(UC_X86_REG_ECX)
        self.trace.extend((3, self.handle(child)))
        result = self.kind if child == CHILD else 303
        if self.mask & 4:
            self.write(TASK + 8, '<I', OTHER)
        return result

    def abort(self, o, arg):
        child = self.uc.reg_read(UC_X86_REG_ECX)
        self.trace.extend((2, self.handle(child), 11, s32(arg(1)), 0 if arg(2) == 0 else 12))
        assert arg(0) == PED
        if self.mask & 2:
            self.write(TASK + 8, '<I', OTHER)
        return int(bool(self.abort_result & (2 if arg(1) == 2 else 1)))

    def state(self, address):
        return [self.handle(self.read(address + 8, '<I')[0]),
                *self.read(address + 0x10, '<4i'), *self.read(address + 0xC, '<3B')]

    def timer(self, address):
        return [*self.read(address + 8, '<2I'), *self.read(address + 0x10, '<2B')]

    def case(self, values):
        (op, self.seed, ped_state, ped_type, self.kind, facial, chews, talking, stop,
         request, time, queued, qtime, now, started, stopped, self.fail,
         self.abort_result, self.animations, self.mask, priority, event) = values
        self.trace, self.size = [], 0
        self.zero(TASK, 0x40)
        self.zero(NEW, 0x40)
        self.write(TASK, '<3I', 0x870ADC, 0, CHILD)
        self.write(TASK + 0xC, '<3B', chews, talking, stop)
        self.write(TASK + 0x10, '<4i', request, time, queued, qtime)
        for address, kind in ((CHILD, facial), (OTHER, s32(facial + 1))):
            self.zero(address, 0x40)
            self.write(address, '<I', VTABLE)
            self.write(address + 8, '<2I', 0x10203040, 0x55667788)
            self.write(address + 0x10, '<2B', started, stopped)
            self.write(address + 0x14, '<2i', kind, -73)
        self.write(PED + 0x530, '<i', ped_state)
        self.write(PED + 0x598, '<i', ped_type)
        self.write(PED + 0x18, '<I', 0x1234)
        self.write(0xB7CB84, '<I', now)
        result = 0
        if op == 0:
            self.call(0x690D20, this=TASK)
        elif op == 1:
            result = self.handle(self.call(0x6928B0, this=TASK))
        elif op == 2:
            self.call(0x691230, request, time, queued, qtime, this=TASK)
        elif op == 3:
            self.call(0x691250, this=TASK)
        elif op == 4:
            result = self.call(0x690DA0, PED, priority, 0 if event == 0 else 0x2008000, this=TASK) & 255
        else:
            result = self.handle(self.call((0x690F30, 0x690DC0, 0x690FC0)[op - 5], PED, this=TASK))
        new = [0] * 7
        clone = [0] * 6
        if self.size and not self.fail:
            if self.size == 32:
                clone = [self.handle(self.read(NEW + 8, '<I')[0]),
                         self.read(NEW + 0x10, '<i')[0], self.read(NEW + 0x18, '<i')[0],
                         *self.read(NEW + 0xC, '<3B')]
            else:
                kind = self.call(self.read(self.read(NEW, '<I')[0] + 0x10, '<I')[0], this=NEW)
                new = [kind, self.read(NEW + 0x14, '<i')[0] if kind == 303 else 0,
                       self.read(NEW + (0x18 if kind == 303 else 0x14), '<i')[0], *self.timer(NEW)]
        return [result, self.seed, *self.state(TASK), *self.timer(CHILD), *self.timer(OTHER),
                *new, *clone, len(self.trace), *self.trace, self.call(0x690D80, this=TASK)]


def main():
    args = oracle_arguments(__doc__, seed=302)
    rng = random.Random(args.seed)
    cases = []
    for op in range(8):
        for i in range(512):
            cases.append([op, rng.getrandbits(32), rng.choice((0, 54, 55, 56)), rng.choice((0, 1, 4, -1)),
                          rng.choice((202, 303, 999)), rng.choice((-1, 0, 7, 8, 123)),
                          rng.randrange(2), rng.randrange(2), rng.randrange(2),
                          rng.choice((-1, 0, 7, 8, 123)), rng.choice((-2147483648, -1, 0, 1, 5000, 2147483647)),
                          rng.choice((-1, 0, 7, 8, 123)), rng.choice((-2147483648, -1, 0, 5000, 2147483647)),
                          rng.getrandbits(32), rng.randrange(2), rng.randrange(2), rng.randrange(5) == 0,
                          rng.randrange(4), rng.randrange(4), rng.randrange(8), rng.choice((-1, 0, 1, 2, 3)),
                          rng.randrange(2)])
    # Ensure precise chew probability boundary, clone RNG/allocation failure, matching timer
    # renewal with a stopped timer, queued work and allocation-callback duration changes.
    inverse = pow(214013, -1, 1 << 32)
    for value in (0, 22937, 22938, 23265, 23266, 32767):
        for op in (0, 1):
            row = cases[op * 512].copy()
            row[1] = (((value << 16) - 2531011) * inverse) & 0xFFFFFFFF
            row[16] = 0
            row[19] = 0
            cases.append(row)
    for stopped in (0, 1):
        for now in (0, 0x7FFFFFFF, 0xFFFFFFFF):
            cases.append([7, 1, 0, 4, 303, 7, 1, 0, 0, 7, -1, 8, 5000, now, 0, stopped, 0, 0, 0, 0, 2, 0])
    o = FacialOracle(args.exe)
    with Fixture(args.fixture) as f:
        for row in cases:
            # Fixture.emit requires Python ints, not bool objects in the textual output.
            values = list(map(int, row))
            f.emit('R', *values, *o.case(values))


if __name__ == '__main__':
    main()
