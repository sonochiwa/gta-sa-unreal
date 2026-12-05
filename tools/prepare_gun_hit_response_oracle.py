"""Whole-body oracle for CTaskComplexHitByGunResponse (issue #311).
Generated with new_oracle.py; original constructors, factory, clone, control,
abort gate and destruction execute in ExeOracle. Only task allocation/free are
host services. A synthetic input child's virtual abort/destructor receivers
record forwarding and ownership; separate cases destroy the real native children.
No animation files or game bytes are written to the repository.
"""
from itertools import product

from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments, s32
from unicorn.x86_const import UC_X86_REG_ECX

ROOT = ExeOracle.DATA
POOL = ROOT + 0x1000
PROBE = ROOT + 0x5000
VT = ROOT + 0x6000
EVENT = ROOT + 0x7000
PED = ROOT + 0x8000
ANIM = ROOT + 0x9000
ABORT = ExeOracle.STOP + 0x100
DELETE = ExeOracle.STOP + 0x200


class Oracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.service(0x61A5A0, self.allocate)
        self.service(0x61A5B0, self.free)
        # These receivers belong only to the synthetic input object, not EXE code.
        self.service(ABORT, self.abort_probe, pop=12)
        self.service(DELETE, self.delete_probe, pop=4)

    def allocate(self, o, arg):
        result = POOL + 0x100 * self.allocations
        self.allocations += 1
        return result

    def free(self, o, arg):
        self.frees += 1

    def abort_probe(self, o, arg):
        assert self.uc.reg_read(UC_X86_REG_ECX) == PROBE
        self.calls += 1
        self.forwarded = [s32(arg(1)), self.read(arg(2) + 4, '<i')[0] if arg(2) else 0,
                          int(arg(0) == PED)]
        return self.answer

    def delete_probe(self, o, arg):
        assert self.uc.reg_read(UC_X86_REG_ECX) == PROBE and arg(0) == 1
        self.deleted += 1

    def reset(self, side):
        self.zero(ROOT, 0xA000)
        self.allocations = self.frees = self.calls = self.deleted = 0
        self.forwarded = [-99, -99, 0]
        self.call(0x631DD0, side, this=ROOT)

    def typ(self, obj):
        return self.call(self.read(self.read(obj, '<I')[0] + 0x10, '<I')[0], this=obj)

    def construction(self, side):
        self.reset(side)
        out = [self.typ(ROOT), int(self.read(ROOT + 4, '<I')[0] == 0),
               int(self.read(ROOT + 8, '<I')[0] == 0), self.read(ROOT + 12, '<i')[0]]
        child = self.call(0x631E50, PED, this=ROOT)
        out += [int(bool(child))]
        out += ([self.typ(child), *self.read(child + 0x10, '<iiI'),
                 int(bool(self.read(child + 8, '<I')[0])), self.read(child + 12, '<B')[0] & 7]
                if child else [0] * 6)
        self.write(ROOT + 4, '<I', PROBE)
        self.call(0x61A430, child, this=ROOT)
        clone = self.call(0x636640, this=ROOT)
        out += [int(bool(clone)), self.typ(clone), self.read(clone + 12, '<i')[0],
                int(self.read(clone + 4, '<I')[0] == 0), int(self.read(clone + 8, '<I')[0] == 0)]
        out += [int(self.call(0x631F70, PED, this=ROOT) == child),
                int(self.call(0x631E40, PED, this=ROOT) == 0),
                int(self.read(ROOT + 4, '<I')[0] == PROBE),
                int(self.read(ROOT + 8, '<I')[0] == child)]
        self.call(0x631E30, this=clone)
        self.call(0x631E30, this=ROOT)
        assert self.frees == int(bool(child))
        return out

    def abort_case(self, priority, answer, event):
        self.reset(2)
        self.answer = answer
        self.write(PROBE, '<I', VT)
        self.write(VT, '<I', DELETE)
        self.write(VT + 0x18, '<I', ABORT)
        self.write(EVENT + 4, '<i', event)
        self.call(0x61A430, PROBE, this=ROOT)
        result = self.call(0x631E00, PED, priority, EVENT if event else 0, this=ROOT) & 0xFF
        self.call(0x631E30, this=ROOT)
        return [result, self.calls, *self.forwarded, self.deleted]

    def destruction(self, side, present, hold, amount, delta, flags):
        self.reset(side)
        child = self.call(0x631E50, PED, this=ROOT)
        self.call(0x61A430, child, this=ROOT)
        self.write(child + 8, '<I', ANIM if present else 0)
        self.write(child + 12, '<B', hold * 4)
        self.write(ANIM + 0x18, '<II', amount, delta)
        self.write(ANIM + 0x2E, '<H', flags)
        self.write(ANIM + 0x34, '<II', 0x123456, ROOT)
        self.call(0x631E30, this=ROOT)
        assert self.frees == 1
        return [self.read(ANIM + 0x2E, '<H')[0], self.read(ANIM + 0x1C, '<I')[0],
                int(self.read(ANIM + 0x34, '<I')[0] == 0x123456)]


def main():
    args = oracle_arguments(__doc__)
    o = Oracle(args.exe)
    with Fixture(args.fixture) as f:
        for side in [0, 1, 2, 3, -1, 4, 256, 0x7FFFFFFF, -0x80000000]:
            f.emit('C', side, *o.construction(side))
        for priority, answer, event in product([-0x80000000, -2, -1, 0, 1, 2, 3, 0x7FFFFFFF], [0, 1], [0, 9, 32]):
            f.emit('A', priority, answer, event, *o.abort_case(priority, answer, event))
        for side in range(4):
            f.emit('D', side, 0, 0, bits(0.5), bits(2), 0,
                   *o.destruction(side, 0, 0, bits(0.5), bits(2), 0))
            for hold, amount, delta, flags in product([0, 1], [-1., 0., 0.5], [-4., -0., 2.], [0, 16]):
                inputs = [side, 1, hold, bits(amount), bits(delta), flags]
                f.emit('D', *inputs, *o.destruction(*inputs))


if __name__ == '__main__':
    main()
