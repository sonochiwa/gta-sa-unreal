"""Executable proof of #180: named/timed task lifecycle, callbacks and root offset.

Only task allocation, animation blending (render/resource boundary), and UpdateRpHAnim
and CRT ASCII locale calls are services. Constructors, name/block lookup, node translation, matrix arithmetic,
callback setters and destructors execute original instructions. Synthetic clips only.
N: named constructor/clone; T: timed constructors/clone; S: start/callback/destructor;
F: root-translation callback; O: matrix offset; D: default constructor initialized state.
Inputs precede results; floats are float32 bits. No fixture belongs in Git.
"""
import random

from exe_oracle import ExeOracle, Fixture, bits, from_bits, oracle_arguments, s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX

A = ExeOracle.DATA
CLONE, ASSOC, NODE, SEQ, KEYS, PED, MATRIX = [A + n for n in (0x100, 0x200, 0x300, 0x400, 0x500, 0x600, 0x1000)]
NAME, BLOCK, HIER = A + 0x2000, A + 0x2100, 0xB4EA40


class Oracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.trace = []
        self.fail_alloc = False
        self.service(0x61A5A0, self.allocate)
        self.service(0x4D4410, self.blend)
        self.service(0x532B20, self.update)
        self.service(0x823A0E, lambda o, a: a(0) - 32 if 97 <= a(0) <= 122 else a(0))
        self.service(0x8229B6, self.stricmp)
        self.lookups = 0
        self.uc.hook_add(UC_HOOK_CODE, self.lookup, begin=0x4D3940, end=0x4D3940)

    def stricmp(self, o, arg):
        def string(p):
            value = bytearray()
            while (c := self.read(p, '<B')[0]):
                value.append(c)
                p += 1
            return value.lower()
        a, b = string(arg(0)), string(arg(1))
        return (a > b) - (a < b)

    def allocate(self, o, arg):
        self.trace += [1]
        return 0 if self.fail_alloc else CLONE

    def blend(self, o, arg):
        self.trace += [2, int(arg(1) == HIER), arg(2), arg(3), self.read(A + 0x44, '<I')[0], self.read(A + 0x4C, '<B')[0]]
        return ASSOC

    def update(self, o, arg):
        self.trace += [3, self.read(PED + 0x1C, '<I')[0], self.read(A + 0xC, '<B')[0] & 0x40]
        # A rendering refresh changes the matrix to prove the caller reads it afterwards.
        self.write(MATRIX, '<f', 2.0)

    def lookup(self, uc, address, size, data):
        self.lookups += 1

    def reset(self, found=1):
        self.zero(A, 0x3000)
        self.trace = []
        self.lookups = 0
        self.fail_alloc = False
        self.uc.mem_write(NAME, b'clip\0')
        self.uc.mem_write(BLOCK, b'block\0')
        self.zero(0xB5D4A0, 0x20)
        self.uc.mem_write(0xB5D4A0, b'block\0')
        self.write(0xB4EA30, '<I', int(found != 0))
        self.write(0xB5D4A0 + 0x14, '<II', 0, int(found != 2))
        key = self.call(0x53CF30, NAME)
        self.write(HIER, '<I', key)
        self.write(ASSOC + 0x10, '<I', NODE)
        self.write(ASSOC + 0x18, '<ff', 1.0, 0.0)
        self.write(ASSOC + 0x2C, '<hH', -123, 0)
        self.write(PED + 0x14, '<I', MATRIX)

    def base(self, p, timer):
        flag = self.read(p + 0xC, '<B')[0]
        return [int(self.read(p + 8, '<I')[0] != 0), flag & 7,
                *self.read(p + timer, '<IiBB')]

    def named(self, p):
        flag = self.read(p + 0xC, '<B')[0]
        return [self.call(0x61AA90, this=p), *self.base(p, 0x44),
                *self.read(p + 0x38, '<I'), int(self.read(p + 0x3C, '<I')[0] != 0),
                *self.read(p + 0x40, '<i'), *self.read(p + 0x50, '<3I'),
                *self.read(p + 0x5C, '<I'), flag & 0x70,
                int(bytes(self.uc.mem_read(p + 0x10, 5)) == b'clip\0'),
                int(bytes(self.uc.mem_read(p + 0x28, 6)) == b'block\0')]

    def timed(self, p):
        return [self.call(0x48E0E0, this=p), *self.base(p, 0x24), *self.read(p + 0x10, '<iiIIi')]

    def association(self):
        callback = self.read(ASSOC + 0x34, '<I')[0]
        data = self.read(ASSOC + 0x38, '<I')[0]
        # Compare identities by role, never native pointers.
        kind = {0: 0, 0x4D1390: 0, 0x61A8A0: 1, 0x61AAA0: 2}.get(callback, -1)
        return [*self.read(ASSOC + 0x2E, '<H'), *self.read(ASSOC + 0x30, '<I'), kind,
                int(data != 0), *self.read(ASSOC + 0x1C, '<I')]

    def ctor(self, flags, blend, time, options):
        return self.call(0x61A990, NAME, BLOCK, flags, blend, time,
                         options & 1, (options >> 1) & 1, (options >> 2) & 1, (options >> 3) & 1, this=A)


