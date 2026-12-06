"""Whole-body oracle for issue #23: ThrowControl, throw Clone and Tired.
Native task bodies, secondary-slot manager, ControlThrow, entity references,
clothes motion-group lookup, animation lookup and timer branches execute as-is.
Allocation and animation blend are services; synthetic input virtual receivers
record secondary abort and SetMoveAnim. No original task logic is replaced.
Generated using new_oracle.py/ExeOracle; fixtures stay in the build tree.
"""
from itertools import product

from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments, s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX

ROOT = ExeOracle.DATA
THROW = ROOT + 0x1000
POOL = ROOT + 0x2000
PED = ROOT + 0x4000
PLAYER = ROOT + 0x5000
INTEL = ROOT + 0x6000
TARGET = ROOT + 0x7000
POINT = ROOT + 0x8000
ANIM = ROOT + 0x9000
OTHER_ANIM = ROOT + 0xA000
CLUMP = ROOT + 0xB000
CD = ROOT + 0xC000
VT = ROOT + 0xD000
REFS = ROOT + 0xE000
GROUPS = ROOT + 0x10000
BLOCK = ROOT + 0x11000
EVENT = ROOT + 0x12000
TYPE = ExeOracle.STOP + 0x100
ABORT = ExeOracle.STOP + 0x200
MOVE = ExeOracle.STOP + 0x300
TIME = 0xB7CB84
SLOT = INTEL + 0x18


class Oracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.service(0x61A5A0, self.allocate)
        self.service(0x4D4610, self.blend)
        self.service(ABORT, self.abort_input, pop=12)
        self.service(MOVE, self.move_input)
        self.uc.mem_write(TYPE, b'\x8b\x41\x40\xc3')  # input virtual GetTaskType, reads data
        self.uc.hook_add(UC_HOOK_CODE, lambda *args: self.trace.extend([5]), begin=0x681B60, end=0x681B60)
        self.uc.hook_add(UC_HOOK_CODE, lambda *args: self.trace.extend([3, 10]), begin=0x4D68B0, end=0x4D68B0)
        self.groups_pointer = self.read(0x15634CC, '<I')[0] ^ self.read(0x1560848, '<I')[0]

    def allocate(self, o, arg):
        result = POOL + 0x100 * self.allocations
        self.allocations += 1
        return result

    def blend(self, o, arg):
        assert arg(0) == CLUMP
        self.trace.extend([2, arg(1), arg(2), arg(3)])
        return ANIM if self.blend_present else 0

    def abort_input(self, o, arg):
        assert self.uc.reg_read(UC_X86_REG_ECX) == THROW
        self.trace.extend([4, s32(arg(1)), int(arg(2) == EVENT) if arg(2) else 0, int(arg(0) == PED)])
        return self.abort_answer

    def move_input(self, o, arg):
        assert self.uc.reg_read(UC_X86_REG_ECX) == PED
        self.trace.extend([1, self.read(PED + 0x534, '<i')[0], self.read(ROOT + 12, '<I')[0], self.read(ROOT + 20, '<B')[0]])

    def reset(self, now=100):
        self.zero(ROOT, 0x13000)
        self.allocations = 0
        self.trace = []
        self.abort_answer = 1
        self.blend_present = 1
        self.write(TIME, '<I', now)
        self.write(PED, '<I', VT)
        self.write(PED + 0x18, '<I', CLUMP)
        self.write(PED + 0x47C, '<I', INTEL)
        self.write(PED + 0x534, '<i', 6)
        self.write(PED + 0x55C, '<f', .75)
        self.write(PED + 4, '<fff', 1., 2., 3.)
        self.write(TARGET + 4, '<fff', -3., 4., 9.)
        self.write(0xB7CD74, '<B', 0)
        self.write(0xB7CD98, '<I', PLAYER)
        self.write(VT + 0x5C, '<I', MOVE)
        self.write(VT + 0x10, '<I', TYPE)
        self.write(VT + 0x18, '<I', ABORT)
        for i in range(32):
            self.write(REFS + 8 * i, '<II', REFS + 8 * (i + 1) if i < 31 else 0, 0)
        self.write(0xBA1768, '<I', REFS)
        self.write(0xB5F878, '<I', 0x10)
        self.write(CLUMP + 0x10, '<I', CD)
        self.write(ANIM + 0x2C, '<h', 10)
        self.write(OTHER_ANIM + 0x2C, '<h', 10)
        self.write(ANIM + 0x1C, '<f', 2.)

    def target(self, p):
        assert p in (0, TARGET)
        return 1 if p else -1

    def throw_state(self, ptr):
        if not ptr: return [-1] * 10
        return [*self.read(ptr + 8, '<BBB'), int(bool(self.read(ptr + 12, '<I')[0])),
                self.target(self.read(ptr + 16, '<I')[0]), *self.read(ptr + 20, '<III'), self.read(ptr + 32, '<I')[0], 1018]

    def input_throw(self, slot, aborting=0):
        if not slot: return
        self.write(SLOT, '<I', THROW)
        self.write(THROW, '<I', VT)
        self.write(THROW + 0x40, '<I', 1018 if slot == 2 else 999)
        self.write(THROW + 8, '<B', aborting)
        self.write(THROW + 20, '<fff', 9., 8., 7.)
        self.write(THROW + 32, '<I', 12)

    def clones(self, target, point, now, has_point):
        self.reset(now)
        self.write(POINT, '<III', *point)
        self.call(0x61F8B0, TARGET if target else 0, POINT if has_point else 0, this=ROOT)
        self.write(ROOT + 8, '<BB', 1, 1)
        clone = self.call(0x6230B0, this=ROOT)
        out = [self.call(0x61F940, this=clone), *self.read(clone + 8, '<BB'),
               self.target(self.read(clone + 12, '<I')[0]), *self.read(clone + 16, '<III')]
        self.call(0x61F660, TARGET if target else 0, *point, this=THROW)
        self.write(THROW + 8, '<BBB', 1, 1, 1)
        self.write(THROW + 12, '<I', ANIM)
        self.write(THROW + 32, '<I', 12)
        cloned_throw = self.call(0x623030, this=THROW)
        assert self.call(0x61F6F0, this=cloned_throw) == 1018
        return out + self.throw_state(cloned_throw) + list(self.read(ROOT + 8, '<BB')) + list(self.read(THROW + 8, '<BBB'))

    def process(self, finished, started, slot, aborting, target, point):
        self.reset()
        self.write(POINT, '<III', *point)
        self.call(0x61F8B0, TARGET if target else 0, POINT, this=ROOT)
        self.write(ROOT + 8, '<BB', finished, started)
        self.input_throw(slot, aborting)
        result = self.call(0x61F9F0, PED, this=ROOT) & 255
        secondary = self.read(SLOT, '<I')[0]
        typ = self.call(self.read(self.read(secondary, '<I')[0] + 0x10, '<I')[0], this=secondary) if secondary else -1
        out = [result, *self.read(ROOT + 8, '<BB'), self.read(PED + 0x534, '<i')[0],
               self.read(PED + 0x55C, '<I')[0], typ]
        return out + self.throw_state(secondary if typ == 1018 else 0) + self.trace

    def abort(self, slot, priority, event, answer):
        self.reset()
        self.call(0x61F8B0, 0, 0, this=ROOT)
        self.input_throw(slot)
        self.abort_answer = answer
        result = self.call(0x61F9B0, PED, priority, EVENT if event else 0, this=ROOT) & 255
        return [result, *self.trace]

    def clothes(self, shape):
        self.write(0xB79380 + 21 * 4, '<f', 600. if shape in (1, 2) else 0.)
        self.write(0xB79380 + 23 * 4, '<f', 600. if shape == 3 else 0.)
        self.write(self.groups_pointer, '<I', GROUPS)
        for group in (55, 56): self.write(GROUPS + group * 20, '<I', BLOCK)
        self.write(BLOCK + 0x10, '<B', 0 if shape == 2 else 1)
        return self.call(0x5A81B0)

    def tired_state(self):
        return [self.read(ROOT + 8, '<i')[0], *self.read(ROOT + 12, '<II'), *self.read(ROOT + 20, '<BB'),
                int(bool(self.read(ROOT + 24, '<I')[0])), self.read(PED + 0x534, '<i')[0], self.read(ANIM + 0x1C, '<I')[0]]

    def tired(self, op, duration, now, kind, started, stopped, lookup, focus, shape):
        self.reset(now)
        self.call(0x630F20, duration, this=ROOT)
        motion = self.clothes(shape)
        self.write(0xB7CD98, '<I', PED if focus else PLAYER)
        if op == 0: # constructor/destructor must not touch the borrowed association.
            out = self.tired_state()
            self.call(0x630F60, this=ROOT)
            return motion, out + [self.read(ANIM + 0x1C, '<I')[0]]
        self.write(ROOT + 12, '<II', 100, duration & 0xFFFFFFFF)
        self.write(ROOT + 20, '<BB', started, stopped)
        self.write(ROOT + 24, '<I', ANIM if kind == 1 else 0)
        self.blend_present = kind != 2
        self.write(CD, '<I', ANIM + 4 if lookup == 1 else OTHER_ANIM + 4 if lookup == 2 else 0)
        result = self.call(0x630F70, PED, this=ROOT) if op == 1 else self.call(0x637970, PED, this=ROOT) if op == 2 else self.call(0x630FF0, PED, 2, 0, this=ROOT)
        out = [result & 255 if op in (2, 3) else 0, *self.tired_state(), *self.trace]
        self.call(0x630F60, this=ROOT)
        out += [self.read(ANIM + 0x1C, '<I')[0]]
        return motion, out


