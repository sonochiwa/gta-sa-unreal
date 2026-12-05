"""Perception event constructors/queries, revived Clone, scanner clear/forced scan.

Original callees execute; only event-pool allocation is a service. Forced scans run original
0x603720 with no active primary task, measuring the timer/dispatch and its actual early exit.
Panic queries use real event-history lookup and another real SeenPanicked event as source.
Constructor fields are projected to portable handles; no x86 reference layout is claimed.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP

A = ExeOracle.DATA
PED, OTHER, INTEL, SOURCE, ENTITY, EFFECT, REFS, NEW, MATRIX, OTHER_MATRIX = [A + i * 0x1000 for i in range(1, 11)]


class Runner:
    def __init__(self, exe):
        self.o = o = ExeOracle(exe)
        self.allocate = True
        self.calls = self.limit = self.fired = 0
        o.service(0x4B5570, lambda o, arg: NEW if self.allocate else 0)
        o.uc.hook_add(UC_HOOK_CODE, self.observe, begin=0x603720, end=0x603720)
        o.uc.hook_add(UC_HOOK_CODE, self.observe, begin=0x6819D0, end=0x6819D0)

    def observe(self, uc, address, size, data):
        if address == 0x6819D0:
            self.fired += 1
        else:
            self.calls += 1
            sp = uc.reg_read(UC_X86_REG_ESP)
            self.limit = self.o.read(sp + 12, '<I')[0]

    def reset(self):
        o = self.o
        o.zero(A, 0x10000)
        o.write(0, '<I', 0xFFFFFFFF)
        o.write(0xBA1768, '<I', REFS)
        for i in range(16):
            o.write(REFS + 8 * i, '<II', REFS + 8 * (i + 1) if i < 15 else 0, 0)
        for ped in (PED, OTHER, ENTITY):
            o.write(ped + 0x36, '<B', 3)
        self.calls = self.limit = self.fired = 0

    def destroy(self, address):
        o = self.o
        vtable = o.read(address, '<I')[0]
        o.call(o.read(vtable, '<I')[0], 0, this=address)

    def revived(self, created, alive, allocated, time, valid):
        o = self.o
        self.reset()
        o.write(PED + 0x484, '<B', created)
        o.write(PED + 0x530, '<I', 0 if alive else 54)
        o.write(A + 4, '<i', time)
        o.write(A + 8, '<B', valid)
        self.allocate = bool(allocated)
        result = [o.call(0x4AEC70), o.call(0x4AEC80), o.call(0x4AEC90),
                  o.call(0x4AECB0, PED, this=A) & 255]
        clone = o.call(0x4B71E0, this=A)
        result += [int(clone != 0)]
        if clone:
            result += [o.read(clone + 4, '<i')[0], o.read(clone + 8, '<B')[0]]
        return result

    def constructor(self, kind, present, effect):
        o = self.o
        self.reset()
        if kind == 0:
            o.call(0x5FEF40, EFFECT if effect else 0, ENTITY if present else 0, this=A)
        else:
            o.call(0x5FF380 if kind == 1 else 0x4B2080, ENTITY if present else 0, this=A)
        out = [o.read(A + 4, '<i')[0], o.read(A + 8, '<B')[0], o.read(A + 12, '<B')[0],
               *o.read(A + 14, '<hh')]
        if kind == 0:
            out += [effect if o.read(A + 20, '<I')[0] == EFFECT else 0,
                    42 if o.read(A + 24, '<I')[0] == ENTITY else 0, o.read(A + 28, '<B')[0]]
        else:
            out += [42 if o.read(A + 20, '<I')[0] == ENTITY else -1]
        self.destroy(A)
        assert o.read(ENTITY + 0x24, '<I')[0] == 0
        return out

    def panic(self, target, player, current, has_source, matrix, position):
        o = self.o
        self.reset()
        o.write(PED + 0x598, '<i', player)
        o.write(PED + 0x14, '<I', MATRIX if matrix else 0)
        o.write(PED + 4, '<3I', *position)
        o.write(MATRIX + 0x30, '<3I', *position)
        o.write(OTHER + 0x14, '<I', OTHER_MATRIX if matrix else 0)
        o.write(OTHER + 0x47C, '<I', INTEL)
        o.call(0x4B2080, ENTITY if has_source else 0, this=SOURCE)
        o.write(INTEL + 0x38 + 8, '<I', SOURCE if current else 0)
        o.call(0x4B2080, OTHER if target == 1 else PED if target == 2 else 0, this=A)
        result = o.call(0x4B53C0, PED, this=A) & 255
        self.destroy(A)
        self.destroy(SOURCE)
        return [result]

    def clear(self, distance):
        o = self.o
        self.reset()
        o.write(A, '<6I', *range(101, 107))
        for i in range(10):
            o.write(A + 24 + 4 * i, '<I', i + 1)
            o.write(A + 64 + 4 * i, '<I', i + 11)
            o.write(A + 104 + 4 * i, '<f', -100 - i)
        o.write(0x86C52C, '<I', distance)
        # The backlog calls this CEventScanner::Clear; the address is its attractor clear body.
        o.call(0x5FFF90, this=A)
        assert list(o.read(A, '<6I')) == list(range(101, 107))
        return [*o.read(A + 24, '<10I'), *o.read(A + 64, '<10I'), *o.read(A + 104, '<10I')]

    def scan(self, start, interval, started, reset, scan_type, now):
        o = self.o
        self.reset()
        o.write(PED + 0x47C, '<I', INTEL)
        o.write(A + 4, '<IIBB', start, interval, started, reset)
        o.write(0xB7CB84, '<I', now)
        o.call(0x6053D0, PED, scan_type, this=A)
        return [*o.read(A + 4, '<IIBB'), self.calls, self.limit, self.fired]


def main():
    args = oracle_arguments(__doc__, seed=68)
    rng = random.Random(args.seed)
    runner = Runner(args.exe)
    with Fixture(args.fixture) as f:
        for created in (0, 1, 2, 255):
            for alive in (0, 1):
                for allocated in (0, 1):
                    for valid in (0, 1):
                        inputs = [created, alive, allocated, rng.randint(-0x80000000, 0x7FFFFFFF), valid]
                        f.emit('R', *inputs, *runner.revived(*inputs))
        for kind in (0, 1, 2):
            for present in (0, 1):
                for effect in ((0, 1, 0xFFFFFFFF) if kind == 0 else (0,)):
                    f.emit('C', kind, present, effect, *runner.constructor(kind, present, effect))
        for i in range(384):
            x = [0, 9.999999046325684, 10, 10.000000953674316, -10, 6, 8, rng.uniform(-15, 15)][i % 8]
            z = 8 if i % 8 == 5 else 0
            position = [bits(x), bits(0), bits(z)]
            inputs = [i % 3, (i // 3) % 4, (i // 12) % 2, (i // 24) % 2, (i // 48) % 2, *position]
            f.emit('P', *inputs, *runner.panic(*inputs[:5], position))
        # Explicit valid-query boundaries, independent of the generated gate combinations.
        edge_positions = [[bits(x), 0, 0] for x in (9.999999046325684, 10, 10.000000953674316)]
        edge_positions.extend(([bits(6), 0, bits(8)], [bits(6), 0, bits(7.999999523162842)]))
        edge_positions.extend(([0, 0, 0x80000000], [0x7FC12345, 0, 0], [0x7F800000, 0, 0]))
        edge_positions.append([bits(1e30)] * 3)
        for n, position in enumerate(edge_positions):
            inputs = [1, 4, 1, 1, n % 2, *position]
            f.emit('P', *inputs, *runner.panic(*inputs[:5], position))
        for distance in (0, .5, -2, 15, 20, 100, 1e10):
            f.emit('A', bits(distance), *runner.clear(bits(distance)))
        for i in range(256):
            now = [0, 1, 499, 500, 0xFFFFFFFF, 0x80000000, rng.getrandbits(32), 20][i % 8]
            inputs = [rng.getrandbits(32), rng.choice([0, 1, 500, 0xFFFFFFFF]),
                      (i // 8) % 2, (i // 16) % 2, [0, 1, 6, -1][(i // 32) % 4], now]
            f.emit('S', *inputs, *runner.scan(*inputs))


if __name__ == '__main__':
    main()
