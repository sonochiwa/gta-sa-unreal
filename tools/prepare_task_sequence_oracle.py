"""CTaskComplexSequence (#291), executing real native Pause children, no gameplay stubs.

Only task allocation is a service. Child constructors/clones/abort/getters/destructors
and native task-pool release run original code. Hooks record ordered virtual calls and
pool releases, including sequence state at destruction. L lifecycle, P progression,
C clone, H production ScriptPedTaskState projection. Floats/assets are not required.
"""
import random

from exe_oracle import ExeOracle, Fixture, oracle_arguments, s32
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP

A = ExeOracle.DATA
COPY, PROGRESS, REPEAT = A + 0x1000, A + 0x2000, A + 0x2004
POOL, FLAGS, HEADER = A + 0x10000, A + 0x30000, A + 0x31000


class Oracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.trace = []
        self.ready = False
        self.service(0x61A5A0, self.allocate)
        for address in (0x48E780, 0x48E800, 0x48E810, 0x4746B0):
            self.uc.hook_add(UC_HOOK_CODE, self.observe, begin=address, end=address)
        self.uc.hook_add(UC_HOOK_MEM_WRITE, self.release, begin=FLAGS, end=FLAGS + 255)

    def pointer(self, handle):
        return POOL + (handle - 1) * 128 if handle else 0

    def handle(self, pointer):
        return (pointer - POOL) // 128 + 1 if pointer else 0

    def snapshot(self, p):
        return [self.read(p + 0xC, '<i')[0], self.read(p + 0x30, '<i')[0],
                self.read(p + 0x34, '<i')[0], self.read(p + 0x38, '<B')[0],
                self.read(p + 0x3C, '<i')[0], self.handle(self.read(p + 8, '<I')[0]),
                *[self.handle(x) for x in self.read(p + 0x10, '<8I')]]

    def observe(self, uc, address, size, data):
        handle = self.handle(uc.reg_read(UC_X86_REG_ECX))
        if address == 0x48E780:
            self.trace += [1, handle]
        elif address == 0x48E800:
            self.trace += [4, handle]
        else:
            sp = uc.reg_read(UC_X86_REG_ESP)
            ped, priority, event = self.read(sp + 4, '<IiI')
            self.trace += [5, handle, ped, priority, event]

    def release(self, uc, access, address, size, value, data):
        if self.ready and value & 0x80:
            self.trace += [3, address - FLAGS + 1, *self.snapshot(self.watch)]

    def reserve(self):
        self.next_handle += 1
        h = self.next_handle
        self.write(FLAGS + h - 1, '<B', 1)
        return self.pointer(h)

    def allocate(self, o, arg):
        if arg(0) == 0x40:
            self.zero(COPY, 0x80)
            return COPY  # outer allocation must succeed: native dereferences null
        self.allocations += 1
        ok = self.allocations != self.fail_at
        self.trace += [2, arg(0), int(ok)]
        return self.reserve() if ok else 0

    def pause(self, time):
        p = self.reserve()
        self.call(0x48E750, time, this=p)
        return p

    def destroy(self, p):
        if p:
            table = self.read(p, '<I')[0]
            self.call(self.read(table, '<I')[0], 1, this=p)

    def pause_state(self, p):
        if not p:
            return []
        return [*self.read(p + 0x14, '<i'), *self.read(p + 8, '<IiBB'),
                int(self.read(p + 4, '<I')[0] != 0)]

    def reset(self, mask):
        self.ready = False
        self.zero(A, 0x32000)
        self.trace = []
        self.next_handle = self.allocations = self.fail_at = 0
        self.write(0xB744A8, '<I', HEADER)
        self.write(HEADER, '<4I', POOL, FLAGS, 256, 255)
        self.uc.mem_write(FLAGS, bytes([0x80]) * 256)
        self.watch = A
        self.call(0x632BD0, this=A)
        for i in range(8):
            if mask & (1 << i):
                self.call(0x632D50, i, self.pause(100 + i), this=A)
        self.trace = []
        self.ready = True

    def configure(self, progress, mode, repeats, can, refs):
        self.write(A + 0xC, '<i', progress)
        self.write(A + 0x30, '<ii', mode, repeats)
        self.write(A + 0x38, '<B', can)
        self.write(A + 0x3C, '<i', refs)


