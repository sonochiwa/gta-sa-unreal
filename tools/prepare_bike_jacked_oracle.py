"""CTaskSimpleBikeJacked: run all eight entry points of the reviewed executable.

Only host boundaries are substituted: references, allocation, animation lookup/blending,
audio/radio/speech, seated placement and event-queue insertion. The event constructor/destructor,
association callback setter, task base/clone and line-up constructor/destructor execute natively.
No executable bytes or game data are written to the fixture.
"""
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments, s32
from unicorn.x86_const import UC_X86_REG_ECX
import random

TASK, COPY, PED, DRAG = 0x2000000, 0x2000100, 0x2001000, 0x2002000
VEH, OWN, UTIL, ANIM, BLEND = 0x2003000, 0x2004000, 0x2005000, 0x2005100, 0x2005200
DRAG_ANIMS, VTABLE, RIDE, RIDE_STUB, FEMALE_STUB = 0x2006000, 0x2007000, 0x2007200, 0x2007300, 0x2007400
CLUMP, DRAG_CLUMP, INTEL = 0x2008000, 0x2008100, 0x2009000
N = 33


class Oracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.trace = []
        for address, method, pop in [
            (0x571B70, self.register, 4), (0x571A00, self.cleanup, 4),
            (0x61A5A0, self.alloc_task, 0), (0x82119A, self.alloc_util, 0),
            (0x8214BD, self.free_util, 0), (0x5DFD90, self.radio, 0),
            (0x4F5BA0, self.exit_audio, 0), (0x4D68B0, self.lookup, 0),
            (0x821B1E, self.random_number, 0), (0x5EFFE0, self.say, 24),
            (0x4D4610, self.blend, 0), (0x4E2BB0, self.ped_audio, 28),
            (0x4AB420, self.add_event, 8), (0x5DF910, self.position, 0),
            (RIDE_STUB, self.ride, 0), (FEMALE_STUB, self.female, 0),
        ]:
            self.service(address, method, pop)

    def this(self):
        return self.uc.reg_read(UC_X86_REG_ECX)

    def handle(self, p):
        return {0: -1, VEH: 10, OWN: 11, PED: 30, DRAG: 20}[p]

    def log(self, *values):
        self.trace.extend(values)

    def ref(self, arg, kind):
        p = arg(0)
        slot = {self.active + 0x14: 0, self.active + 0x20: 1}.get(p)
        if slot is None:
            # Local CEventKnockOffBike: vehicle is +38, dragging ped +30.
            slot = 2 if self.this() == VEH else 3
        h = self.handle(self.read(p, '<I')[0])
        self.log(kind, slot, h, self.read(self.active + 0x10, '<i')[0])
        if kind == 1 and self.v[24] & (1 << slot):
            self.write(p, '<I', 0)

    def register(self, o, arg): self.ref(arg, 1)
    def cleanup(self, o, arg): self.ref(arg, 2)

    def alloc_task(self, o, arg):
        assert arg(0) == 44
        self.log(3)
        return COPY if self.v[22] else 0

    def alloc_util(self, o, arg):
        assert arg(0) == 28
        self.log(4)
        return UTIL if self.v[23] else 0

    def free_util(self, o, arg):
        assert arg(0) == UTIL
        self.log(5, *self.read(UTIL, '<7I'), self.read(self.active + 0x10, '<i')[0])

    def radio(self, o, arg):
        assert self.this() == PED
        self.log(6, 30)

    def exit_audio(self, o, arg): self.log(7, self.handle(self.this() - 0x138))

    def lookup(self, o, arg):
        assert arg(0) == DRAG_CLUMP
        id = arg(1)
        self.log(8, 20, id)
        i = {0x16D: 0, 0x16C: 1, 0x16B: 2}[id]
        return DRAG_ANIMS + i * 0x100 if self.v[13] & (1 << i) else 0

    def random_number(self, o, arg):
        self.log(9, self.v[17])
        return self.v[17]

    def say(self, o, arg):
        assert [arg(i) for i in range(1, 6)] == [0, bits(1.), 0, 0, 0]
        h = self.handle(self.this())
        self.log(10, h, arg(0))
        return self.v[20 if h == 30 else 21]

    def blend(self, o, arg):
        assert arg(0) == CLUMP
        self.log(11, s32(arg(1)), s32(arg(2)), arg(3), self.read(self.active + 0x10, '<i')[0])
        return BLEND

    def ped_audio(self, o, arg):
        assert self.this() == PED + 0x138
        assert [arg(i) for i in range(7)] == [0x48, 0, bits(1.), 0, 0, 0, 0]
        self.log(12)

    def add_event(self, o, arg):
        assert self.this() == INTEL + 0x68 and arg(1) == 1
        p = arg(0)
        flags = self.read(p + 0x35, '<B')[0]
        self.log(13, self.handle(self.read(p + 0x38, '<I')[0]),
                 self.handle(self.read(p + 0x30, '<I')[0]),
                 *self.read(p + 0xC, '<8I'), self.read(p + 0x2C, '<i')[0],
                 self.read(p + 0x34, '<B')[0], flags & 1, (flags >> 1) & 1,
                 self.read(p + 0x36, '<B')[0], self.read(p + 0x37, '<B')[0],
                 self.read(self.active + 0x10, '<i')[0])
        return 0

    def position(self, o, arg):
        assert self.this() == PED
        self.log(14, 30)

    def ride(self, o, arg):
        assert self.this() == VEH
        return RIDE

    def female(self, o, arg):
        assert self.this() == PED + 0x294
        return self.v[19]

    def setup(self, v):
        self.v, self.trace, self.active = v, [], TASK
        self.zero(TASK, 0x10000)
        self.write(0, '<I', 0xFFFFFFFF)
        self.write(TASK + 8, '<B', v[5])
        self.write(TASK + 0xC, '<IIIII', ANIM if v[6] else 0, v[7] & 0xFFFFFFFF,
                   VEH if v[0] else 0, v[2] & 0xFFFFFFFF, v[3] & 0xFFFFFFFF)
        self.write(TASK + 0x20, '<IB', DRAG if v[1] else 0, v[4])
        self.write(TASK + 0x28, '<I', UTIL if v[8] else 0)
        self.write(UTIL, '<7I', bits(1.), bits(-2.), bits(3.), bits(-77.), 0xFFFFFFFE, 2, 11)
        for a in [ANIM, BLEND]:
            self.write(a + 0x1C, '<I', bits(17.))
            self.write(a + 0x30, '<III', 1, 0x648D30, TASK)
        for i in range(3): self.write(DRAG_ANIMS + i * 0x100 + 0x20, '<I', v[14+i])
        self.write(PED + 0x18, '<I', CLUMP)
        self.write(DRAG + 0x18, '<I', DRAG_CLUMP)
        self.write(PED + 0x46C, '<I', (0xEAEAEAEA & ~0x100) | (v[9] << 8))
        self.write(PED + 0x47C, '<I', INTEL)
        self.write(PED + 0x58C, '<I', [0, VEH, OWN][v[11]])
        self.write(PED + 0x598, '<I', v[10])
        self.write(VEH, '<I', VTABLE)
        self.write(VEH + 0x460, '<I', PED if v[12] else DRAG)
        self.write(VTABLE + 0xBC, '<I', RIDE_STUB)
        self.write(RIDE, '<i', -12345) # signed group, not a byte
        self.write(PED + 0x294, '<I', VTABLE + 0x200)
        self.write(VTABLE + 0x21C, '<I', FEMALE_STUB)
        self.write(VEH + 0x13C, '<I', VEH) # audio entity's vehicle pointer
        self.write(VEH + 0x1D4, '<b', v[18]) # type-for-name (+138+9C)
        self.write(VEH + 0x1DC, '<B', 1) # audio enabled (+138+A4)
        self.write(VEH + 0x44, '<3I', *v[27:30])
        self.write(VEH + 0xE0, '<3I', *v[30:33])
        self.write(0xB7CB84, '<I', v[26])

    def state(self, task):
        a, finish, veh, door, down = self.read(task + 0xC, '<IIIII')
        drag = self.read(task + 0x20, '<I')[0]
        utility = self.read(task + 0x28, '<I')[0]
        out = [self.handle(veh), self.handle(drag), s32(door), s32(down),
               self.read(task + 0x24, '<B')[0], int(self.read(task + 8, '<B')[0] != 0),
               {0: 0, ANIM: 1, BLEND: 2}[a], s32(finish), int(utility != 0)]
        out += list(self.read(utility, '<7I')) if utility else [0]*7
        for ptr in [ANIM, BLEND]:
            callback, data = self.read(ptr + 0x34, '<II')
            cb = {0x648D30: 1, 0x4D1390: 2}.get(callback, 0)
            assert data == (0 if cb == 2 else TASK)
            out.extend([self.read(ptr + 0x1C, '<I')[0], cb])
        return out

    def run_case(self, tag, v):
        self.setup(v)
        result, snapshot = 0, []
        if tag == 'C':
            self.call(0x648B90, VEH if v[0] else 0, v[2], v[3], DRAG if v[1] else 0, v[4], this=TASK)
        elif tag == 'K':
            self.active = COPY
            p = self.call(0x64A200, this=TASK)
            result = int(p != 0)
            snapshot = self.state(p) if p else [-777]*20
            # Original task is also compared: clone must not steal its state.
        elif tag == 'D': self.call(0x648C40, this=TASK)
        elif tag == 'A': result = self.call(0x648CE0, PED, v[25], 0, this=TASK) & 255
        elif tag == 'S': result = self.call(0x648D00, PED, this=TASK) & 255
        elif tag == 'F': self.call(0x648D30, ANIM, TASK)
        elif tag == 'P': result = self.call(0x64C970, PED, this=TASK) & 255
        elif tag == 'T':
            self.log(20, self.call(0x64C970, PED, this=TASK) & 255)
            self.call(0x648D30, BLEND, TASK)
            self.log(21, self.call(0x64C970, PED, this=TASK) & 255)
            self.log(22, self.call(0x64C970, PED, this=TASK) & 255)
            self.call(0x648C40, this=TASK)
        else: raise ValueError(tag)
        task_type = self.call(0x648C30, this=TASK)
        return [result, task_type, *self.state(TASK), *snapshot, len(self.trace), *self.trace]