def main():
    args = oracle_arguments(__doc__, seed=180)
    o = Oracle(args.exe)
    rng = random.Random(args.seed)
    with Fixture(args.fixture) as f:
        for i in range(144):
            flags = [0, 8, 0xFFFFFFFF, 0x80000010, 0x2002, 4][i % 6]
            blend = bits([0.0, -4.0, 4.0, 101.0, -0.0][i % 5])
            time = [-0x80000000, -1, 0, 1, 0x7FFFFFFF][i % 5]
            options, found, fail = i % 16, (i // 16) % 3, (i // 48) % 2
            o.reset(found)
            o.ctor(flags, blend, time, options)
            initial = o.named(A)
            # Dirty playback state must not leak into a clone. Configured options remain.
            o.write(A + 8, '<I', ASSOC)
            o.write(A + 0xC, '<B', o.read(A + 0xC, '<B')[0] | 0x41)
            o.write(A + 0x44, '<IiBB', 0xFFFFFFFE, -7, 1, 1)
            o.write(A + 0x50, '<3f', 9.0, -2.0, 8.0)
            o.fail_alloc = bool(fail)
            clone = o.call(0x61B770, this=A)
            result = [*initial, int(clone != 0), *(o.named(clone) if clone else []), o.lookups, *o.trace]
            f.emit('N', flags, blend, time, options, found, fail, *result)
        for i in range(128):
            group = [0, -1, -0x80000000, 0x7FFFFFFF][i % 4]
            anim_id = [0, -123, 0x10001, 0x7FFFFFFF][(i // 4) % 4]
            blend, out = bits(4.0 if i & 1 else -0.0), bits(-1000.0 if i & 2 else 3.25)
            duration = [-1, 0, 1, 0x7FFFFFFF][(i // 8) % 4]
            custom, type_id, hold, fail = i & 1, [0x10001, -1, -0x80000000, 0x7FFFFFFF][i % 4], (i >> 1) & 1, (i >> 2) & 1
            o.reset()
            if custom:
                o.call(0x61ABE0, group, anim_id, blend, out, duration, type_id, 0, hold, this=A)
            else:
                o.call(0x61AB70, group, anim_id, blend, out, duration, hold, this=A)
            initial = o.timed(A)
            o.write(A + 8, '<I', ASSOC)
            o.write(A + 0xC, '<B', o.read(A + 0xC, '<B')[0] | 3)
            o.write(A + 0x24, '<IiBB', 0xFFFFFFF0, -9, 1, 1)
            o.fail_alloc = bool(fail)
            clone = o.call(0x61B810, this=A)
            result = [*initial, int(clone != 0), *(o.timed(clone) if clone else []), *o.trace]
            o.call(0x48E090, this=A)
            f.emit('T', group, anim_id, blend, out, duration, custom, type_id, hold, fail, *result, *o.association())
        for i in range(128):
            flags, options = [0, 8, 0x80000000, 0xFFFF][i % 4], (i // 4) % 16
            time = [-1, 0, 1, 0x7FFFFFFF][(i // 16) % 4]
            now, stop = [0, 0xFFFFFFFF][i // 64], i & 1
            o.reset()
            o.ctor(flags, bits(4.0), time, options)
            o.write(A + 0x44, '<IiBB', 123, 321, 1, stop)
            o.write(0xB7CB84, '<I', now)
            o.call(0x61BB10, PED, this=A)
            result = [*o.named(A), o.read(A + 0x60, '<h')[0], *o.association(), *o.trace]
            # Destructor may replace a registered callback, but does not own the association.
            o.call(0x61BF10, this=A)
            f.emit('S', flags, options, time, now, stop, *result, *o.association())
        for i in range(96):
            flags = [0, 8, 0x10, 0x18][i % 4]
            callback_type = (i // 4) % 3
            amount = [0.0, 0.5, 1.0, -1.0][(i // 12) % 4]
            remaining = [0.0, 0.25, 1.0][(i // 8) % 3]
            o.reset()
            o.call(0x6674B0, this=A)
            o.write(A + 8, '<I', ASSOC)
            o.write(ASSOC + 0x18, '<f', amount)
            o.write(ASSOC + 0x2E, '<H', flags)
            o.write(ASSOC + 0x30, '<III', callback_type, 0x61AAA0, A)
            o.write(NODE + 8, '<hhfII', 1, 0, remaining, SEQ, ASSOC)
            o.write(SEQ + 4, '<HHI', 2, 2, KEYS)
            o.write(KEYS, '<8f', 0, 0, 0, 1, 1, -4, 2, 8)
            o.write(KEYS + 32, '<8f', 0, 0, 0, 1, 1, 8, -6, 4)
            o.call(0x61AAA0, ASSOC, A)
            result = [*o.base(A, 0x44), o.read(A + 0xC, '<B')[0] & 0x40,
                      *o.read(A + 0x50, '<3I'), *o.association()]
            # If it installed a delete callback, run the real callback as well.
            fn, data = o.read(ASSOC + 0x34, '<II')
            o.call(fn, ASSOC, data)
            f.emit('F', flags, callback_type, bits(amount), bits(remaining), *result, *o.base(A, 0x44))
        for i in range(160):
            # Cancellation, signed zero, subnormal products and wider x87 exponent.
            values = [rng.uniform(-1e10, 1e10) for _ in range(15)]
            if i % 4 == 0:
                values = [rng.choice([0.0, -0.0, 1.0, -1.0, 1e30, 1e-30]) for _ in range(15)]
            values = [bits(x) for x in values]
            o.reset()
            o.call(0x6674B0, this=A)
            o.write(A + 0xC, '<B', 0x40)
            o.write(A + 0x50, '<3I', *values[:3])
            for j in range(3):
                o.write(MATRIX + j * 16, '<3I', *values[3 + j * 3:6 + j * 3])
            o.write(MATRIX + 0x30, '<3I', *values[12:15])
            o.call(0x61AB00, PED, this=A)
            f.emit('O', *values, *o.read(MATRIX + 0x30, '<3I'), o.read(A + 0xC, '<B')[0],
                   int(bool(o.read(PED + 0x1C, '<I')[0] & 0x800000)), *o.trace)
        o.reset()
        o.call(0x6674B0, this=A)
        f.emit('D', *o.base(A, 0x44), o.call(0x61AA90, this=A))


if __name__ == '__main__':
    main()
