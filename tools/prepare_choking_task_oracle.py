"""CTaskSimpleChoking: original lifecycle/process/update/abort over synthetic objects.

Only allocation, Windows CRT thread state, rendering and audio are services. Original
rand, ftol, references, event priority getters and association callbacks execute.
L lifecycle/clone; P ProcessPed; U UpdateChoke; A abort. Floats are bits.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP

T = ExeOracle.DATA
COPY, PED, MATRIX, ENTITY1, ENTITY2, ANIM1, ANIM2, REFS, TLS, EVENT = [T + i for i in
    (0x100, 0x1000, 0x2000, 0x3000, 0x4000, 0x5000, 0x5100, 0x6000, 0x7000, 0x8000)]


class Oracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.trace = []
        self.fail = False
        self.service(0x61A5A0, self.allocate)
        self.service(0x827B3D, lambda o, a: TLS)
        self.service(0x4D4610, self.blend)
        self.service(0x5EFFE0, self.say, pop=24)
        for address in (0x571B70, 0x571A00):
            self.uc.hook_add(UC_HOOK_CODE, self.reference, begin=address, end=address)

    def entity(self, h):
        return [0, ENTITY1, ENTITY2][h]

    def identity(self, p):
        return {0: 0, ENTITY1: 1, ENTITY2: 2}[p]

    def reference(self, uc, address, size, data):
        slot = self.read(uc.reg_read(UC_X86_REG_ESP) + 4, '<I')[0]
        self.trace += [1 if address == 0x571B70 else 2, int(slot == COPY + 8), self.identity(self.read(slot, '<I')[0])]

    def allocate(self, o, arg):
        self.trace += [6, int(not self.fail)]
        return 0 if self.fail else COPY

    def blend(self, o, arg):
        assert arg(1) == 0 and arg(2) in (10, 21)
        self.trace += [4, arg(2), arg(3), self.read(TLS + 0x14, '<I')[0],
                       *self.read(T + 0x10, '<II'), *self.read(T + 0x18, '<BB')]
        self.write(0xB7CB84, '<I', (self.read(0xB7CB84, '<I')[0] + self.advance) & 0xFFFFFFFF)
        p = ANIM1 if arg(2) == 21 else ANIM2
        self.write(p + 0x2C, '<H', arg(2))
        return p

    def say(self, o, arg):
        assert [arg(i) for i in range(6)] == [340, 0, bits(1.0), 0, 0, 0]
        self.trace += [5, *self.read(T + 0x10, '<II'), self.read(T + 0x19, '<B')[0], self.read(TLS + 0x14, '<I')[0]]

    def anim(self, p):
        cb, data = self.read(p + 0x34, '<II')
        assert cb in (0, 0x4D1390, 0x620480)
        return [*self.read(p + 0x2C, '<hH'), *self.read(p + 0x1C, '<I'), *self.read(p + 0x24, '<I'),
                *self.read(p + 0x30, '<I'), int(cb == 0x620480), int(data != 0)]

    def refcount(self, entity):
        p = self.read(entity + 0x24, '<I')[0]
        n = 0
        while p:
            n += 1
            assert n <= 16
            p = self.read(p, '<I')[0]
        return n

    def snapshot(self, p):
        if not p:
            return [-999] * 6
        ap = self.read(p + 0xC, '<I')[0]
        return [self.identity(self.read(p + 8, '<I')[0]), {0: 0, ANIM1: 1, ANIM2: 2}[ap],
                *self.read(p + 0x10, '<II'), *self.read(p + 0x18, '<BB')]

    def output(self):
        return [self.read(TLS + 0x14, '<I')[0], self.read(0xB7CB84, '<I')[0],
                self.refcount(ENTITY1), self.refcount(ENTITY2), *self.anim(ANIM1), *self.anim(ANIM2)]

    def reset(self, seed, now, attacker, gas):
        self.zero(T, 0x9000)
        self.trace = []
        self.advance = 13
        self.fail = False
        self.write(TLS + 0x14, '<I', seed)
        self.write(0xB7CB84, '<I', now)
        for p in (ENTITY1, ENTITY2):
            self.write(p + 0x36, '<B', 3)
        for i in range(16):
            self.write(REFS + 8 * i, '<II', REFS + 8 * (i + 1) if i < 15 else 0, 0)
        self.write(0xBA1768, '<I', REFS)
        self.write(PED + 0x14, '<I', MATRIX)
        for p, anim in ((ANIM1, 21), (ANIM2, 10)):
            self.write(p + 0x1C, '<f', 2.0)
            self.write(p + 0x24, '<f', 1.0)
            self.write(p + 0x2C, '<hH', anim, 0x12)
        self.call(0x6202C0, self.entity(attacker), gas, this=T)

    def dirty(self, remaining, started, finished, anim):
        self.write(T + 0x10, '<II', remaining, started)
        self.write(T + 0x19, '<B', finished)
        p = [0, ANIM1, ANIM2][anim]
        self.write(T + 0xC, '<I', p)
        if p:
            self.write(p + 0x30, '<III', 1, 0x620480, T)


def main():
    args = oracle_arguments(__doc__, seed=339)
    o = Oracle(args.exe)
    rng = random.Random(args.seed)
    with Fixture(args.fixture) as f:
        for i in range(128):
            seed, now = rng.getrandbits(32), rng.getrandbits(32)
            attacker, gas, fail, phase, anim = i % 2, [0, 1, 2, 255][(i // 2) % 4], (i // 8) % 2, (i // 16) % 3, (i // 4) % 3
            o.reset(seed, now, attacker, gas)
            result = [o.call(0x620360, this=T), *o.snapshot(T)]
            o.dirty(0xFFFFFFFE, 1, 7, anim)
            if phase == 1:
                o.call(0x571A40, this=ENTITY1)
            o.fail = bool(fail)
            copy = o.call(0x623220, this=T)
            result += [*o.snapshot(T), int(copy != 0), *o.snapshot(copy)]
            if phase == 2:
                o.call(0x571A40, this=ENTITY1)
            result += [*o.snapshot(T), *o.snapshot(copy), *o.output()]
            o.call(0x620370, this=T)
            if copy:
                o.call(0x620370, this=copy)
            f.emit('L', seed, now, attacker, gas, fail, phase, anim, *result, *o.output(), len(o.trace), *o.trace)
        for i in range(384):
            seed, now = rng.getrandbits(32), [0, 100, 9000, 20000, 0xFFFFFFFF][i % 5]
            attacker, gas = i % 2, [0, 1, 255][(i // 2) % 3]
            ped_type = [0, 1, 4, 6, -1][(i // 6) % 5]
            remain = [0, 1, 19, 20, 33, 1000, 0xFFFFFFFF][i % 7]
            started = [0, now, 0xFFFFFF00][(i // 7) % 3]
            finished, anim = int(i % 19 == 0), (i // 3) % 3
            step = bits([0.0, -1.0, 0.05, 1.0, 1.65, 50.0, 1e9][(i // 5) % 7])
            # Include cancellation and x87 intermediate widths; ordinary finite input positions.
            vectors = [bits(rng.uniform(-1e5, 1e5)) for _ in range(9)]
            if i % 8 == 0:
                vectors = [bits(x) for x in (0, 0, 0, 1, 2, 3, 0, 1, 0)]
            o.reset(seed, now, attacker, gas)
            o.dirty(remain, started, finished, anim)
            o.write(PED + 0x598, '<i', ped_type)
            o.write(PED + 0x55C, '<f', 0.125)
            o.write(MATRIX + 0x30, '<3I', *vectors[:3])
            o.write(ENTITY1 + 4, '<3I', *vectors[3:6])
            o.write(MATRIX + 0x10, '<3I', *vectors[6:9])
            o.write(0xB7CB5C, '<I', step)
            o.trace = []
            result = [o.call(0x620490, PED, this=T) & 255, *o.snapshot(T),
                      o.read(PED + 0x55C, '<I')[0], *o.output()]
            if i % 3 == 0:
                p = o.read(T + 0xC, '<I')[0]
                if p and o.read(p + 0x34, '<I')[0] == 0x620480:
                    o.call(0x620480, p, T)
            result += o.snapshot(T)
            o.call(0x620370, this=T)
            f.emit('P', seed, now, attacker, gas, ped_type, remain, started, finished, anim, step, *vectors, int(i % 3 == 0),
                   *result, *o.output(), len(o.trace), *o.trace)
        for i in range(192):
            seed, now = rng.getrandbits(32), rng.getrandbits(32)
            attacker, target, gas, anim = i % 2, (i // 2) % 3, [0, 1, 2, 255][(i // 6) % 4], (i // 4) % 3
            remain, started, finished = [0, 1, 999, 0xFFFFFFFF][i % 4], rng.getrandbits(32), i % 2
            o.reset(seed, now, attacker, 2)
            o.dirty(remain, started, finished, anim)
            o.trace = []
            o.call(0x620660, PED, o.entity(target), gas, this=T)
            result = [*o.snapshot(T), *o.output()]
            o.call(0x620370, this=T)
            f.emit('U', seed, now, attacker, target, gas, anim, remain, started, finished, *result, *o.output(), len(o.trace), *o.trace)
        for i in range(144):
            priority = [-1, 0, 1, 2, 3, 0x7FFFFFFF][i % 6]
            event = (i // 6) % 4
            anim, finished = (i // 24) % 3, (i // 72) % 2
            o.reset(1, 77, 1, 1)
            o.dirty(123, 456, finished, anim)
            o.write(EVENT, '<I', [0, 0x86CD00, 0x85ACA8, 0x85AC28][event])
            o.trace = []
            result = [o.call(0x6203F0, PED, priority, EVENT if event else 0, this=T) & 255, *o.snapshot(T), *o.output()]
            o.call(0x620370, this=T)
            f.emit('A', priority, event, anim, finished, *result, *o.output(), len(o.trace), *o.trace)


if __name__ == '__main__':
    main()
