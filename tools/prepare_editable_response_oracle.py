"""Nine CEventEditableResponse targets, real Danger clones, real queues and group decisions.
Only allocation, references, derived virtual policy, delivery, IK and CRT RNG are serviced.
All inputs are synthetic. Fixture records ordered calls, state and ownership.
"""
import math
import random
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP
from exe_oracle import ExeOracle, Fixture, bits, from_bits, oracle_arguments, s32

EVENT = ExeOracle.DATA
PEDS, INTELS = EVENT+0x1000, EVENT+0x10000
VEHICLE, OBJECT = EVENT+0x20000, EVENT+0x22000
POOL, POOL_INFO, BITMAP = EVENT+0x30000, EVENT+0x38000, EVENT+0x39000
VTABLE, POLICY, MAKERS = EVENT+0x40000, EVENT+0x41000, EVENT+0x50000
GROUP, FRIENDS, GROUP_QUEUE = 0xC09920, 0xA9AFB8, 0xA9B018
FUNCTIONS = [0x4AC450, 0x420ED0, 0x4AC490, 0x4AC4A0, 0x4AC5A0,
             0x4B2B00, 0x4B7DF0, 0x4B57A0, 0x420EF0]


def ped(i):
    return PEDS+(i-1)*0x800 if i else 0


def intel(i):
    return INTELS+(i-1)*0x400


def entity(i):
    return ped(i) if i <= 10 else VEHICLE if i == 11 else OBJECT


def entity_id(p):
    if not p:
        return 0
    if p == VEHICLE:
        return 11
    if p == OBJECT:
        return 12
    assert PEDS <= p < PEDS+10*0x800, hex(p)
    return (p-PEDS)//0x800+1


def state(o, p):
    return [o.read(p+4, '<i')[0], o.read(p+8, '<B')[0], o.read(p+12, '<B')[0],
            *o.read(p+14, '<hh')]


