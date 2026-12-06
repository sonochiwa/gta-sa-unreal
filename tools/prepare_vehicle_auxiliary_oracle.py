"""Run all fourteen #148 vehicle functions on synthetic car/fire/RW hierarchy state.

Targets 6D2330, 6D2450, 6D2460, 6D24F0, 6D2570, 6D2600, 6D2690, 6D26D0,
6D2950, 6D2960, 6D29E0, 6D3000, 6D3020, 6D3040 (patched load 403844).
Real callees include CFire::Extinguish, damage-manager accessors, FindPlayerPed,
CGarages::TriggerMessage (156CC60), GetAtomicId and RW object/child/material walkers.
Only FX destruction and host entity-reference registry operations are services.
No gameplay stubs. The protection push ss/pop ss pair at CB73F2 is skipped (TF=0),
as ONBOARDING permits; the rest of the message/protection code executes. x87 PC=24.
Fixtures stay in ignored build/.

L flags/count/state -> flags/count. F operation/count/seats/flags/bits -> state.
H height bits/model -> result bits. E car/fire state -> resulting state/FX trace.
B bomb/driver/player/message state -> resulting state/reference and lookup trace.
V frame hierarchy/atomic metadata -> visibility flags and callback identity.
M materials/geometry/alpha -> colors/flags/callback identity.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments, s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX

CAR, FIRE, TARGET, PED0, PED1, FX = (0x2000000 + 0x2000 * i for i in range(6))
FRAME, ATOMIC, GEOMETRY, MATERIAL, MATERIALS = 0x2020000, 0x2030000, 0x2040000, 0x2050000, 0x2060000


class VehicleOracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.trace, self.mask, self.mode = [], 0, ''
        self.service(0x4AA3F0, self.kill_fx)
        self.service(0x571A00, lambda o, a: 0, pop=4)
        self.service(0x571B70, self.register, pop=4)
        self.uc.hook_add(UC_HOOK_CODE, self.observe, begin=0x56E210, end=0x56E210)
        self.write(0x8D608C, '<I', 0x40)  # synthetic registered atomic plugin offset
        self.skip(0xCB73F2, 2)

    @staticmethod
    def ped(address):
        return {0: -1, PED0: 11, PED1: 12}[address]

    @staticmethod
    def ped_ptr(handle):
        return {-1: 0, 11: PED0, 12: PED1}[handle]

    def kill_fx(self, o, arg):
        self.trace += [1, self.read(FIRE, '<B')[0], self.read(FIRE + 0x18, '<I')[0],
                       int(self.read(FIRE + 0x24, '<I')[0] != 0)]
        return 0

    def register(self, o, arg):
        assert arg(0) == CAR + 0x4E0
        self.trace += [2, self.ped(self.uc.reg_read(UC_X86_REG_ECX)),
                       self.read(CAR + 0x42C, '<I')[0], self.read(CAR + 0x4A8, '<B')[0],
                       self.read(CAR + 0x4DE, '<H')[0]]
        if self.mask & 1:
            self.write(CAR + 0x4E0, '<I', 0)
            flags = self.read(CAR + 0x42C, '<I')[0]
            self.write(CAR + 0x42C, '<I', flags ^ 0x80000000)
        return 0

    def observe(self, uc, address, size, data):
        if self.mode != 'B':
            return
        self.trace += [3, self.read(CAR + 0x4A8, '<B')[0], self.read(CAR + 0x4DE, '<H')[0],
                       self.ped(self.read(CAR + 0x4E0, '<I')[0])]
        if self.mask & 2:
            self.write(CAR + 0x4A8, '<B', self.read(CAR + 0x4A8, '<B')[0] ^ 128)
            self.write(0xB7CB84, '<I', (self.read(0xB7CB84, '<I')[0] + 17) & 0xFFFFFFFF)

    def extinguish(self, v):
        status, vehicle_type, health, engine, burn, has_fire, flags, time, fx, target, slot = v
        self.trace, self.mode = [], 'E'
        self.write(CAR + 0x36, '<B', (status << 3) | 2)
        self.write(CAR + 0x590, '<i', vehicle_type)
        self.write(CAR + 0x4C0, '<I', health)
        self.write(CAR + 0x5A4, '<B', engine)
        self.write(CAR + 0x8E4, '<I', burn)
        self.write(CAR + 0x490, '<I', FIRE if has_fire else 0)
        self.write(FIRE, '<B', flags)
        self.write(FIRE + 0x18, '<I', time)
        self.write(FIRE + 0x24, '<I', FX if fx else 0)
        self.write(FIRE + 0x10, '<I', 0 if target == 0 else CAR if target == 5 else TARGET)
        target_type = 2 if target == 5 else target
        self.write(TARGET + 0x36, '<B', target_type)
        offset = 0x730 if target == 3 else 0x164 if target == 4 else 0x490
        self.write(TARGET + offset, '<I', FIRE)
        self.call(0x6D2460, this=CAR)
        linked = self.read(FIRE + 0x10, '<I')[0]
        return [self.read(CAR + 0x4C0, '<I')[0], slot if self.read(CAR + 0x490, '<I')[0] else -1,
                self.read(CAR + 0x5A4, '<B')[0], self.read(CAR + 0x8E4, '<I')[0],
                self.read(FIRE, '<B')[0], self.read(FIRE + 0x18, '<I')[0],
                int(self.read(FIRE + 0x24, '<I')[0] != 0),
                -1 if linked == 0 else 22 if linked == CAR else 21,
                slot if self.read(TARGET + offset, '<I')[0] else -1, len(self.trace), *self.trace]

    def bomb(self, v):
        (op, flags, fuse, who, owner, driver, lower, focus, player, now, key,
         start, end, a, b, self.mask) = v
        self.trace, self.mode = [], 'B'
        self.write(CAR + 0x4A8, '<B', flags)
        self.write(CAR + 0x4DE, '<H', fuse)
        self.write(CAR + 0x4E0, '<I', self.ped_ptr(who))
        self.write(CAR + 0x4CC, '<I', self.ped_ptr(owner))
        self.write(CAR + 0x460, '<I', PED0 if driver else 0)
        self.write(CAR + 0x42C, '<I', lower)
        self.write(0xB7CD74, '<B', focus)
        for i, pointer in enumerate((PED0, PED1)):
            self.write(0xB7CD98 + i * 0x190, '<I', pointer if player else 0)
        self.write(0xB7CB84, '<I', now)
        self.uc.mem_write(0x96C014, (b'', b'GA_12', b'OTHER')[key].ljust(8, b'\0'))
        self.write(0x96C020, '<I', start)
        self.write(0x96C01C, '<I', end)
        self.write(0x96C010, '<i', a)
        self.write(0x96C00C, '<i', b)
        if op in (0, 2):
            self.call(0x6D24F0, this=CAR)
        if op in (1, 2):
            self.call(0x6D2570, this=CAR)
        return [self.read(CAR + 0x4A8, '<B')[0], self.read(CAR + 0x4DE, '<H')[0],
                self.ped(self.read(CAR + 0x4E0, '<I')[0]), self.read(CAR + 0x42C, '<I')[0],
                self.read(0xB7CB84, '<I')[0], *self.read(0x96C014, '<8B'),
                self.read(0x96C020, '<I')[0], self.read(0x96C01C, '<I')[0],
                self.read(0x96C010, '<i')[0], self.read(0x96C00C, '<i')[0], len(self.trace), *self.trace]

    def visibility(self, v):
        selection, frames, atomics = v[:3]
        parents = v[3:3 + frames]
        children = [[] for _ in range(frames)]
        objects = [[] for _ in range(frames)]
        for i in range(1, frames):
            children[parents[i]].append(i)
        for i in range(atomics):
            parent, identifier, flags = v[3 + frames + 3 * i:6 + frames + 3 * i]
            objects[parent].append(i)
            ptr = ATOMIC + i * 0x100
            self.write(ptr + 2, '<B', flags)
            self.write(ptr + 0x42, '<H', identifier)
        for i in range(frames):
            frame = FRAME + i * 0x100
            self.write(frame + 0x98, '<I', FRAME + children[i][0] * 0x100 if children[i] else 0)
            for n, child in enumerate(children[i]):
                self.write(FRAME + child * 0x100 + 0x9C, '<I', FRAME + children[i][n + 1] * 0x100 if n + 1 < len(children[i]) else 0)
            head = frame + 0x90
            nodes = [ATOMIC + index * 0x100 + 8 for index in objects[i]]
            ring = [head, *nodes]
            for j, node in enumerate(ring):
                self.write(node, '<2I', ring[(j + 1) % len(ring)], ring[(j - 1) % len(ring)])
        root = self.call(0x6D26D0, FRAME, selection)
        atomic = self.call(0x6D2690, ATOMIC, selection) if atomics else 0
        return [int(root == FRAME), int(atomic == ATOMIC) if atomics else 0,
                *(self.read(ATOMIC + i * 0x100 + 2, '<B')[0] for i in range(atomics)),
                *(self.read(ATOMIC + i * 0x100 + 0x42, '<H')[0] for i in range(atomics))]

    def materials(self, v):
        op, alpha, flags, unique, count = v[:5]
        colors = v[5:5 + unique * 4]
        indices = v[5 + unique * 4:]
        for i in range(unique):
            self.write(MATERIAL + i * 32 + 4, '<4B', *colors[i * 4:i * 4 + 4])
        self.write(ATOMIC + 0x18, '<I', GEOMETRY)
        self.write(GEOMETRY + 8, '<I', flags)
        self.write(GEOMETRY + 0x20, '<2I', MATERIALS, count)
        for i, index in enumerate(indices):
            self.write(MATERIALS + i * 4, '<I', MATERIAL + index * 32)
        result = self.call(0x6D2950, MATERIAL, alpha) if op == 0 else self.call(0x6D2960, ATOMIC, alpha)
        return [int(result == MATERIAL) if op == 0 else 0, self.read(GEOMETRY + 8, '<I')[0],
                *(x for i in range(unique) for x in self.read(MATERIAL + i * 32 + 4, '<4B'))]


def main():
    args = oracle_arguments(__doc__, seed=148)
    o, rng = VehicleOracle(args.exe), random.Random(args.seed)
    with Fixture(args.fixture) as f:
        for i in range(1024):
            values = [rng.getrandbits(32), rng.choice((0, 1, -1, -2147483648, 2147483647)),
                      rng.choice((0, 1, 2, 255, 256, 257, 0x80000000, 0xFFFFFFFF))]
            o.write(CAR + 0x428, '<I', values[0]); o.write(0x969098, '<i', values[1])
            o.call(0x6D2330, values[2], this=CAR)
            f.emit('L', *values, o.read(CAR + 0x428, '<I')[0], o.read(0x969098, '<i')[0])
        for i in range(1536):
            op, count, seats, incoming, outgoing = i % 4, rng.randrange(256), i % 256, rng.randrange(256), rng.randrange(256)
            value = rng.getrandbits(32)
            o.write(CAR + 0x484, '<B', count)
            o.write(CAR + 0x486, '<2B', incoming, outgoing)
            o.write(CAR + 0x464, '<8I', *(1 if seats & (1 << j) else 0 for j in range(8)))
            o.call(0x6D29E0, this=CAR)
            for address in ((0x6D3000,), (0x6D3020,), (0x6D3040,), (0x6D3000, 0x6D3020, 0x6D3040))[op]:
                o.call(address, value, this=CAR)
            f.emit('F', op, count, seats, incoming, outgoing, value, o.read(CAR + 0x484, '<B')[0],
                   *o.read(CAR + 0x486, '<2B'), o.call(0x6D2450, this=CAR) & 255)
        heights = [0, 0x80000000, 0x7F800000, 0xFF800000, 0x7FC12345, 0xFFC54321]
        # Above 2**27, subtracting 1000 can round before adding 500. Include both
        # significand parities: samples below that binade miss an algebraic rewrite.
        for h in (500., 800., 950., 1500., 16777216., 100000000.,
                  134219776., 134219792., 268437504., 536872960.):
            heights += [bits(h) - 1, bits(h), bits(h) + 1]
        heights += [bits(rng.uniform(-10000., 100000000.)) for _ in range(512)]
        for height in heights:
            for model in (-1, 0, 1, 2, 3, 0x10001):
                f.emit('H', height, model, o.call_float(0x6D2600, height, model))
        for i in range(1024):
            values = [rng.choice((0, 4, 5, 31)), rng.choice((0, 1, 5, 9)),
                      rng.choice((bits(-1.), bits(0.), bits(299.), bits(300.), bits(1000.), 0x7FC12345)),
                      rng.choice((0, 224, 225, 250, 255)), rng.getrandbits(32), rng.randrange(2),
                      rng.randrange(256), rng.getrandbits(32), rng.randrange(2), rng.choice((0, 2, 3, 4, 5)), i % 60]
            f.emit('E', *values, *o.extinguish(values))
        for i in range(1536):
            now = rng.choice((0, 1, 500, 501, 1000, 0xFFFFFFFF, rng.getrandbits(32)))
            start = (now - rng.choice((0, 499, 500, 501, 1000))) & 0xFFFFFFFF
            end = (start + rng.choice((0, 1000, 3000))) & 0xFFFFFFFF
            values = [i % 3, i % 256, rng.randrange(65536), rng.choice((-1, 11, 12)),
                      rng.choice((-1, 11, 12)), rng.randrange(2), rng.getrandbits(32), (i // 256) % 2, rng.randrange(2),
                      now, rng.randrange(3), start, end, s32(rng.getrandbits(32)), s32(rng.getrandbits(32)), rng.randrange(4)]
            f.emit('B', *values, *o.bomb(values))
        for i in range(512):
            frames, atomics = rng.randrange(1, 8), rng.randrange(17)
            values = [rng.choice((-1, 0, 1, 2, 3, 4, 0x10001)), frames, atomics,
                      -1, *(rng.randrange(j) for j in range(1, frames))]
            for _ in range(atomics):
                values += [rng.randrange(frames), rng.randrange(65536), rng.randrange(256)]
            f.emit('V', *values, *o.visibility(values))
        for i in range(512):
            op, unique, count = i % 2, rng.randrange(1, 9), rng.randrange(9)
            values = [op, rng.choice((-2147483648, -1, 0, 1, 255, 256, 257, 2147483647)),
                      rng.getrandbits(32), unique, count,
                      *(rng.randrange(256) for _ in range(unique * 4)), *(rng.randrange(unique) for _ in range(count))]
            f.emit('M', *values, *o.materials(values))


if __name__ == '__main__':
    main()