def main():
    args = oracle_arguments(__doc__, seed=291)
    o = Oracle(args.exe)
    rng = random.Random(args.seed)
    with Fixture(args.fixture) as f:
        for i in range(192):
            mask = [0, 1, 0x80, 0x55, 0xFF, rng.randrange(256)][i % 6]
            operation, value = (i // 6) % 4, [0, 1, 2, 255][(i // 24) % 4]
            refs = [0, 1, 2, -1, -0x80000000][i % 5]
            index = [0, 7, 8, 0x7FFFFFFF][i % 4]
            incoming, now = (i // 24) % 2, (0xFFFFFF00 + i) & 0xFFFFFFFF
            o.reset(mask)
            o.configure(5, -3, 0x7FFFFFFF, 2, refs)
            child = o.pause(777)
            o.write(A + 8, '<I', child)
            result = []
            if operation == 0:
                p = o.pause(-99) if incoming else 0
                result += [o.call(0x632D10, p, this=A) & 0xFF]
                p = o.pause(-88) if incoming else 0
                o.call(0x632D50, index, p, this=A)
            elif operation == 1:
                o.call(0x463610, value, this=A)
                result += o.snapshot(A)
                o.call(0x636BC0, this=A)
            elif operation == 2:
                result += [o.call(0x41BF10, 202, this=A) & 0xFF,
                           o.call(0x41BF10, 999, this=A) & 0xFF]
                o.call(0x632C10, this=A)
            else:
                o.write(0xB7CB84, '<I', now)
                result += [o.call(0x632C00, 42, -7, 77, this=A) & 0xFF,
                           o.handle(o.call(0x632D00, 42, this=A))]
                result += o.pause_state(child)
            result += o.snapshot(A)
            o.call(0x6389F0, this=A)
            f.emit('L', mask, operation, value, refs, index, incoming, now, *result, len(o.trace), *o.trace)
        for i in range(256):
            mask = rng.randrange(128) * 2 + 1  # task 0 exists for repeat wrap
            mode = [0, 1, 2, 3, -1, -0x80000000][i % 6]
            progress = rng.randint(-1, 7)
            repeats = [0, 1, 2, -1, 0x7FFFFFFF][i % 5]
            own, alias, fail = i % 2, int(i % 11 == 0), int(i % 9 == 0)
            if alias:
                mask = 255
                repeats = progress
                own = 0
            o.reset(mask)
            o.configure(progress, mode, repeats, 7, 3)
            o.fail_at = 1 if fail else 0
            o.write(PROGRESS, '<i', progress)
            o.write(REPEAT, '<i', repeats)
            if own:
                p = o.call(0x638A40, 42, this=A)
                cursors = [o.read(A + 0xC, '<i')[0], o.read(A + 0x34, '<i')[0]]
            else:
                repeat_ptr = PROGRESS if alias else REPEAT
                p = o.call(0x632C70, 42, PROGRESS, repeat_ptr, this=A)
                cursors = [o.read(PROGRESS, '<i')[0], o.read(repeat_ptr, '<i')[0]]
            result = [*cursors, *o.snapshot(A), o.handle(p), *o.pause_state(p)]
            o.destroy(p)
            f.emit('P', mask, mode, progress, repeats, own, alias, fail, *result, len(o.trace), *o.trace)
        for i in range(96):
            mask = [0, 255, 0x81, rng.randrange(256)][i % 4]
            mode, progress = [-3, 0, 1, 3][i % 4], (i % 9) - 1
            fail = [0, 1, 2, 5][(i // 4) % 4]
            o.reset(mask)
            o.configure(progress, mode, 99, 255, -7)
            child = o.pause(777)
            o.write(A + 8, '<I', child)
            for p in o.read(A + 0x10, '<8I'):
                if p:
                    o.write(p + 8, '<IiBB', 0xFFFFFFFF, -5, 1, 1)
            o.fail_at = fail
            o.call(0x5F6710, this=A)
            result = o.snapshot(COPY)
            for p in o.read(COPY + 0x10, '<8I'):
                if p:
                    result += o.pause_state(p)
            result += o.snapshot(A)
            o.watch = COPY
            o.call(0x6389F0, this=COPY)
            f.emit('C', mask, mode, progress, fail, *result, len(o.trace), *o.trace)
        for i in range(48):
            mask, progress, fail = [0, 0x55, 0x80, 255][i % 4], (i // 4) % 8, i % 2
            o.reset(mask)
            o.configure(progress, 2, 9, 0, 0)
            o.fail_at = 1 if fail else 0
            p = o.call(0x638A60, 42, this=A)
            result = [*o.snapshot(A), o.handle(p), *o.pause_state(p)]
            o.destroy(p)
            f.emit('F', mask, progress, fail, *result, len(o.trace), *o.trace)
        for i in range(8):
            mask = [0, 0x80, 0x55, 255][i % 4]
            priority = [-0x80000000, -1, 0, 1, 2, 3, 0x7FFFFFFF, 127][i]
            o.reset(mask)
            p = o.reserve()
            o.call(0x474620, 1, this=p)
            o.write(A + 8, '<I', p)
            result = [o.call(0x632C00, 42, priority, 77, this=A) & 0xFF,
                      o.handle(o.call(0x632D00, 42, this=A)), *o.snapshot(A)]
            o.call(0x6389F0, this=A)
            f.emit('B', mask, priority, *result, len(o.trace), *o.trace)
        for length in range(1, 9):
            for repeat in (0, 1):
                o.reset((1 << length) - 1)
                o.configure(0, repeat, 0, 0, 0)
                p = o.call(0x638A60, 42, this=A)
                current_start = 100
                result = []
                for step in range(3 * length + 2):
                    if step and p:
                        o.destroy(p)
                        current_start = 100 + step * 17
                        p = o.call(0x638A40, 42, this=A)
                    result += [o.read(A + 0xC, '<i')[0] if p else -1,
                               o.read(p + 0x14, '<i')[0] if p else -1, current_start]
                o.destroy(p)
                f.emit('H', length, repeat, *result)


if __name__ == '__main__':
    main()