class World:
    def __init__(self, exe):
        self.o = o = ExeOracle(exe)
        o.service(0x4B5570, self.allocate)
        o.service(0x571B70, self.register, pop=4)
        o.service(0x571A00, lambda o, a: 0, pop=4)
        o.service(POLICY, self.policy, pop=4)
        o.service(0x4AB420, self.deliver, pop=8)
        o.service(0x618970, self.look, pop=44)
        o.service(0x821B1E, self.rand)
        # Observation hooks leave the executable bodies intact.
        for address, callback in [(0x4B26A0, self.destroy), (0x4AC1E0, self.friend),
                                  (0x4B7CD0, self.group), (0x606F80, self.decision),
                                  (0x5F69A0, self.leader), (0x5F69B0, self.member), (0x4ABAC0, self.source)]:
            o.uc.hook_add(UC_HOOK_CODE, callback, begin=address, end=address)

    def arg(self, n):
        return self.o.read(self.o.uc.reg_read(UC_X86_REG_ESP)+4+4*n, '<I')[0]

    def mutate(self):
        o = self.o
        o.write(intel(1)+0x134, '<I', 0)
        o.write(ped(1)+0x4E0, '<I', 0)
        o.write(ped(1)+0x598, '<i', 6)
        o.write(ped(1)+4, '<fff', 100., 100., 100.)

    def allocate(self, o, arg):
        p = POOL+self.allocated*68
        self.allocated += 1
        if self.flags & 2:
            o.write(EVENT+14, '<hh', -123, 456)
            o.write(EVENT+12, '<B', 7)
        return p

    def register(self, o, arg):
        if self.flags & 4 and FRIENDS <= arg(0) < GROUP_QUEUE+128:
            self.mutate()

    def policy(self, o, arg):
        self.trace.extend([1, entity_id(arg(0))])
        if self.flags & 16:
            o.write(EVENT+12, '<B', 0)
        return self.flags & 1

    def deliver(self, o, arg):
        target = (o.uc.reg_read(UC_X86_REG_ECX)-INTELS-0x68)//0x400+1
        self.trace.extend([2, target, *state(o, arg(0)), arg(1)])
        if self.flags & 8:
            o.write(VEHICLE+0x488, '<B', 2)
            o.write(VEHICLE+0x468, '<I', ped(10))
            o.write(ped(1)+0x58C, '<I', VEHICLE+0x1000)
        return 0

    def destroy(self, uc, address, size, user):
        index = (uc.reg_read(UC_X86_REG_ECX)-POOL)//68
        self.freed.add(index)
        self.trace.extend([3, index])

    def friend(self, uc, address, size, user):
        self.trace.extend([4, entity_id(self.arg(0)), *state(self.o, self.arg(1))])

    def group(self, uc, address, size, user):
        assert self.arg(1) == GROUP
        self.trace.extend([5, entity_id(self.arg(0)), 1, *state(self.o, self.arg(2))])

    def look(self, o, arg):
        reason = bytes(o.uc.mem_read(arg(0), 23)).split(b'\0')[0]
        assert reason == b'CEventEditableResponse'
        self.trace.extend([6, entity_id(arg(1)), entity_id(arg(2)), s32(arg(3)),
                           s32(arg(4)), arg(5), arg(6), arg(7), arg(8), arg(9), arg(10)])

    def decision(self, uc, address, size, user):
        assert self.arg(0) == GROUP
        self.trace.extend([7, *[self.arg(i) & 255 if i == 3 else s32(self.arg(i)) for i in range(1, 8)]])

    def leader(self, uc, address, size, user):
        self.trace.extend([8])

    def member(self, uc, address, size, user):
        self.trace.extend([9, self.arg(0)])

    def source(self, uc, address, size, user):
        self.trace.extend([10, entity_id(self.arg(1))])

    def rand(self, o, arg):
        self.random = (self.random*214013+2531011) & 0xFFFFFFFF
        return (self.random >> 16) & 32767

    def run(self, inputs):
        o, it = self.o, iter(inputs)
        mode, self.flags, profile, wanted, self.random, source, leader, active = [next(it) for _ in range(8)]
        self.allocated, self.trace, self.freed = 0, [], set()
        o.zero(EVENT, ExeOracle.DATA_SIZE)
        o.zero(FRIENDS, 224)
        o.zero(0xC098E0, 8)
        o.zero(GROUP, 8*0x2D4)
        event = [next(it) for _ in range(5)]
        o.write(EVENT+4, '<i', event[0])
        o.write(EVENT+8, '<B', event[1])
        o.write(EVENT+12, '<B', event[2])
        o.write(EVENT+14, '<hh', event[3], event[4])
        o.write(EVENT+20, '<II', entity(source) if source else 0, bits(17.25))
        o.uc.mem_write(VTABLE, bytes(o.uc.mem_read(0x85B848, 0x44)))
        o.write(VTABLE+0x34, '<I', POLICY)
        o.write(EVENT, '<I', VTABLE)
        o.write(0xB744AC, '<I', POOL_INFO)
        o.write(POOL_INFO, '<IIII', POOL, BITMAP, 64, 64)
        o.write(0xC0B030, '<I', MAKERS)
        o.write(MAKERS+0xC034+75*4, '<I', 0)
        for i in range(1, 11):
            typ, x, y, z, respect, in_vehicle, max_inform, distance = [next(it) for _ in range(8)]
            p = ped(i)
            o.write(p+0x36, '<B', 3)
            o.write(p+0x598, '<i', typ)
            o.write(p+4, '<III', x, y, z)
            o.write(p+0x4E0, '<I', respect)
            o.write(p+0x4F0, '<I', (~respect & 0xFFFFFFFF) if self.flags & 32 else 0)
            o.write(intel(i), '<I', p)
            o.write(p+0x46C, '<I', 0x100 if in_vehicle else 0)
            o.write(p+0x58C, '<I', VEHICLE)
            o.write(p+0x47C, '<I', intel(i))
            o.write(intel(i)+0xC4, '<iI', max_inform, distance)
        o.write(VEHICLE+0x36, '<B', 2)
        o.write(OBJECT+0x36, '<B', 4)
        o.write(VEHICLE+0x460, '<I', ped(next(it)))
        o.write(VEHICLE+0x488, '<B', next(it))
        for i in range(8):
            o.write(VEHICLE+0x464+i*4, '<I', ped(next(it)))
        for i in range(16):
            o.write(intel(1)+0x130+i*4, '<I', ped(next(it)))
        for i in range(7):
            o.write(GROUP+12+i*4, '<I', ped(next(it)))
        o.write(GROUP+40, '<I', ped(leader))
        o.write(0xC098E0, '<B', active)
        for i in range(6):
            task, *tail = [next(it) for _ in range(7)]
            o.write(MAKERS+4+i*4, '<i', task)
            o.write(MAKERS+4+24+i*4, '<BBBB', *tail[:4])
            o.write(MAKERS+4+48+i*2, '<BB', *tail[4:])
        assert list(it) == []
        o.write(0xB7CD98, '<I', ped(10))
        o.write(ped(10)+0x480, '<I', EVENT+0x48000)
        o.write(EVENT+0x48000, '<I', EVENT+0x49000)
        o.write(EVENT+0x4902C, '<i', wanted)
        for base, stride in [(FRIENDS, 12), (GROUP_QUEUE, 16)]:
            for i in range(8):
                target = 10 if profile == 1 else 1 if profile == 2 and i == 0 else 0
                if target:
                    o.write(base+i*stride, '<I', ped(target))
                    if stride == 16:
                        o.write(base+i*stride+4, '<I', GROUP)
                    o.write(base+i*stride+stride-8, '<I', EVENT)
        args = [ped(1)] if mode in [3, 4, 5, 6] else [GROUP] if mode == 7 else []
        result = o.call(FUNCTIONS[mode], *args, this=EVENT)
        result = 0 if mode in [0, 1, 7] else result & 255
        output = [result, *state(o, EVENT), len(self.trace), *self.trace, self.allocated]
        for i in range(self.allocated):
            p = POOL+i*68
            native_free = bool(o.read(BITMAP+i, '<B')[0] & 128)
            assert native_free == (i in self.freed)
            output.extend([*state(o, p), entity_id(o.read(p+20, '<I')[0]),
                           o.read(p+24, '<I')[0], int(native_free)])
        for base, stride in [(FRIENDS, 12), (GROUP_QUEUE, 16)]:
            for i in range(8):
                target, = o.read(base+i*stride, '<I')
                p, = o.read(base+i*stride+stride-8, '<I')
                output.extend([entity_id(target), -1 if p == EVENT else (p-POOL)//68 if p else -2])
        output.append(self.random)
        return output


def cases(seed):
    r = random.Random(seed)
    types = [0, 1, 4, 5, 6, 6, -1, 31, 32, 33]
    for n in range(2304):
        mode = n % 9
        source = r.randrange(13)
        task = 200 if mode == 7 and n % 4 else r.choice([200, -1, -32768, 32767, 413])
        header = [mode, r.randrange(64), r.randrange(3), r.randrange(3), r.getrandbits(32),
                  source, r.randrange(11), r.randrange(2)]
        event = [r.randint(-1000, 1000), r.randrange(256), r.choice([0, 1, 2, 255]), task,
                 r.choice([-1, 0, 300, -32768, 32767])]
        peds = []
        for i in range(10):
            peds.extend([r.choice(types), *[bits(r.choice([0., 1., -1., 3., 4., 5., 1e-20, 1e20])) for _ in range(3)],
                         r.choice([0, 0xFFFFFFFF, 3, 64, r.getrandbits(32)]), r.randrange(2),
                         r.choice([-1, 0, 1, 2, 8, 16, 20]), bits(r.choice([0., 1., 5., -5., 10., 1e20]))])
        occupants = [r.randrange(11), r.randrange(9), *[r.randrange(11) for _ in range(8)]]
        nearby = [r.randrange(11) for _ in range(16)]
        members = [r.choice([0, 0, r.randrange(1, 11)]) for _ in range(7)]
        decisions = []
        for _ in range(6):
            decisions.extend([r.choice([-1, 200, 413, 1200, 1700, 300, 65736, 65535, 32768]),
                              *[r.choice([0, 1, 50, 255]) for _ in range(4)], r.randrange(2), r.randrange(2)])
        yield header+event+peds+occupants+nearby+members+decisions

    # Directed social cases isolate exact radii and operation order, independently of
    # the broad cases' sparse nearby lists, masks and coordinates.
    base = header+event+peds+occupants+nearby+members+decisions
    for n in range(768):
        c = base.copy()
        c[:13] = [5, n % 64, (n//64) % 3, n % 3, n+1, 0, 0, 1, 99, 255, 1, 413, 300]
        for i in range(10):
            c[13+i*8:21+i*8] = [4, 0, 0, 0, 0xFFFFFFFF, 0, 1, bits(5.)]
        c[103:119] = [2]+[0]*15
        if n < 128:
            x, y, z, distance = [
                (3., 4., 0., 5.), (3., 4., 0., from_bits(bits(5.)+1)),
                (3., 4., 0., from_bits(bits(5.)-1)), (1e20, 0., 0., 1.1e20),
                (1e-30, 0., 0., 1.1e-30), (0., 0., 0., 0.),
                (math.inf, 0., 0., math.inf), (math.nan, 0., 0., 5.)][n % 8]
        else:
            x, y, z = [from_bits(bits(r.uniform(-1000., 1000.))) for _ in range(3)]
            distance = from_bits(bits(math.sqrt(x*x+y*y+z*z)))
        c[22:25] = [bits(x), bits(y), bits(z)]
        c[20] = bits(distance)
        yield c
    # Non-player leader, player member, empty group, and player-leader fallback.
    for n in range(128):
        c = base.copy()
        c[:13] = [7, 0, 0, 0, n+1, 0, 1, 1, 77, 3, 1, 200, -32768]
        c[13] = 0 if n & 1 else 4
        c[21] = 1  # A player follower is a valid first representative.
        c[18] = 1
        c[26] = 0
        c[119:126] = [2 if n & 2 else 0]+[0]*6
        if n & 4:
            c[6] = 0
        c[126:168] = [-1, 0, 0, 0, 0, 0, 0]*6
        c[126:133] = [200 if n & 8 else 65736, 100, 100, 100, 100, 1, 0]
        c[133:140] = [65535 if n & 16 else 413, 100, 100, 100, 100, 0, 1]
        if n & 32:
            c[11] = 413  # No virtual or metadata calls after an existing response.
        yield c


def main():
    args = oracle_arguments(__doc__, seed=224)
    world = World(args.exe)
    with Fixture(args.fixture) as fixture:
        for inputs in cases(args.seed):
            fixture.emit('C', *inputs, *world.run(inputs))


if __name__ == '__main__':
    main()
