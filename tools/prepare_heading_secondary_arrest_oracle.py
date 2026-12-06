"""Issue #26: heading IK, secondary behaviour ownership, anim init, arrest cleanup.
Whole native task bodies execute; only allocation, camera visibility and IK
presentation requests are serviced. Synthetic input task virtuals implement
clone/abort/delete. Native TaskManager, IK predicates and CEntity refs execute.
Generated with new_oracle.py/ExeOracle; fixtures are build-only.
"""
from itertools import product

from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments, s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP

ROOT = ExeOracle.DATA
POOL = ROOT + 0x1000
PED = ROOT + 0x3000
TARGET = ROOT + 0x4000
INTEL = ROOT + 0x5000
IK = ROOT + 0x6000
LOOK = ROOT + 0x7000
PARENT = ROOT + 0x8000
VT = ROOT + 0x9000
PROTO = ROOT + 0xA000
COPY = ROOT + 0xB000
CURRENT = ROOT + 0xC000
ANIM = ROOT + 0xD000
REFS = ROOT + 0xE000
EVENT = ROOT + 0xF000
EVT = ROOT + 0x10000
TYPE = ExeOracle.STOP + 0x100
EVENT_TYPE = ExeOracle.STOP + 0x120
ZERO = ExeOracle.STOP + 0x200
ONE = ExeOracle.STOP + 0x210
CLONE = ExeOracle.STOP + 0x300
ABORT = ExeOracle.STOP + 0x400
DELETE = ExeOracle.STOP + 0x500


class Oracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.service(0x61A5A0, self.allocate)
        self.service(0x534540, lambda o, a: self.on_screen)
        self.service(0x618970, self.look_at, pop=44)
        self.service(0x618280, self.abort_look, pop=8)
        self.service(CLONE, self.clone_input)
        self.service(ABORT, self.abort_input, pop=12)
        self.service(DELETE, self.delete_input, pop=4)
        self.uc.mem_write(TYPE, b'\x8b\x41\x40\xc3')
        self.uc.mem_write(EVENT_TYPE, b'\x8b\x41\x44\xc3')
        self.uc.mem_write(ZERO, b'\x31\xc0\xc3')
        self.uc.mem_write(ONE, b'\xb8\x01\x00\x00\x00\xc3')
        self.uc.hook_add(UC_HOOK_CODE, self.install, begin=0x681B60, end=0x681B60)
        self.uc.hook_add(UC_HOOK_CODE, self.cleanup, begin=0x571A00, end=0x571A00)
        self.pad = self.call(0x53FB70, 0)

    def allocate(self, o, arg):
        return POOL

    def token(self, value):
        return {0: 0, PROTO: 1, COPY: 2, CURRENT: 3}[value]

    def clone_input(self, o, arg):
        source = self.uc.reg_read(UC_X86_REG_ECX)
        self.trace.extend([2, self.token(source)])
        self.write(COPY, '<I', VT)
        return COPY

    def abort_input(self, o, arg):
        self.trace.extend([1, self.token(self.uc.reg_read(UC_X86_REG_ECX)), s32(arg(1))])
        assert arg(0) == PED and arg(2) == 0
        return self.answer

    def delete_input(self, o, arg):
        assert arg(0) == 1
        self.trace.extend([3, self.token(self.uc.reg_read(UC_X86_REG_ECX))])

    def install(self, uc, address, size, data):
        # Observe arguments without replacing TaskManager.
        sp = uc.reg_read(UC_X86_REG_ESP)
        task, slot = self.read(sp + 4, '<II')
        self.trace.extend([4, self.token(task), slot])

    def cleanup(self, uc, address, size, data):
        callback = self.read(ANIM + 0x34, '<I')[0] != 0x4D1390
        self.trace.extend([5, int(callback), self.read(TARGET + 0x530, '<i')[0]])

    def look_at(self, o, arg):
        assert arg(1) == PED and arg(2) == 0 and arg(10) == 0
        self.trace.extend([6, arg(2), arg(3), s32(arg(4)), *self.read(arg(5), '<III'),
                           arg(6), arg(7), arg(8), arg(9)])

    def abort_look(self, o, arg):
        assert arg(0) == PED
        self.trace.extend([7, arg(1)])

    def reset(self):
        self.zero(ROOT, 0x11000)
        self.trace = []
        self.answer = self.on_screen = 1
        self.write(PED + 0x47C, '<I', INTEL)
        self.write(PED + 4, '<fff', 1., 2., 3.)
        self.write(0xB7CD74, '<B', 0)
        self.write(0xB7CD98, '<I', TARGET)
        self.write(VT, '<7I', DELETE, CLONE, ZERO, ONE, TYPE, ZERO, ABORT)
        self.write(PROTO, '<I', VT)
        self.write(CURRENT, '<I', VT)
        for i in range(32): self.write(REFS + 8 * i, '<II', REFS + 8 * (i + 1) if i < 31 else 0, 0)
        self.write(0xBA1768, '<I', REFS)

    def heading(self, doing, focus, disabled, screen, kind, parent, angle):
        self.reset()
        self.call(0x667E20, angle, bits(.5), bits(.2), this=ROOT)
        self.write(ROOT + 20, '<B', doing)
        self.write(0xB7CD98, '<I', PED if focus else TARGET)
        self.write(self.pad + 0x10E, '<H', disabled)
        self.on_screen = screen
        self.write(INTEL + 4 + 0x14 + 5 * 4, '<I', IK if kind else 0)
        self.write(IK + 8, '<I', LOOK if kind >= 2 else 0)
        self.write(LOOK + 0x28, '<I', TARGET if kind == 3 else 0)
        if parent >= 0:
            self.write(ROOT + 4, '<I', PARENT)
            self.write(PARENT, '<I', VT)
            self.write(PARENT + 0x40, '<I', parent)
        self.call(0x667F20, PED, this=ROOT)
        return [self.read(ROOT + 20, '<B')[0] & 1, *self.trace]

    def quit(self, doing, kind):
        self.reset()
        self.write(ROOT + 20, '<B', doing)
        self.write(INTEL + 4 + 0x14 + 5 * 4, '<I', IK if kind else 0)
        self.write(IK + 8, '<I', LOOK if kind >= 2 else 0)
        self.call(0x667E80, PED, this=ROOT)
        return [self.read(ROOT + 20, '<B')[0] & 1, *self.trace]

    def heading_clone(self, heading, rate, tolerance):
        self.reset()
        self.call(0x667E20, heading, rate, tolerance, this=ROOT)
        self.write(ROOT + 4, '<I', PARENT)
        self.write(ROOT + 20, '<B', 1)
        clone = self.call(0x66CCF0, this=ROOT)
        return [self.call(0x667E60, this=clone), int(self.read(clone + 4, '<I')[0] == 0),
                self.read(clone + 20, '<B')[0] & 1, *self.read(clone + 8, '<III'),
                int(self.read(ROOT + 4, '<I')[0] == PARENT), self.read(ROOT + 20, '<B')[0] & 1]

    def secondary(self, op, add, slot, proto, current, answer):
        self.reset()
        self.answer = answer
        self.call(0x691270, add, slot, PROTO if proto else 0, this=ROOT)
        self.write(INTEL + 4 + 0x14 + slot * 4, '<I', CURRENT if current else 0)
        if op == 0:
            clone = self.call(0x692910, this=ROOT)
            out = [self.call(0x6912A0, this=clone), self.read(clone + 8, '<B')[0], self.read(clone + 12, '<i')[0],
                   self.token(self.read(clone + 16, '<I')[0]), self.token(self.read(ROOT + 16, '<I')[0])]
            self.call(0x6912C0, this=clone)
        else:
            out = [self.call(0x691320, PED, this=ROOT) & 255,
                   self.token(self.read(INTEL + 4 + 0x14 + slot * 4, '<I')[0]), self.token(self.read(ROOT + 16, '<I')[0])]
        self.call(0x6912C0, this=ROOT)
        return out + self.trace

    def arrest(self, op, anim, target, ped_type, in_car, state, priority, event, calculated, fatal):
        self.reset()
        self.call(0x68B620, TARGET if target else 0, this=ROOT)
        self.write(ROOT + 16, '<I', ANIM if anim else 0)
        self.write(TARGET + 0x598, '<i', ped_type)
        self.write(TARGET + 0x46C, '<I', 0x100 if in_car else 0)
        self.write(TARGET + 0x474, '<I', 0x40)
        self.write(TARGET + 0x530, '<i', state)
        self.write(ANIM + 0x1C, '<f', 2.)
        self.write(ANIM + 0x30, '<III', 2, 0x123456, ROOT)
        if op == 0:
            self.call(0x68B690, this=ROOT)
            out = []
        else:
            self.write(EVENT, '<I', EVT)
            self.write(EVT + 4, '<I', EVENT_TYPE)
            self.write(EVENT + 0x44, '<i', event)
            self.write(EVENT + 0x40, '<I', calculated)
            self.write(EVENT + 12, '<B', fatal)
            result = self.call(0x68B740, PED, priority, EVENT if event >= 0 else 0, this=ROOT) & 255
            out = [result, int(bool(self.read(ROOT + 16, '<I')[0]))]
        return out + [self.read(TARGET + 0x530, '<i')[0], int(bool(self.read(TARGET + 0x474, '<I')[0] & 0x40)),
                      int(self.read(ANIM + 0x34, '<I')[0] != 0x4D1390), self.read(ANIM + 0x30, '<I')[0],
                      self.read(ANIM + 0x1C, '<I')[0], *self.trace]


