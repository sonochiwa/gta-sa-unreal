"""Run thirteen CPopulation helpers in the reviewed 1.0 US executable.

Targets: 611550, 611560, 611570 (including patched 407005), 6116A0, 6116B0,
611760, 611780, 611790, 6117B0, 6117F0, 611900, 6119D0, 611B20.
CGangs 5DE5A0, sequence helpers 421740/421770 (relocated 15616E0/1565130),
CStreaming 407D50 and random-range 407180 execute real instructions.
Only CRT rand and streaming request/release host services are substituted.
No protection skips. Synthetic peds, models, groups and streaming state only.

C: type/flag/action, fifteen initial counters -> flag/fifteen counters.
M: stat/type -> sunbather/solicit-in-car/jeer. F: model -> solicit-on-foot.
T: attractor/hour -> eligible. H: handles/zone args -> identity/no-op state.
D: operation/car/seed/cab-index/level/state/callback-mutation -> result/rng/index/trace.
G: gang/zone/override/seed/base-count/zone-count/loaded-mask -> result/rng.
Expected results come solely from executing the EXE. The fixture stays in build/.
"""
import random

from exe_oracle import ExeOracle, Fixture, oracle_arguments, s32

PED, MODEL, EFFECT = 0x2000000, 0x2001000, 0x2002000
CABS = (262, 261, 220, 234, 182, 206)
COUNTERS = (0xC0EC38, *range(0xC0EC3C, 0xC0EC64, 4),
            0xC0EC64, 0xC0EC68, 0xC0EC6C, 0xC0EC70)


class PopulationOracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.seed = 1
        self.trace = []
        self.mutate = False
        self.service(0x821B1E, self.rand)
        for address, kind in ((0x4087E0, 1), (0x409C10, 2), (0x409C70, 3)):
            self.service(address, lambda o, a, k=kind: self.stream(k, a))

    def rand(self, o, arg):
        self.seed = (self.seed * 214013 + 2531011) & 0xFFFFFFFF
        return (self.seed >> 16) & 32767

    def stream(self, kind, arg):
        self.trace.extend((kind, s32(arg(0)), arg(1) if kind == 1 else 0))
        if self.mutate:
            # A resource callback can change the cab cache; the second release still uses
            # the previously selected model. Do not stub the gameplay cab selection.
            index = self.read(0x965524, '<I')[0]
            self.write(0x965524, '<I', (index + 1) % 6)
        return 0


def counts(o, f, rng):
    types = [*range(-1, 26), -2147483648, 2147483647, 65540]
    for kind in types:
        for initial in (0, 1, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF):
            for counted in (0, 1):
                values = [initial] * 15
                flags = (rng.getrandbits(32) & ~4) | (counted * 4)
                o.write(PED + 0x474, '<I', flags)
                o.write(PED + 0x598, '<i', kind)
                for address, value in zip(COUNTERS, values):
                    o.write(address, '<I', value)
                # Stateful add/add/remove/remove/add; 256 is an add because only AL matters.
                for action in (0, 0, 1, 255, 256, 257):
                    before = [o.read(a, '<I')[0] for a in COUNTERS]
                    flags = o.read(PED + 0x474, '<I')[0]
                    o.call(0x611570, PED, action)
                    f.emit('C', kind, flags, action, *before,
                           o.read(PED + 0x474, '<I')[0],
                           *(o.read(a, '<I')[0] for a in COUNTERS))


def predicates(o, f, rng):
    o.write(0xA9B0C8 + 4 * 123, '<I', MODEL)
    for stat in (*range(-1, 53), 0x10026, -2147483648, 2147483647):
        for kind in (*range(-1, 26), 0x10004, 0x10016, -2147483648, 2147483647):
            o.write(MODEL + 0x28, '<2i', kind, stat)
            f.emit('M', stat, kind, *(o.call(a, 123) & 255 for a in (0x611760, 0x611790, 0x6117B0)))
    for model in (0, -1, 123, -2147483648, 2147483647, *(s32(rng.getrandbits(32)) for _ in range(59))):
        f.emit('F', model, o.call(0x611780, model) & 255)
    for attractor in range(256):
        hours = range(256) if attractor in (0, 1, 2, 8) else (0, 7, 8, 9, 12, 19, 20, 21, 23, 24, 127, 128, 255)
        for hour in hours:
            o.write(EFFECT + 0x34, '<B', attractor)
            o.write(0xB70153, '<B', hour)
            f.emit('T', attractor, hour, o.call(0x611B20, EFFECT) & 255)
    for i in range(96):
        ped, car, old, new = (rng.getrandbits(32) for _ in range(4))
        if i < 2:
            ped = 0 if i == 0 else 0xFFFFFFFF
        start = i & 1
        o.write(PED, '<2I', ped, car)
        o.write(0xC0FCBC, '<I', old)
        result = o.call(0x611560, ped, car)
        o.call(0x6116A0)
        o.call(0x6116B0, old, new, start)
        f.emit('H', ped, car, s32(old), s32(new), start, result,
               *o.read(PED, '<2I'), o.read(0xC0FCBC, '<I')[0])


