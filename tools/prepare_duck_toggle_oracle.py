"""Duck toggle and evasive task clones, gta_sa.exe 1.0 US.

Runs real task-manager lookup/secondary replacement, Duck constructor/abort/control changes,
and all listed toggle/clone entries. Only allocation/free are services. Duck clips and gun
secondary are absent: ClearGunAnimation requests are measured at the real GetTaskUseGun
entry, which executes and returns null. Animated Duck and live gun behaviour are outside
this fixture. Evasive tests compare target identity/fresh state, not x86 reference layout.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments
from unicorn import UC_HOOK_CODE

A = ExeOracle.DATA
PED, INTEL, PRIMARY, SECONDARY, ENTITY, REFS, ANIM = [A + i * 0x1000 for i in range(1, 8)]


class Runner:
    def __init__(self, exe):
        self.o = o = ExeOracle(exe)
        self.next = A + 0x10000
        self.gun = 0
        self.freed = []
        o.service(0x61A5A0, self.allocate)
        o.service(0x61A5B0, self.free)
        o.uc.hook_add(UC_HOOK_CODE, self.lookup_gun, begin=0x600F70, end=0x600F70)

    def allocate(self, o, arg):
        assert arg(0) in (12, 20, 40)
        result = self.next
        self.next += 0x100
        o.zero(result, 0x100)
        return result

    def free(self, o, arg):
        self.freed.append(arg(0))

    def lookup_gun(self, uc, address, size, data):
        self.gun += 1

    def reset(self):
        self.o.zero(A, 0x20000)
        self.o.write(0, '<I', 0xFFFFFFFF)
        self.next = A + 0x10000
        self.freed = []
        self.gun = 0

    def duck(self, address, control, flags, now):
        o = self.o
        o.call(0x691FC0, control, 123, -1, this=address)
        o.write(address + 8, '<I', now ^ 0x10203040)
        o.write(address + 24, '<4B', *[(flags >> n) & 1 for n in range(4)])
        o.write(address + 28, '<ff', .5, -1)
        o.write(address + 37, '<B', 6)

    def duck_state(self, address):
        if not address:
            return [0]
        o = self.o
        return [1, *o.read(address + 8, '<IHh'), *o.read(address + 24, '<4B'),
                *o.read(address + 28, '<2I'), *o.read(address + 36, '<2B'),
                int(o.read(address + 16, '<I')[0] != 0), int(o.read(address + 20, '<I')[0] != 0)]

    def toggle(self, mode, primary, secondary, control, pflags, sflags, now, ducking):
        o = self.o
        self.reset()
        o.write(0xB7CB84, '<I', now)
        o.write(PED + 0x47C, '<I', INTEL)
        o.write(PED + 0x46C, '<I', ducking)
        o.write(INTEL, '<I', PED)
        o.write(INTEL + 4 + 0x2C, '<I', PED)
        if primary:
            self.duck(PRIMARY, 2, pflags, now)
            o.write(INTEL + 4, '<I', PRIMARY)
        if secondary:
            self.duck(SECONDARY, control, sflags, now)
            o.write(INTEL + 4 + 0x18, '<I', SECONDARY)
        o.call(0x62F690, mode, this=A)
        out = [o.call(0x62F6B0, this=A), o.read(A + 8, '<i')[0], int(o.read(A + 4, '<I')[0] != 0)]
        for priority in (-1, 0, 1, 2, 0x7FFFFFFF):
            out += [o.call(0x62F6C0, PED, priority, 0, this=A) & 255]
        for _ in range(3):
            result = o.call(0x62F6E0, PED, this=A) & 255
            slot = o.read(INTEL + 4 + 0x18, '<I')[0]
            identity = 0 if not slot else 1 if slot == SECONDARY else 2
            out += [result, self.gun, o.read(PED + 0x46C, '<I')[0], identity,
                    *self.duck_state(PRIMARY if primary else 0), *self.duck_state(slot)]
        o.write(A + 4, '<I', PRIMARY)
        clone = o.call(0x635C90, this=A)
        out += [o.call(0x62F6B0, this=clone), o.read(clone + 8, '<i')[0],
                int(o.read(clone + 4, '<I')[0] != 0)]
        o.call(0x62F6D0, this=clone)
        o.call(0x62F6D0, this=A)
        if primary:
            o.call(0x692030, this=PRIMARY)
        if slot:
            o.call(0x692030, this=slot)
        return out

    def evasive(self, dive, target):
        o = self.o
        self.reset()
        o.write(ENTITY + 0x36, '<B', 2)
        o.write(0xBA1768, '<I', REFS)
        for i in range(8):
            o.write(REFS + 8 * i, '<II', REFS + 8 * (i + 1) if i < 7 else 0, 0)
        ctor = 0x653560 if dive else 0x653160
        ty = 0x6535C0 if dive else 0x6531C0
        clone_entry = 0x6558E0 if dive else 0x655810
        dtor = 0x6535D0 if dive else 0x6531D0
        o.call(ctor, ENTITY if target else 0, this=A)
        def state(task):
            return [o.call(ty, this=task), 7 if o.read(task + 8, '<I')[0] == ENTITY else -1,
                    o.read(task + 12, '<B')[0], int(o.read(task + 16, '<I')[0] != 0),
                    int(o.read(task + 4, '<I')[0] != 0)]
        out = state(A)
        o.write(A + 4, '<I', PRIMARY)
        o.write(A + 12, '<B', 1)
        o.write(A + 16, '<I', ANIM)
        clone = o.call(clone_entry, this=A)
        out += state(clone) + state(A)
        o.call(dtor, this=clone)
        o.call(dtor, this=A)
        assert o.read(ENTITY + 0x24, '<I')[0] == 0
        return out


def main():
    args = oracle_arguments(__doc__, seed=27)
    rng = random.Random(args.seed)
    runner = Runner(args.exe)
    with Fixture(args.fixture) as fixture:
        for i in range(512):
            mode = [-0x80000000, -2, -1, 0, 1, 2, 127, 0x7FFFFFFF][i % 8]
            primary, secondary = (i // 8) % 2, (i // 16) % 2
            control = [0, 1, 2, 3, 4, 255][(i // 32) % 6]
            pflags, sflags = rng.randrange(16), rng.randrange(16)
            now = rng.choice([0, 1, 0x7FFFFFFF, 0xFFFFFFFF, rng.getrandbits(32)])
            ducking = (i % 2) * 0x4000000 | 0x10203
            inputs = [mode, primary, secondary, control, pflags, sflags, now, ducking]
            fixture.emit('D', *inputs, *runner.toggle(*inputs))
        for dive in (0, 1):
            for target in (0, 1):
                fixture.emit('E', dive, target, *runner.evasive(dive, target))


if __name__ == '__main__':
    main()
