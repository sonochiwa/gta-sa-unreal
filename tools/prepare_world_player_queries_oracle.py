"""Execute World/player queries and dynamic-dummy repositioning on synthetic state.

All #158 entries execute in the reviewed 1.0 US EXE, PC=24. Player queries have no
substituted callees: map coordinates run EntryExit 43F150/1566880 and 43EA00.
P records contain snapshots and native results, including vector reference identities.
Generated fixtures remain in build/. No executable tables or game assets are copied.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, from_bits, oracle_arguments
import math
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP

PLAYER = 0xB7CD98
CAMERA = 0xB6F028
ENTITIES = [0x2000000 + i * 0x1000 for i in range(6)] + [CAMERA]
MATRICES = [0x2000800 + i * 0x1000 for i in range(7)]
ENTRIES = [0x2010000 + i * 0x100 for i in range(4)]
OUT = 0x2011000
INDICES = (-2147483648, -2, -1, 0, 1)
POOL, POOL_FLAGS, POOL_OBJECTS = 0x2022000, 0x2021000, 0x2020000
MODEL, COL, COL_DATA, SPHERES, BOXES = 0x2030000, 0x2030100, 0x2030200, 0x2030300, 0x2030600
OBJECT, MATRIX, RW_OBJECT, RW_FRAME = 0x2040000, 0x2041000, 0x2042000, 0x2043000
# Runtime model-index variables named in matching World.cpp, not copied model-index values.
SIMPLE_MODELS = (0x8CD548, 0x8CD560, 0x8CD564, 0x8CD568, 0x8CD56C, 0x8CD570,
                 0x8CD574, 0x8CD578, 0x8CD57C, 0x8CD580, 0x8CD584, 0x8CD588,
                 0x8CD58C, 0x8CD590, 0x8CD594, 0x8CD5FC, 0x8CD60C, 0x8CD54C,
                 0x8CD620, 0x8CD628, 0x8CD618)
LAMP_MODELS = (0x8CD518, 0x8CD51C, 0x8CD520, 0x8CD4FC, 0x8CD500, 0x8CD504,
               0x8CD508, 0x8CD50C, 0x8CD510, 0x8CD614, 0x8CD528, 0x8CD52C)


class WorldOracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.mode, self.trace, self.pool_visits, self.mutate = '', [], [], False
        self.uc.hook_add(UC_HOOK_CODE, self.observe, begin=0x569850, end=0x569850)
        self.uc.hook_add(UC_HOOK_CODE, self.observe, begin=0x5674E0, end=0x5674E0)
        self.service(0x59AD70, lambda o, a: self.render(2), pop=4)
        self.service(0x532B00, lambda o, a: self.render(3))

    def observe(self, uc, address, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        if address == 0x569850 and self.mode == 'D':
            entity = self.read(sp + 4, '<I')[0]
            handle = (entity - POOL_OBJECTS) // 0x38 + 1
            self.pool_visits.append(handle)
            if self.mutate and handle > 1:
                flag = self.read(POOL_FLAGS + handle - 2, '<B')[0]
                self.write(POOL_FLAGS + handle - 2, '<B', flag ^ 128)
        if address == 0x5674E0 and self.mode == 'O':
            position = self.read(sp + 4, '<I')[0]
            self.trace += [1, *self.read(position, '<3I')]

    def render(self, kind):
        self.trace += [kind, self.read(MATRIX + 0x38, '<I')[0]]
        return 0

    def model(self):
        for address in (*SIMPLE_MODELS, *LAMP_MODELS, 0x8CD608):
            self.write(address, '<H', 0xFFFF)
        self.zero(MODEL, 0x800)
        self.write(0xA9B0C8 + 2500 * 4, '<I', MODEL)
        self.write(MODEL + 0x14, '<I', COL)

    def pool(self, values):
        count, self.mutate, null_base = values[:3]
        self.mode, self.pool_visits = 'D', []
        self.model()
        self.write(0xB744A0, '<I', POOL)
        self.write(POOL, '<3I', 0 if null_base else POOL_OBJECTS, POOL_FLAGS, count)
        for i, flag in enumerate(values[3:]):
            self.write(POOL_FLAGS + i, '<B', flag)
            self.write(POOL_OBJECTS + i * 0x38 + 0x22, '<h', 2500)
        self.call(0x56B9C0)
        return [len(self.pool_visits), *self.pool_visits,
                *self.read(POOL_FLAGS, '<' + 'B' * count)]

    def reposition(self, values):
        kind, rw, col_data, minimum, maximum = values[:5]
        self.mode, self.trace = 'O', []
        self.model()
        if kind & 1:
            self.write(SIMPLE_MODELS[values[-3]], '<H', 2500)
        self.write(MODEL + 0x12, '<H', values[-1])
        if kind & 4:
            self.write(LAMP_MODELS[values[-2]], '<H', 2500)
        if kind & 8:
            self.write(0x8CD608, '<H', 2500)
        self.write(COL + 8, '<I', minimum)
        self.write(COL + 0x14, '<I', maximum)
        self.write(COL + 0x2C, '<I', COL_DATA if col_data else 0)
        self.write(OBJECT + 0x14, '<I', MATRIX)
        self.write(OBJECT + 0x18, '<I', RW_OBJECT if rw else 0)
        self.write(OBJECT + 0x22, '<h', 2500)
        self.write(RW_OBJECT + 4, '<I', RW_FRAME)
        for row in range(4):
            self.write(MATRIX + row * 16, '<3I', *values[5 + row * 3:8 + row * 3])
        nboxes = values[17]
        cursor = 18
        self.write(COL_DATA + 2, '<H', nboxes)
        self.write(COL_DATA + 0xC, '<I', BOXES)
        for i in range(nboxes):
            self.write(BOXES + i * 28, '<6I', *values[cursor:cursor + 6])
            cursor += 6
        nspheres = values[cursor]
        cursor += 1
        self.write(COL_DATA, '<H', nspheres)
        self.write(COL_DATA + 8, '<I', SPHERES)
        for i in range(nspheres):
            self.write(SPHERES + i * 20, '<3I', *values[cursor:cursor + 3])
            cursor += 3
        # Empty CWorld sector lists: ProcessVerticalLine and its sector traversal run unmodified.
        self.zero(0xB7D0B8, 120 * 120 * 8)
        self.zero(0xB992B8, 16 * 16 * 12)
        self.write(0xB7CD68, '<I', 0)
        if values[-5]:
            self.floor(from_bits(values[-4]))
        self.call(0x569850, OBJECT)
        matrix = [value for row in range(4) for value in self.read(MATRIX + row * 16, '<3I')]
        return [*matrix, len(self.trace), *self.trace]

    def floor(self, top):
        # A synthetic building with one collision box, inserted directly into sector lists.
        # This is the same native CColModel/CCollisionData layout as world_lines' oracle.
        body, info, col, data, box, node, matrix = (0x2050000 + i * 0x100 for i in range(7))
        self.zero(body, 0x800)
        self.write(0xA9B0C8 + 2501 * 4, '<I', info)
        self.write(info + 0x14, '<I', col)
        self.write(col, '<6f4f', -100., -100., top - 1., 100., 100., top, 0., 0., top - .5, 150.)
        self.write(col + 0x28, '<B', 2)
        self.write(col + 0x2C, '<I', data)
        self.write(data, '<3hBB6I', 0, 1, 0, 0, 0, 0, box, 0, 0, 0, 0)
        self.write(box, '<6f4B', -100., -100., top - 1., 100., 100., top, 0, 0, 0, 0)
        self.write(body + 0x14, '<I', matrix)
        self.write(body + 0x1C, '<I', 1)
        self.write(body + 0x22, '<h', 2501)
        self.write(body + 0x36, '<B', 1)
        self.write(matrix, '<16f', 1., 0., 0., 0., 0., 1., 0., 0., 0., 0., 1., 0., 0., 0., 0., 0.)
        self.write(node, '<2I', body, 0)
        self.uc.mem_write(0xB7D0B8, (node.to_bytes(4, 'little') + bytes(4)) * (120 * 120))

    def handle(self, address):
        return 0 if address == 0 else ENTITIES.index(address) + 1

    def vector(self, address):
        reference = 0
        for i, (entity, matrix) in enumerate(zip(ENTITIES, MATRICES), 1):
            if address == entity + 4:
                reference = i * 10 + 1
            elif address == matrix + 0x30:
                reference = i * 10 + 2
            elif address == entity + 0x44:
                reference = i * 10 + 3
        return [reference, *self.read(address, '<3I')]

    def scene(self, values):
        focus, generated = values[:2]
        slots = [values[2 + i * 5:7 + i * 5] for i in range(2)]
        self.write(0xB7CD74, '<B', focus)
        self.write(0x9690C1, '<B', generated)
        self.write(0xB9B970, '<3I', 0, 0, 0)
        for i, (entity, matrix) in enumerate(zip(ENTITIES, MATRICES)):
            v = values[12 + 14 * i:26 + 14 * i]
            self.write(entity + 4, '<4I', *v[1:5])
            self.write(entity + 0x14, '<I', matrix if v[0] else 0)
            self.write(entity + 0x44, '<3I', *v[5:8])
            self.write(matrix + 0x10, '<2I', *v[8:10])
            self.write(matrix + 0x30, '<3I', *v[10:13])
            if i < 6:
                self.write(entity + 0x590, '<i', v[13])
        for i, (ped, vehicle, remote, in_vehicle, wanted) in enumerate(slots):
            self.write(PLAYER + i * 0x190, '<2I', ENTITIES[i * 3] if ped else 0, wanted)
            self.write(PLAYER + i * 0x190 + 0xB0, '<I', ENTITIES[i * 3 + 2] if remote else 0)
            self.write(ENTITIES[i * 3] + 0x46C, '<I', in_vehicle * 0x100)
            self.write(ENTITIES[i * 3] + 0x58C, '<I', ENTITIES[i * 3 + 1] if vehicle else 0)
        depth = values[110]
        for i, address in enumerate(ENTRIES):
            v = values[111 + i * 10:121 + i * 10]
            self.write(address + 8, '<5I', *v[:5])
            self.write(address + 0x20, '<3I', *v[5:8])
            self.write(address + 0x32, '<B', v[8])
            self.write(address + 0x38, '<I', 0 if v[9] == -1 else ENTRIES[v[9]])
        self.write(0x96A7C4, '<I', depth)
        self.write(0x96A720, '<4I', *(ENTRIES[i] for i in values[151:155]))
        out = []
        for player in INDICES:
            index = focus if player < 0 else player
            ped, vehicle, remote, in_vehicle, wanted = slots[index]
            out += [self.handle(self.call(0x56E210, player)), self.call(0x56E230, player),
                    self.handle(self.call(0x56E0D0, player, 0)), self.handle(self.call(0x56E0D0, player, 1)),
                    self.handle(self.call(0x56E160, player)), ped]
            if ped:
                out += [self.handle(self.call(0x56E120, player)), *self.vector(self.call(0x56E090, player))]
            # Only exclude native invalid dereferences, never substitute a fallback.
            focused_vehicle = slots[focus][0] and slots[focus][1] and slots[focus][3]
            centre_valid = int(bool(generated or remote or focused_vehicle or ped))
            out.append(centre_valid)
            if centre_valid:
                out += self.vector(self.call(0x56E250, player))
                self.call(0x56E400, OUT, player)
                out += self.read(OUT, '<3I')
        for player in range(2):
            out += self.vector(self.call(0x56E320, player))
            heading_valid = int(bool(slots[player][0] or slots[player][2]))
            out.append(heading_valid)
            if heading_valid:
                out.append(self.call_float(0x56E450, player))
        return out


def scenes(o, f, rng):
    def number():
        return bits(rng.choice((0., -0., rng.uniform(-2048., 2048.), 16777216., -16777216.)))
    for case in range(1024):
        values = [case & 1, (case >> 1) & 1]
        for _ in range(2):
            values += [rng.randrange(2) for _ in range(4)] + [rng.getrandbits(32)]
        for _ in range(7):
            values += [rng.randrange(2), *(number() for _ in range(7)),
                       bits(rng.choice((0., -0., 1., -1., rng.uniform(-2, 2)))),
                       bits(rng.choice((0., -0., 1., -1., rng.uniform(-2, 2)))),
                       *(number() for _ in range(3)), rng.choice((0, 5, 6, 7, -1))]
        values.append(case % 5)
        for _ in range(4):
            values += [number() for _ in range(8)] + [rng.randrange(4), rng.choice((-1, 0, 1, 2, 3))]
        values += rng.sample(range(4), 4)
        assert len(values) == 155
        f.emit('P', *values, *o.scene(values))


def pools(o, f, rng):
    for case in range(256):
        count = case % 65
        values = [count, (case // 65) & 1, 0, *(rng.randrange(256) for _ in range(count))]
        f.emit('D', *values, *o.pool(values))
    for flag in (0, 1, 127, 128, 255):
        values = [1, 0, 1, flag]
        f.emit('D', *values, *o.pool(values))


def objects(o, f, rng):
    for case in range(768):
        minimum = rng.choice((-100., -1., 0., 1., 100.))
        maximum = minimum + rng.choice((-1., 0., 1., 2., 2.125, 10., 100000.))
        angle = rng.uniform(-math.pi, math.pi)
        c, s = math.cos(angle), math.sin(angle)
        matrix = [c, s, 0., -s, c, 0., 0., 0., 1., *(rng.uniform(-8., 8.) for _ in range(3))]
        values = [case % 16, (case // 16) & 1, (case // 32) & 1, bits(minimum), bits(maximum),
                  *map(bits, matrix)]
        nboxes = rng.randrange(4)
        values.append(nboxes)
        for _ in range(nboxes):
            values += [bits(rng.uniform(-2., 2.)) for _ in range(6)]
        nspheres = rng.randrange(5)
        values.append(nspheres)
        for i in range(nspheres):
            values += [bits(rng.uniform(-2., 2.)), bits(rng.uniform(-2., 2.)),
                       bits(rng.choice((1000., 1001., -1., rng.uniform(-2., 2.))))]
        flags = (0x800, 0x1000, 0x1800, 0x7800, 0x8800)[(case // 16) % 5] if case & 2 else 0
        values += [(case // 64) & 1, bits(rng.choice((-500., -250., -100.))),
                   case % len(SIMPLE_MODELS), case % len(LAMP_MODELS), flags]
        f.emit('O', *values, *o.reposition(values))
    # Native MAX preserves an unordered height instead of substituting the minimum height.
    for kind in (1, 4, 8):
        for nan in (0x7FC12345, 0xFFC54321):
            values = [kind, 1, 1, bits(0.), nan,
                      *map(bits, (1., 0., 0., 0., 1., 0., 0., 0., 1., 1., 2., 3.)),
                      0, 0, 0, bits(-250.), 0, 0, 0]
            f.emit('O', *values, *o.reposition(values))


def main():
    args = oracle_arguments(__doc__, seed=158)
    o = WorldOracle(args.exe)
    rng = random.Random(args.seed)
    with Fixture(args.fixture) as f:
        scenes(o, f, rng)
        pools(o, f, rng)
        objects(o, f, rng)


if __name__ == '__main__':
    main()
