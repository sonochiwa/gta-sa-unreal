"""CTaskComplexUseSwatRope: complete entry points against synthetic scene/task-manager services.

The native task, base destructors and child constructors run unmodified. Host boundaries are
reference management, allocation/deletion, virtual task/event dispatch, ground/rope scene queries
and speech. No executable bytes, converted content or original tables are written.
"""
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments, s32
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP
from unicorn import UC_HOOK_CODE
import random

TASK, COPY, PED, HELI = 0x2000000, 0x2000100, 0x2001000, 0x2002000
SUB, CHILD, EVENT, MATRIX = 0x2003000, 0x2004000, 0x2005000, 0x2006000
OTHER_SUB = SUB + 0x100
VTABLE, GET_TYPE, ABORT, DELETE, EVENT_TYPE = 0x2007000, 0x2008000, 0x2008010, 0x2008020, 0x2008030
N = 42


class Oracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        for addr, method, pop in [
            (0x571B70, self.register, 4), (0x571A00, self.cleanup, 4),
            (0x61A5A0, self.allocate, 0), (0x61A5B0, self.free, 0),
            (GET_TYPE, self.child_type, 0), (ABORT, self.abort, 12),
            (DELETE, self.delete, 4), (EVENT_TYPE, self.event_type, 0),
            (0x616920, self.ground, 0), (0x555E40, self.rope, 0),
            (0x5EFFE0, self.say, 24),
        ]: self.service(addr, method, pop)
        # Observe, do not replace, the relocated pause constructor's actual argument.
        self.uc.hook_add(UC_HOOK_CODE, self.pause, begin=0x48E750, end=0x48E750)

    def this(self): return self.uc.reg_read(UC_X86_REG_ECX)
    def handle(self, value): return {0: -1, HELI: 10, SUB: 50, OTHER_SUB: 51, CHILD: 60, EVENT: 70}[value]
    def log(self, *values): self.trace.extend(values)

    def register(self, o, arg):
        assert arg(0) == self.active + 0x18
        self.log(1, self.handle(self.this()))
        if self.v[36]: self.write(arg(0), '<I', 0)

    def cleanup(self, o, arg):
        assert arg(0) == self.active + 0x18
        self.log(2, self.handle(self.this()))

    def allocate(self, o, arg):
        size = arg(0)
        if self.tag == 'K':
            assert size == 28
            self.log(3, 108)
            return COPY if self.v[35] else 0
        kind = {8: 200, 24: 202, 32: 423}[size]
        self.log(3, kind)
        self.allocated = bool(self.v[35])
        return CHILD if self.allocated else 0

    def pause(self, uc, address, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        duration = self.read(sp + 4, '<i')[0]
        self.log(4, duration)

    def free(self, o, arg):
        assert arg(0) == TASK
        self.log(5, self.handle(self.read(TASK + 8, '<I')[0]))

    def child_type(self, o, arg):
        assert self.this() == SUB
        self.log(6, 50)
        return self.v[5]

    def abort(self, o, arg):
        assert self.this() in [SUB, OTHER_SUB] and arg(0) == PED
        self.log(7, self.handle(self.this()), s32(arg(1)), self.handle(arg(2)),
                 *self.read(PED + 0x1C, '<I'), *self.read(PED + 0x46C, '<I'))
        self.write(PED + 0x1C, '<I', self.read(PED + 0x1C, '<I')[0] ^ self.v[39])
        self.write(PED + 0x46C, '<I', self.read(PED + 0x46C, '<I')[0] ^ self.v[40])
        result = (self.v[34] >> self.aborts) & 1
        self.aborts += 1
        return result

    def delete(self, o, arg):
        assert self.this() == SUB and arg(0) == 1
        self.log(8, 50, self.handle(self.read(TASK + 8, '<I')[0]))

    def event_type(self, o, arg):
        assert self.this() == EVENT
        value = self.v[8 + self.events]
        self.events += 1
        self.log(9, 70, value)
        return value

    def ground(self, o, arg):
        self.log(10, *self.read(arg(0), '<3I'))
        self.write(arg(0) + 8, '<I', self.v[29])
        if self.v[41]: self.write(TASK + 8, '<I', OTHER_SUB)

    def rope(self, o, arg):
        assert arg(3) == 0
        self.log(11, s32(arg(0)), arg(1))
        if self.v[30]: self.write(arg(2), '<3I', *self.v[31:34])
        return self.v[30]

    def say(self, o, arg):
        assert self.this() == PED
        assert [arg(i) for i in range(6)] == [177, 0, bits(1.), 0, 0, 0]
        self.log(12)
        return -1

    def setup(self, tag, v):
        self.v, self.tag, self.active = v, tag, COPY if tag == 'K' else TASK
        self.trace, self.aborts, self.events, self.allocated = [], 0, 0, False
        self.zero(TASK, 0x10000)
        self.write(0, '<I', 0xFFFFFFFF)
        self.write(TASK + 8, '<III', SUB if v[4] else 0, v[0] & 0xFFFFFFFF, v[1])
        self.write(TASK + 0x14, '<BI', 0xA6 | v[2], 0) # +18 written separately
        self.write(TASK + 0x18, '<I', HELI if v[3] else 0)
        self.write(SUB, '<I', VTABLE)
        self.write(OTHER_SUB, '<I', VTABLE)
        self.write(VTABLE, '<I', DELETE)
        self.write(VTABLE + 0x10, '<I', GET_TYPE)
        self.write(VTABLE + 0x18, '<I', ABORT)
        self.write(EVENT, '<I', VTABLE + 0x100)
        self.write(VTABLE + 0x104, '<I', EVENT_TYPE)
        self.write(PED + 0x14, '<I', MATRIX if v[0] & 1 else 0)
        self.position_address = MATRIX + 0x30 if v[0] & 1 else PED + 4
        self.write(self.position_address, '<3I', *v[18:21])
        self.write(PED + 0x44, '<3I', *v[21:24])
        self.write(PED + 0x540, '<I', v[15])
        self.write(PED + 0x558, '<II', *v[24:26])
        self.write(PED + 0x1C, '<I', v[26])
        self.write(PED + 0x46C, '<I', v[27])
        self.write(HELI + 0x3BA, '<B', v[16])
        self.write(HELI + 0x4C0, '<I', v[17])
        self.write(0xB7CB5C, '<I', v[28])

    def state(self, task):
        child, rope, fraction = self.read(task + 8, '<III')
        return [self.handle(child), s32(rope), fraction, self.read(task + 0x14, '<B')[0] & 1,
                self.handle(self.read(task + 0x18, '<I')[0])]

    def run_case(self, tag, v):
        self.setup(tag, v)
        result, snapshot = 0, []
        if tag == 'C':
            if v[2]: self.call(0x659470, v[0], HELI if v[3] else 0, this=TASK)
            else: self.call(0x659410, v[0], this=TASK)
        elif tag == 'K':
            p = self.call(0x659C30, this=TASK)
            result = int(p != 0)
            snapshot = self.state(p) if p else [-777]*5
        elif tag == 'D': self.call(0x65A3C0, v[37], this=TASK)
        elif tag == 'A': result = self.call(0x659530, PED, v[6], EVENT if v[7] else 0, this=TASK) & 255
        elif tag == 'Q': result = self.handle(self.call(0x659620, v[38], PED, this=TASK))
        elif tag == 'F': result = self.handle(self.call(0x65A440, PED, this=TASK))
        elif tag == 'N': result = self.handle(self.call(0x65A3E0, PED, this=TASK))
        elif tag == 'P': result = self.handle(self.call(0x65A460, PED, this=TASK))
        else: raise ValueError(tag)
        created = [-1, 0]
        if self.allocated:
            vt = self.read(CHILD, '<I')[0]
            kind = self.call(self.read(vt + 0x10, '<I')[0], this=CHILD)
            created = [kind, self.read(CHILD + 0x14, '<i')[0] if kind == 202 else 0]
        ped = [*self.read(self.position_address, '<3I'), *self.read(PED + 0x44, '<3I'),
               *self.read(PED + 0x540, '<I'), *self.read(PED + 0x558, '<2I'),
               *self.read(PED + 0x1C, '<I'), *self.read(PED + 0x46C, '<I')]
        return [result, *self.state(TASK), *ped, *snapshot, *created, len(self.trace), *self.trace]


def cases(seed):
    rng = random.Random(seed)
    floats = [bits(x) for x in [-100., -2., -0., 0., 0.0001, .003, .03, .05, 1., 2., 4., 20., 1000., 1e8]]
    floats += [bits(20.)-1, bits(20.)+1, 0x7F800000, 0xFF800000, 0x7FC12345, 0xFFC12345]
    for tag, count in [('C', 512), ('K', 512), ('D', 512), ('A', 2048), ('Q', 512), ('F', 256), ('N', 512), ('P', 4096)]:
        for i in range(count):
            v = [0]*N
            v[0] = rng.choice([-0x80000000, -1, 0, 1, 5, 0x7FFFFFFF])
            v[1] = rng.choice(floats)
            v[2:5] = [rng.randrange(2) for _ in range(3)]
            v[5] = rng.choice([200, 202, 423, 0, -1, 424, 0x516, 0x7FFFFFFF])
            v[6] = rng.choice([-0x80000000, -1, 0, 1, 2, 3, 0x7FFFFFFF])
            v[7] = int(v[6] != 2 or rng.randrange(2))
            # Include changing virtual answers, to prove short-circuit query count/order.
            v[8:15] = [rng.choice([0, 10, 52, 58, 66, 64, 73, 41, -1, 0x7FFFFFFF]) for _ in range(7)]
            if i % 3 != 0: v[8:15] = [rng.choice([0, 10, 52, 58, 66, 64, 73, 41, -1])]*7
            v[15] = rng.choice(floats)
            v[16] = rng.choice([0, 57, 58, 59, 255])
            v[17] = rng.choice(floats)
            v[18:26] = [rng.choice(floats) for _ in range(8)]
            v[26:28] = [rng.getrandbits(32), rng.getrandbits(32)]
            v[28:30] = [rng.choice(floats), rng.choice(floats)]
            v[30] = rng.randrange(2)
            v[31:34] = [rng.choice(floats) for _ in range(3)]
            v[34] = rng.randrange(4)
            v[35:37] = [rng.randrange(2), rng.randrange(2)]
            v[37] = rng.choice([0, 1, 2, 3, 128, 254, 255])
            v[38] = rng.choice([200, 202, 423, 0x516, -1, 0, 201, 424, 0x7FFFFFFF])
            v[39:41] = [rng.getrandbits(32), rng.getrandbits(32)]
            if tag in ['A', 'N', 'P']: v[4] = 1
            if tag == 'P':
                v[41] = int(i % 5 == 0)
                v[5] = [202, 423, 423, 200][i % 4]
                # Exact/adjacent 2m boundary as well as unconstrained world answers.
                if i % 3:
                    v[20] = rng.choice([bits(4.)-1, bits(4.), bits(4.)+1])
                    v[29] = bits(2.)
            yield tag, v
    # Measured x87 NaN selection, including a signaling memory operand.
    nan_bits = [0x7FC00001, 0xFFC00001, 0x7FE12345, 0xFFE12345, 0x7F800001, 0xFF800001, 0x7FA12345]
    base = [0]*N
    base[3], base[35], base[15], base[17] = 1, 1, bits(100.), bits(1000.)
    for a in nan_bits:
        for b in nan_bits:
            for output in [bits(5.), 0x7F800001, 0xFFA12345]:
                v = base.copy()
                v[2], v[4], v[5], v[20], v[29], v[30] = 0, 1, 423, bits(4.), bits(2.), 1
                v[1], v[24], v[28] = b, b, a
                v[31:34] = [output]*3
                yield 'P', v


def main():
    args = oracle_arguments(__doc__, seed=332)
    oracle = Oracle(args.exe)
    with Fixture(args.fixture) as f:
        f.comment('Synthetic states and host responses only; x87 PC=24; all target entry points execute.')
        for tag, v in cases(args.seed): f.emit(tag, *v, *oracle.run_case(tag, v))


if __name__ == '__main__': main()