def main():
    args = oracle_arguments(__doc__)
    o = Oracle(args.exe)
    positions = [(0, 0, 0), (bits(-0.), 0, 0), (bits(3.), bits(4.), bits(5.)), (0, 0, bits(4.))]
    with Fixture(args.fixture) as f:
        for target, point, now, has_point in product([0, 1], positions, [0, 0xFFFFFFFF], [0, 1]):
            f.emit('C', target, has_point, *point, now, *o.clones(target, point, now, has_point))
        for values in product([0, 1], [0, 1], [0, 1, 2], [0, 1], [0, 1], positions):
            finished, started, slot, aborting, target, point = values
            f.emit('P', finished, started, slot, aborting, target, *point, *o.process(*values))
        for values in product([0, 1, 2], [-1, 0, 1, 2, 3], [0, 1], [0, 1]):
            f.emit('A', *values, *o.abort(*values))
        for duration in [-0x80000000, -1, 0, 1, 100, 0x7FFFFFFF]:
            inputs = [0, duration, 100, 0, 0, 0, 0, 0, 0]
            motion, out = o.tired(*inputs)
            f.emit('T', *inputs, motion, *out)
        for duration, now, focus, shape, stopped in product([-1, 0, 100], [0, 100, 0xFFFFFFFF], [0, 1], [0, 1, 2, 3], [0, 1]):
            inputs = [1, duration, now, 0, 0, stopped, 1, focus, shape]
            motion, out = o.tired(*inputs)
            f.emit('T', *inputs, motion, *out)
        for duration, now, kind, started, stopped, lookup in product([-1, 0, 1, 100], [0, 99, 100, 101, 0xFFFFFFFF], [0, 1, 2], [0, 1], [0, 1], [0, 1, 2]):
            inputs = [2, duration, now, kind, started, stopped, lookup, 0, 0]
            motion, out = o.tired(*inputs)
            f.emit('T', *inputs, motion, *out)
        for kind, lookup in product([0, 1], [0, 1, 2]):
            inputs = [3, 100, 100, kind, 1, 0, lookup, 0, 0]
            motion, out = o.tired(*inputs)
            f.emit('T', *inputs, motion, *out)


if __name__ == '__main__':
    main()