def main():
    args = oracle_arguments(__doc__)
    o = Oracle(args.exe)
    with Fixture(args.fixture) as f:
        for doing, focus, disabled, screen, kind, parent in product([0, 1], [0, 1], [0, 1], [0, 1], range(4), [-1, 917, 939, 999]):
            v = [doing, focus, disabled, screen, kind, parent, bits(.7)]
            f.emit('H', *v, *o.heading(*v))
        for angle in [-3.1415927, -1.5707964, -1., -0., 0., 1., 1.5707964, 3.1415927]:
            v = [0, 0, 1, 1, 0, -1, bits(angle)]
            f.emit('H', *v, *o.heading(*v))
        for doing, kind in product([0, 1], range(4)): f.emit('Q', doing, kind, *o.quit(doing, kind))
        for v in [(bits(0.), bits(.5), bits(.2)), (bits(-0.), bits(-1.), 0), (0x7FC12345, 0x7F800000, 0xFF800000)]:
            f.emit('C', *v, *o.heading_clone(*v))
        for hold, garbage in product([0, 1, 2, 3, 128, 255], [0, 0xF8, 0xFF]):
            o.reset(); o.write(ROOT + 12, '<B', garbage); o.call(0x61A6C0, hold, this=ROOT)
            f.emit('S', hold, garbage, int(bool(o.read(ROOT + 8, '<I')[0])), o.read(ROOT + 12, '<B')[0] & 7)
        for add, slot, proto in product([0, 1, 2, 255], [0, 2, 5], [0, 1]):
            v = [0, add, slot, proto, 0, 1]; f.emit('B', *v, *o.secondary(*v))
        for add, slot, proto, current, answer in product([0, 1, 2, 255], [0, 2, 5], [0, 1], [0, 1], [0, 1]):
            if add and not proto: continue
            v = [1, add, slot, proto, current, answer]; f.emit('B', *v, *o.secondary(*v))
        for priority in [-1, 0, 1, 2, 3]:
            o.reset(); f.emit('X', priority, o.call(0x6912B0, PED, priority, 0, this=ROOT) & 255)
        for anim, target, ped_type, in_car, state in product([0, 1], [0, 1], [0, 1, 4], [0, 1], [0, 50, 63]):
            v = [0, anim, target, ped_type, in_car, state, 0, -1, 0, 0]; f.emit('A', *v, *o.arrest(*v))
        for anim, in_car, priority, event, calculated, fatal in product([0, 1], [0, 1], [-1, 0, 1, 2, 3], [-1, 9, 10], [0, 1], [0, 1]):
            v = [1, anim, 1, 4, in_car, 63, priority, event, calculated, fatal]
            f.emit('A', *v, *o.arrest(*v))


if __name__ == '__main__':
    main()
