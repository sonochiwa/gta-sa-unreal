"""CTaskComplexWalkRoundFire against gta_sa.exe 1.0 US.

All task entries and original RouteRoundSphere, sphere setup, GoToPoint constructor,
SetSubTask and destructors execute. Only task allocation/free are services. Lifecycle cases
require the route to write all three output components (observed, not substituted). The direct
ComputeDetourTarget cases seed its output and preserve an explicit initial value if the helper leaves the output untouched. No gameplay helper is stubbed. Derived fixture stays in the build tree.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP

A = ExeOracle.DATA
PED, MATRIX, FIRE, TARGET, OUT = [A + n * 0x1000 for n in range(1, 6)]


def vector(o, address):
    return list(o.read(address, '<3I'))


class Runner:
    def __init__(self, exe):
        self.o = o = ExeOracle(exe)
        self.next = A + 0x10000
        self.freed = []
        self.output = 0
        self.mask = 0
        o.service(0x61A5A0, self.allocate)
        o.service(0x61A5B0, self.free)
        o.uc.hook_add(UC_HOOK_CODE, self.route, begin=0x5F1890, end=0x5F1890)
        o.uc.hook_add(UC_HOOK_MEM_WRITE, self.written)

    def allocate(self, o, arg):
        assert arg(0) in (0x30, 0x38)
        address = self.next
        self.next += 0x100
        o.zero(address, 0x100)
        return address

    def free(self, o, arg):
        self.freed.append(arg(0))

    def route(self, uc, address, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        self.output = self.o.read(sp + 24, '<I')[0]
        self.mask = 0

    def written(self, uc, access, address, size, value, data):
        if self.output <= address < self.output + 12:
            self.mask |= 1 << ((address - self.output) // 4)

    def setup(self, move, fire, radius, target, ped, matrix):
        o = self.o
        o.zero(A, 0x20000)
        o.write(0, '<I', 0xFFFFFFFF)
        self.next = A + 0x10000
        self.freed = []
        self.output = 0
        self.position(ped, matrix)
        o.write(FIRE, '<3I', *fire)
        o.write(TARGET, '<3I', *target)
        o.call(0x655720, move, FIRE, radius, TARGET, this=A)

    def position(self, ped, matrix):
        o = self.o
        o.write(PED + 0x14, '<I', MATRIX if matrix else 0)
        o.write(MATRIX + 0x30, '<3I', *ped)
        o.write(PED + 4, '<3I', *ped)

    def recipe(self, task):
        o = self.o
        return [o.call(0x655770, this=task), int(o.read(task + 4, '<I')[0] != 0),
                int(o.read(task + 8, '<I')[0] != 0), o.read(task + 12, '<i')[0],
                *vector(o, task + 16), o.read(task + 28, '<I')[0], *vector(o, task + 32)]

    def child(self):
        o = self.o
        sub = o.read(A + 8, '<I')[0]
        vtable = o.read(sub, '<I')[0]
        ty = o.call(o.read(vtable + 16, '<I')[0], this=sub)
        return [ty, int(o.read(sub + 4, '<I')[0] == A), o.read(sub + 8, '<i')[0],
                *vector(o, sub + 12), o.read(sub + 24, '<I')[0],
                o.read(sub + 28, '<B')[0] & 15, (o.read(sub + 28, '<B')[0] >> 5) & 1,
                o.read(sub + 32, '<B')[0] & 31]

    def geometry(self, move, fire, radius, target, ped, start, seed, matrix):
        o = self.o
        self.setup(move, fire, radius, target, ped, matrix)
        o.write(A + 44, '<3I', *start)
        o.write(OUT, '<3I', *seed)
        o.call(0x6581B0, PED, OUT, this=A)
        result = vector(o, OUT)
        o.call(0x655780, this=A)
        return result

    def lifecycle(self, move, fire, radius, target, ped, next_ped, matrix, circled, new_target, mode):
        o = self.o
        self.setup(move, fire, radius, target, ped, matrix)
        out = self.recipe(A)
        child = o.call(0x6584E0, PED, this=A)
        assert self.mask == 7, 'factory would consume an uninitialised detour'
        o.call(0x61A430, child, this=A)
        out += vector(o, A + 44) + self.child()
        o.write(child + 28, '<B', circled | new_target << 5)
        # Exercise unequal/equal target, unordered comparison, and radius-only changes.
        if mode == 1:
            old = o.read(child + 12, '<f')[0]
            o.write(child + 12, '<f', old + 1)
        elif mode == 2:
            o.write(child + 24, '<f', 0.5000000596046448)
        elif mode == 3:
            o.write(child + 12, '<I', 0x7FC12345)
        o.write(child + 32, '<B', 6)  # aborting/successful bits must survive target updates
        self.position(next_ped, matrix)
        returned = o.call(0x6585C0, PED, this=A)
        assert self.mask == 7, 'control would consume an uninitialised detour'
        out += [int(returned == child), *vector(o, A + 44), *self.child()]
        # Equal target/radius: preserve the caller's circle/new-target flags on the next tick.
        o.write(child + 28, '<B', 15)
        returned = o.call(0x6585C0, PED, this=A)
        assert self.mask == 7
        out += [int(returned == child), *self.child()]
        clone = o.call(0x655D40, this=A)
        out += self.recipe(clone)
        o.call(0x655780, this=clone)
        out += [int(o.call(0x655790, PED, this=A) == 0)]
        o.call(0x655780, this=A)
        assert self.freed == [child], "complex destructor must delete its child once"
        return out


def v(x, y, z=0):
    return [bits(x), bits(y), bits(z)]


def main():
    args = oracle_arguments(__doc__, seed=334)
    rng = random.Random(args.seed)
    runner = Runner(args.exe)
    with Fixture(args.fixture) as fixture:
        shapes = [([0, 0, 0], 3, [-10, 0, 0], [10, 0, 0]),
                  ([0, 1, 0], 3, [-10, 0, 0], [10, 0, 0]),
                  ([0, 3, 0], 3, [-10, 0, 0], [10, 0, 0]),
                  ([0, 4, 0], 3, [-10, 0, 0], [10, 0, 0]),
                  ([0, 0, 0], 3, [-10, -1, 0], [0, 1, 0]),
                  ([0, 0, 0], 0, [-10, 0, 0], [10, 0, 0]),
                  ([0, 0, 0], -3, [-10, 0, 0], [10, 0, 0]),
                  ([0, 0, 10], 2, [-1, 0, 0], [-1, 0, 0])]
        for i in range(384):
            if i < 128:
                fire, radius, ped, target = shapes[i % len(shapes)]
            else:
                fire = [rng.uniform(-20, 20) for _ in range(3)]
                radius = rng.uniform(0.01, 12)
                ped = [rng.uniform(-30, 30) for _ in range(3)]
                target = [rng.uniform(-30, 30) for _ in range(3)]
            fire, target, ped = v(*fire), v(*target), v(*ped)
            radius = bits(radius)
            start = ped if i % 2 else v(-15, 2, 1)
            seed = v(123, -456, 789)
            move = [-0x80000000, -1, 0, 1, 4, 6, 7, 0x7FFFFFFF][i % 8]
            matrix = i % 2
            fixture.emit('G', move, *fire, radius, *target, *ped, *start, *seed, matrix,
                         *runner.geometry(move, fire, radius, target, ped, start, seed, matrix))
            next_ped = ped if i % 3 == 0 else v(-5, 2, 1)
            circled, new_target, mode = i % 16, (i // 16) % 2, (i // 32) % 4
            fixture.emit('L', move, *fire, radius, *target, *ped, *next_ped, matrix, circled, new_target, mode,
                         *runner.lifecycle(move, fire, radius, target, ped, next_ped, matrix, circled, new_target, mode))


if __name__ == '__main__':
    main()