def drivers(o, f, rng):
    cars = [*range(390, 612), -2147483648, -1, 0, 2147483647, 409 + 65536]
    cases = [(op, car, rng.getrandbits(32), rng.randrange(6), rng.randrange(4),
              rng.randrange(5), rng.randrange(2)) for op in range(3) for car in cars]
    # Every resident/nonresident cab index and level, including requested but not loaded.
    cases += [(op, car, rng.getrandbits(32), index, level, state, mutate)
              for op in range(3) for car in (420, 438) for index in range(6)
              for level in range(4) for state in (0, 1, 2, 4) for mutate in (0, 1)]
    cases += [(0, 463, rng.getrandbits(32), 0, 0, 0, 0) for _ in range(512)]
    # Consecutive small seeds only exercise the first third of rand's output. Construct
    # seeds for both sides of each 0..3 rounding boundary as well as both endpoints.
    inverse = pow(214013, -1, 1 << 32)
    cases += [(0, 463, (((value << 16) - 2531011) * inverse) & 0xFFFFFFFF, 0, 0, 0, 0)
              for value in (0, 10922, 10923, 21845, 21846, 32767)]
    for op, car, seed, index, level, state, mutate in cases:
        o.seed, o.trace, o.mutate = seed, [], mutate
        o.write(0x965524, '<I', index)
        o.write(0xBA6718, '<I', level)
        for cab in CABS:
            o.write(0x8E4CD0 + 20 * cab, '<B', state)
        result = o.call((0x611900, 0x6117F0, 0x6119D0)[op], car)
        f.emit('D', op, car, seed, index, level, state, mutate,
               s32(result) if op == 0 else 0, o.seed, o.read(0x965524, '<I')[0],
               len(o.trace) // 3, *o.trace)


def gangs(o, f, rng):
    # Native table chooses row indices, but every row/model/count/residency is synthetic.
    # The C++ replay reads the player's table at runtime, never a checked-in copy.
    o.write(0x8E4CD0 + 20 * 2000, '<B', 0)
    for case in range(720):
        low = case % 10
        gang = low + (0, 65536, -65536)[case % 3]
        zone = (case // 10) % 3
        override = (-1, 0, 1, 127)[(case // 30) % 4]
        seed, count, other = rng.getrandbits(32), rng.randrange(1, 22), rng.randrange(1, 22)
        mask = rng.choice((0, (1 << 21) - 1, rng.getrandbits(21), 1 << rng.randrange(21)))
        base = o.read(0x8D2618 + low * 12, '<i')[0]
        target = o.read(0x8D2618 + low * 12 + zone * 4, '<i')[0]
        for row, n, first in ((base, count, 100), (target, count if target == base else other,
                                                100 if target == base else 200)):
            o.write(0xC0ECC0 + row * 2, '<h', n)
            o.write(0xC0F358 + row * 42, '<21H', *range(first, first + n), *([2000] * (21 - n)))
        first = 100 if base == target else 200
        for i in range(21):
            o.write(0x8E4CD0 + (first + i) * 20, '<B', (mask >> i) & 1)
        o.write(0xC091F0 + low * 16, '<b', override)
        o.write(0xC0FCBC, '<I', zone)
        o.seed = seed
        result = s32(o.call(0x611550, gang))
        f.emit('G', gang, zone, override, seed, count, other, mask, result, o.seed)


def main():
    args = oracle_arguments(__doc__, seed=117)
    rng = random.Random(args.seed)
    o = PopulationOracle(args.exe)
    with Fixture(args.fixture) as f:
        counts(o, f, rng)
        predicates(o, f, rng)
        drivers(o, f, rng)
        gangs(o, f, rng)


if __name__ == '__main__':
    main()
