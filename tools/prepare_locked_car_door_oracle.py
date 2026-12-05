"""Locked-door task against gta_sa.exe 1.0 US.

Runs all nine task functions, real vehicle references, callback setter and group selection.
Only task allocation and BlendAnimation (host animation binding) are services. SetPedPosition
is measured as two instruction ranges around its utility call: arguments and return are proven,
not the unported locked-door geometry in 0x6513A0. Fixtures stay in the build tree.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments, s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_ESP

A = ExeOracle.DATA
B, VEH, HANDLING, PED, ANIM, UTILITY, REFS, CLUMP = [A + n * 0x1000 for n in range(1, 9)]


class Runner:
    def __init__(self, exe):
        self.o = o = ExeOracle(exe)
        self.trace = []
        o.service(0x61A5A0, lambda o, arg: B)
        o.service(0x4D4610, self.blend)
        o.uc.hook_add(UC_HOOK_CODE, self.observe, begin=0x571B70, end=0x571B70)
        o.uc.hook_add(UC_HOOK_CODE, self.observe, begin=0x571A00, end=0x571A00)

    def callback(self):
        fn, data = self.o.read(ANIM + 0x34, '<II')
        return (1 if fn == 0x6461A0 else 2 if fn == 0x4D1390 else 0,
                1 if data == A else 2 if data == B else 0)

    def observe(self, uc, address, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        slot = self.o.read(sp + 4, '<I')[0]
        identity = 1 if slot == A + 0x10 else 2 if slot == B + 0x10 else -1
        if address == 0x571B70:
            self.trace += [1, identity]
        else:
            self.trace += [2, identity, self.callback()[0]]

    def blend(self, o, arg):
        self.trace += [3, int(arg(0) == CLUMP), s32(arg(1)), arg(2), arg(3)]
        return ANIM

    def refs(self):
        count, node = 0, self.o.read(VEH + 0x24, '<I')[0]
        while node:
            count += 1
            assert count < 10
            node = self.o.read(node, '<I')[0]
        return count

    def snapshot(self, task):
        o = self.o
        return [s32(o.call(0x6460E0, this=task)), int(o.call(0x43E310, this=task) & 255),
                int(o.read(task + 4, '<I')[0] != 0), o.read(task + 8, '<B')[0],
                int(o.read(task + 12, '<I')[0] != 0), int(o.read(task + 16, '<I')[0] != 0),
                o.read(task + 20, '<i')[0], int(o.read(task + 24, '<I')[0] == UTILITY),
                *self.anim_state(), self.refs()]

    def anim_state(self):
        return [self.o.read(ANIM + 0x1C, '<I')[0], self.o.read(ANIM + 0x30, '<I')[0],
                *self.callback()]

    def run(self, door, first, second, flags, vehicle, delta, actions):
        o = self.o
        o.zero(A, 0xA000)
        self.trace = []
        o.write(0, '<I', 0xFFFFFFFF)
        o.write(VEH + 0x36, '<B', 3)
        o.write(VEH + 0x384, '<I', HANDLING)
        o.write(HANDLING + 0xDE, '<B', 2)
        o.write(0xC1CDC0 + 2 * 0x94, '<BBHI', first, second, 0, flags)
        o.write(PED + 0x18, '<I', CLUMP)
        o.write(ANIM + 0x1C, '<I', delta)
        o.write(0xBA1768, '<I', REFS)
        for n in range(8):
            o.write(REFS + n * 8, '<II', REFS + (n + 1) * 8 if n < 7 else 0, 0)
        o.call(0x646070, VEH if vehicle else 0, door, UTILITY, this=A)
        out = self.snapshot(A)
        for action in actions:
            result = -1
            if action == 0:
                result = o.call(0x64D8E0, PED, this=A) & 255
            elif action in (1, 2, 3):
                result = o.call(0x646160, PED, action - 1, 0, this=A) & 255
            elif action == 4:
                o.call(0x6461A0, ANIM, A)
            elif action == 5:
                o.call(0x571A40, this=VEH)
            elif action == 6:
                clone = o.call(0x649A10, this=A)
                assert clone == B
                out += self.snapshot(B)
                o.call(0x6460F0, this=B)
            elif action == 7:
                sp = o.STACK + o.STACK_SIZE - 0x100
                o.write(sp, '<II', o.STOP, PED)
                o.uc.reg_write(UC_X86_REG_ESP, sp)
                o.uc.reg_write(UC_X86_REG_ECX, A)
                o.run(0x646180, 0x646190)
                args = o.uc.reg_read(UC_X86_REG_ESP)
                ped, veh, anim = o.read(args, '<III')
                self.trace += [4, int(o.uc.reg_read(UC_X86_REG_ECX) == UTILITY),
                               int(ped == PED), int(veh != 0), int(anim != 0)]
                # Explicit wrapper-only boundary. Do not execute, replace or claim the utility.
                o.uc.reg_write(UC_X86_REG_ESP, args + 12)
                o.run(0x646195, o.STOP)
                result = o.uc.reg_read(UC_X86_REG_EAX) & 255
            elif action == 8:
                assert o.read(A + 16, '<I')[0]
                o.call(0x64AE00, PED, this=A)
            out += [result, *self.snapshot(A)]
        o.call(0x6460F0, this=A)
        return out + self.anim_state() + [self.refs(), len(self.trace), *self.trace]


def main():
    args = oracle_arguments(__doc__, seed=338)
    runner = Runner(args.exe)
    rng = random.Random(args.seed)
    sequences = [[], [3, 0, 0, 1, 2, 3, 7, 6], [0, 6, 4, 0, 7, 6],
                 [7, 5, 0, 7, 6], [0, 5, 0, 7, 6], [4, 0, 6, 7], [8, 3, 0, 6]]
    with Fixture(args.fixture) as fixture:
        for i in range(448):
            door = [-0x80000000, -1, 0, 8, 9, 10, 11, 12, 0x7FFFFFFF][i % 9]
            first = [0, 127, 128, 255][i % 4]
            second = [255, 128, 127, 0][(i // 4) % 4]
            flags = [0, 1 << 17, 0xFFFFFFFF, rng.getrandbits(32)][(i // 16) % 4]
            vehicle = int(i % 5 != 0)
            actions = sequences[i % len(sequences)]
            if not vehicle:
                actions = [x for x in actions if x != 8]
            delta = rng.choice([bits(0), bits(4), bits(-7), 0x80000000, 0x7FC12345])
            inputs = [door, first, second, flags, vehicle, delta, len(actions), *actions]
            fixture.emit('L', *inputs, *runner.run(door, first, second, flags, vehicle, delta, actions))


if __name__ == '__main__':
    main()