def cases(seed):
    rng = random.Random(seed)
    times = [bits(0.), bits(.3)-1, bits(.3), bits(.3)+1, bits(-1.), 0x7F800000, 0xFF800000, 0x7FC12345, 0xFFC12345]
    for tag, count in [('C', 512), ('K', 512), ('D', 512), ('A', 512), ('S', 256), ('F', 256), ('P', 4096), ('T', 256)]:
        for i in range(count):
            v = [rng.randrange(2) for _ in range(N)]
            v[2] = rng.choice([8, 9, 10, 11, 18, -1, 0, 0x7FFFFFFF, -0x80000000])
            v[3] = rng.choice([-0x80000000, -1, 0, 1000, 0x7FFFFFFF])
            v[4] = rng.choice([0, 1, 2, 3, 0x80, 0xFE, 0xFF])
            v[7] = rng.choice([0xBF, 0x69, 0x6A, -1, 0, 0x12345678])
            v[10] = rng.choice([0, 1, 2, 7, 0x80000000, 0xFFFFFFFF])
            v[11] = rng.randrange(3)
            v[13] = rng.randrange(8)
            v[14:17] = [rng.choice(times) for _ in range(3)]
            v[17] = rng.choice([0, 1, 511, 512, 513, 1023, 1024, 1536, 1537, 0xFFFFFFFF])
            v[18] = rng.choice([-128, -1, 0, 1, 3, 24, 25, 29, 30, 38, 39, 127])
            v[20:22] = [rng.choice([-32768, -1, 0, 1, 32767]) for _ in range(2)]
            v[24] = rng.randrange(16)
            v[25] = rng.choice([-0x80000000, -1, 0, 1, 2, 3, 0x7FFFFFFF])
            v[26] = rng.choice([0, 1, 0x7FFFFFFF, 0xFFFFFFFF])
            v[27:33] = [rng.choice([bits(-1.), 0x80000000, 0, bits(3.25), 0x7FC12345, rng.getrandbits(32)]) for _ in range(6)]
            if tag == 'P':
                # Most cases exercise the animation/speech/event paths, with dedicated early returns.
                v[0] = int(i % 17 != 0)
                v[9] = int(i % 13 != 0)
                v[6] = int(i % 5 == 0)
                v[5] = int(i % 4 == 0)
            if tag == 'T':
                v[0], v[5], v[6], v[8], v[9], v[13], v[24] = 1, 0, 0, 0, 1, 0, 0
            yield tag, v


def main():
    args = oracle_arguments(__doc__, seed=336)
    o = Oracle(args.exe)
    with Fixture(args.fixture) as f:
        f.comment('Synthetic task, animation, vehicle and ped states; x87 PC=24; no game assets.')
        for tag, v in cases(args.seed):
            f.emit(tag, *v, *o.run_case(tag, v))


if __name__ == '__main__': main()
