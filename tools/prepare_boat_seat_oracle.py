"""CTaskComplexGetOnBoatSeat: executable oracle for all eight task entries.

Only task allocation/free are services. Original RunAnim construction, partial-animation
abort/destruction, reference registration/cleanup/resolution and SetSubTask run unchanged.
The fixture records recipe/state plus ordered reference operations. No playback/content,
non-partial animation blend or non-null abort event is exercised. Build-tree fixture only.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP

A = ExeOracle.DATA
VEH, HANDLING, PED, ANIM, REFS = [A + n * 0x1000 for n in range(1, 6)]


class Runner:
    def __init__(self, exe):
        self.o = o = ExeOracle(exe)
        self.next = A + 0x10000
        self.trace = []
        self.freed = []
        o.service(0x61A5A0, self.allocate)
        o.service(0x61A5B0, self.free)
        for entry in (0x571B70, 0x571A00, 0x571A40):
            o.uc.hook_add(UC_HOOK_CODE, self.observe, begin=entry, end=entry)

    def allocate(self, o, arg):
        assert arg(0) in (16, 32)
        address = self.next
        self.next += 0x100
        o.zero(address, 0x100)
        return address

    def free(self, o, arg):
        self.freed.append(arg(0))

    def refs(self):
        node, count = self.o.read(VEH + 0x24, '<I')[0], 0
        while node:
            count += 1
            assert count < 10
            node = self.o.read(node, '<I')[0]
        return count

    def observe(self, uc, address, size, data):
        if address == 0x571A40:
            self.trace += [3, self.refs()]
            return
        sp = uc.reg_read(UC_X86_REG_ESP)
        slot = self.o.read(sp + 4, '<I')[0]
        owner = slot - 12
        identity = 1 if owner == A else 2
        if address == 0x571B70:
            self.trace += [1, identity]
        else:
            self.trace += [2, identity, int(self.o.read(owner + 8, '<I')[0] != 0)]

    def root(self, task):
        o = self.o
        return [o.call(0x649270, this=task), o.call(0x43E300, this=task) & 255,
                int(o.read(task + 12, '<I')[0] != 0), int(o.read(task + 4, '<I')[0] != 0),
                int(o.read(task + 8, '<I')[0] != 0), self.refs()]

    def anim(self):
        o = self.o
        kind, data = o.read(ANIM + 0x34, '<II')
        return [o.read(ANIM + 0x1C, '<I')[0], o.read(ANIM + 0x2E, '<H')[0],
                o.read(ANIM + 0x30, '<I')[0], int(kind == 0x4D1390), int(data != 0)]

    def child(self, child):
        o = self.o
        flags = o.read(child + 12, '<B')[0]
        return [o.read(child + 28, '<H')[0], int(o.read(child + 4, '<I')[0] == A),
                *o.read(child + 16, '<iiI'), flags & 1, (flags >> 2) & 1,
                int(o.read(child + 8, '<I')[0] != 0), *self.anim()]

    def run(self, flags, animated, resolve, abort, present, amount, delta):
        o = self.o
        o.zero(A, 0x20000)
        o.write(0, '<I', 0xFFFFFFFF)
        self.next, self.trace, self.freed = A + 0x10000, [], []
        o.write(VEH + 0x36, '<B', 2)
        o.write(VEH + 0x384, '<I', HANDLING)
        o.write(HANDLING + 0xCC, '<I', flags)
        o.write(ANIM + 0x18, '<II', amount, delta)
        o.write(ANIM + 0x2E, '<H', 0x11)  # partial, playing: no BlendAnimation callee needed
        o.write(0xBA1768, '<I', REFS)
        for i in range(8):
            o.write(REFS + 8 * i, '<II', REFS + 8 * (i + 1) if i < 7 else 0, 0)
        o.call(0x649210, VEH if present else 0, this=A)
        out = self.root(A)
        if present:
            child = o.call(0x649310, PED, this=A)
            o.call(0x61A430, child, this=A)
            if animated:
                o.write(child + 8, '<I', ANIM)
            out += self.child(child)
            for priority in (0, 1, -1, 2 if abort else 0):
                out += [o.call(0x6492E0, PED, priority, 0, this=A) & 255, *self.child(child)]
            out += [int(o.call(0x6493D0, PED, this=A) == child)]
            o.write(HANDLING + 0xCC, '<I', flags ^ 0x400)
            replacement = o.call(0x649310, PED, this=A)
            o.call(0x61A430, replacement, this=A)
            out += self.child(replacement)
        else:
            out += [o.call(0x6492E0, PED, 1, 0, this=A) & 255,
                    int(o.call(0x6493D0, PED, this=A) == 0)]
        o.write(A + 4, '<I', PED)
        clone = o.call(0x64A3B0, this=A)
        out += self.root(clone)
        if resolve:
            o.call(0x571A40, this=VEH)
        out += self.root(A) + self.root(clone)
        o.call(0x649280, this=clone)
        out += [int(o.call(0x649300, PED, this=A) == 0)]
        o.call(0x649280, this=A)
        assert len(self.freed) == (2 if present else 0)
        return out + self.anim() + [self.refs(), len(self.trace), *self.trace]


def main():
    args = oracle_arguments(__doc__, seed=309)
    rng = random.Random(args.seed)
    with Fixture(args.fixture) as fixture:
        runner = Runner(args.exe)
        for i in range(128):
            flags = [0, 0x400, 0x800, 0x200, 0xFFFFFFFF, 0xFFFFFBFF,
                     0x80000400, rng.getrandbits(32)][i % 8]
            inputs = [flags, i % 2, (i // 2) % 2, (i // 4) % 2, int(i % 9 != 0),
                      bits(0 if i % 3 == 0 else 1), bits(-8 if i % 5 == 0 else 4)]
            fixture.emit('B', *inputs, *runner.run(*inputs))


if __name__ == '__main__':
    main()
