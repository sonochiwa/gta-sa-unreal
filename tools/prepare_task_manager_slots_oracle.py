"""Issue #133: CTaskManager slots, real task trees, no gameplay substitutions.

Only task allocation is a service. Pause, IgnoreWeaponRange and Sequence virtual
methods, child creation and pool releases execute original instructions. Hooks
observe virtual calls and deletion with slot snapshots. L lifecycle; Q queries;
S secondary installation including a complex root with a real cloned Pause child.
"""
import random
from exe_oracle import ExeOracle, Fixture, oracle_arguments
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP

A = ExeOracle.DATA
PED, EVENT, POOL, FLAGS, HEADER = [A + n for n in (0x1000, 0x2000, 0x10000, 0x30000, 0x31000)]


class Oracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.active = False
        self.ops = {}
        self.service(0x61A5A0, lambda o, a: self.reserve(0))
        self.uc.hook_add(UC_HOOK_MEM_WRITE, self.release, begin=FLAGS, end=FLAGS + 255)
        self.uc.hook_add(UC_HOOK_CODE, self.observe)

    def ptr(self, h):
        return POOL + (h - 1) * 128 if h else 0

    def handle(self, p):
        return (p - POOL) // 128 + 1 if p else 0

    def snapshot(self):
        return [self.handle(p) for p in self.read(A, '<11I')]

    def observe(self, uc, address, size, data):
        if not self.active or address not in self.ops:
            return
        p = uc.reg_read(UC_X86_REG_ECX)
        if not POOL <= p < POOL + self.n * 128:
            return
        op = self.ops[address]
        self.trace += [op, self.handle(p)]
        sp = uc.reg_read(UC_X86_REG_ESP)
        if op == 3:
            self.trace += [int(self.read(sp + 4, '<I')[0] != 0)]
        elif op == 4:
            self.trace += [self.read(sp + 8, '<i')[0], int(self.read(sp + 12, '<I')[0] != 0), int(self.read(sp + 4, '<I')[0] == PED)]

    def release(self, uc, access, address, size, value, data):
        if self.active and value & 0x80:
            self.trace += [5, address - FLAGS + 1, *self.snapshot()]

    def reserve(self, kind):
        self.n += 1
        self.kinds.append(kind)
        self.write(FLAGS + self.n - 1, '<B', 1)
        return self.ptr(self.n)

    def make(self, kind, time=0):
        p = self.reserve(kind)
        if kind == 0:
            self.call(0x48E750, time, this=p)
        elif kind == 1:
            self.call(0x474620, 1, this=p)
        else:
            self.call(0x632BD0, this=p)
        table = self.read(p, '<I')[0]
        for op, offset in ((1, 0x10), (2, 8), (3, 0x14), (4, 0x18)):
            fn = self.read(table + offset, '<I')[0]
            assert fn not in self.ops or self.ops[fn] == op
            self.ops[fn] = op
        return p

    def states(self):
        out = []
        for h, kind in enumerate(self.kinds, 1):
            alive = not bool(self.read(FLAGS + h - 1, '<B')[0] & 0x80)
            out += [int(alive), kind]
            out += list(self.read(self.ptr(h) + 8, '<IiBB')) if alive and kind == 0 else [0] * 4
        return out

    def reset(self):
        self.active = False
        self.zero(A, 0x32000)
        self.n, self.kinds, self.trace = 0, [], []
        self.write(0xB744A8, '<I', HEADER)
        self.write(HEADER, '<4I', POOL, FLAGS, 256, 255)
        self.uc.mem_write(FLAGS, bytes([0x80]) * 256)
        self.write(0xB7CB84, '<I', 0xFFFFFFFE)
        self.call(0x6816A0, PED, this=A)


def main():
    args = oracle_arguments(__doc__, seed=133)
    o = Oracle(args.exe)
    rng = random.Random(args.seed)
    with Fixture(args.fixture) as f:
        for i in range(160):
            mask = [0, 1, 0x7FF, 0x22, rng.randrange(2048)][i % 5]
            kinds, op, slot = rng.randrange(2048), (i // 5) % 5, i % 6
            o.reset()
            initial = o.snapshot()
            for j in range(11):
                if mask & (1 << j):
                    o.write(A + j * 4, '<I', o.make((kinds >> j) & 1, 100 + j))
            incoming = 0
            if op == 3:
                incoming = o.make(0, 999)
            o.active = True
            if op == 0:
                o.call(0x681850, this=A)
            elif op == 1:
                o.call(0x6818A0, this=A)
            elif op == 2:
                o.call(0x681BD0, this=A)
            elif op == 3:
                o.call(0x681B60, incoming, slot, this=A)
                o.call(0x681B60, incoming, slot, this=A)  # identity no-op
            else:
                o.call(0x6819A0, EVENT, this=A)
            result = [*initial, *o.snapshot(), *o.states(), o.handle(o.call(0x681810, slot, this=A)), o.call(0x681820, 0, this=A) & 255]
            o.call(0x6816D0, this=A)
            f.emit('L', mask, kinds, op, slot, *result, *o.snapshot(), len(o.trace), *o.trace)
        for i in range(64):
            depth, priority, wanted, event = i % 4, (i // 4) % 5, [202, 244, 1033, 999][(i // 8) % 4], i % 2
            o.reset()
            root, previous = 0, 0
            for j in range(depth):
                p = o.make(0 if j == depth - 1 else 2, 77)
                if not root:
                    root = p
                if previous:
                    o.call(0x61A430, p, this=previous)
                previous = p
            o.write(A + priority * 4, '<I', root)
            other = o.make(1)
            o.write(A + ((priority + 1) % 5) * 4, '<I', other)
            secondary = o.make(0, 88)
            o.write(A + 0x14 + 5 * 4, '<I', secondary)
            o.active = True
            result = [o.handle(o.call(0x6817D0, priority, wanted, this=A)),
                      o.handle(o.call(0x681970, root)), o.handle(o.call(0x681A00, priority, this=A)),
                      o.handle(o.call(0x681810, 5, this=A)), o.call(0x681820, secondary, this=A) & 255,
                      o.call(0x681820, 0, this=A) & 255, o.call(0x681820, other, this=A) & 255]
            o.call(0x6819A0, EVENT if event else 0, this=A)
            f.emit('Q', depth, priority, wanted, event, *result, *o.snapshot(), *o.states(), len(o.trace), *o.trace)
        for i in range(12):
            mode, slot = i % 2, i // 2
            o.reset()
            o.write(A + 0x14 + slot * 4, '<I', o.make(0, 111))
            root = o.make(2)
            if mode:
                template = o.make(0, 222)
                o.write(root + 0x10, '<I', template)
            o.active = True
            o.call(0x681B60, root, slot, this=A)
            f.emit('S', mode, slot, *o.snapshot(), *o.states(), len(o.trace), *o.trace)


if __name__ == '__main__':
    main()
