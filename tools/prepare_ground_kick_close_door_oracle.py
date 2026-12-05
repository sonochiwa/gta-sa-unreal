"""Original ground-kick and close-inside tasks, shared ExeOracle (CW0x7F).

Only allocation, BlendAnimation resource creation and renderer hierarchy lookup
are services. Native association setters/query, HAnimIDGetIndex, matrix transform,
reference lifecycle, vehicle group selection and ProcessOpenDoor execute. Automobile
doors are marked missing, so native door geometry returns early; request dispatch,
not door-angle dynamics, is compared here.
"""
from exe_oracle import ExeOracle, Fixture, oracle_arguments, bits, s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP

T, C, V, P, A, H, CLUMP, BLEND, FRONT, HANDLING, SKIN, NODE, MAT, BONE, REFS, OUT = [ExeOracle.DATA + 0x1000 * i for i in range(16)]
GROUP = 0xC1CDC0


def main():
    args = oracle_arguments(__doc__, seed=179)
    o = ExeOracle(args.exe)
    trace = []
    allocation = [C]
    def allocate(_, arg):
        trace.extend([6, arg(0)])
        return allocation[0]
    def blend(_, arg):
        trace.extend([2, arg(1), arg(2), arg(3)])
        o.write(A + 0x2C, '<h', arg(2))
        return A
    o.service(0x61A5A0, allocate)
    o.service(0x4D4610, blend)
    o.service(0x734A40, lambda *_: (trace.append(3), SKIN)[1])
    for address, tag in [(0x571B70, 4), (0x571A00, 5)]:
        o.uc.hook_add(UC_HOOK_CODE, lambda uc, a, n, user, tag=tag: trace.append(tag), begin=address, end=address)
    def door(uc, a, n, user):
        sp = uc.reg_read(UC_X86_REG_ESP)
        ped, door_id, group, anim, time = o.read(sp + 4, '<5I')
        trace.extend([7, door_id, s32(group), s32(anim), time, int(bool(ped))])
    o.uc.hook_add(UC_HOOK_CODE, door, begin=0x6D56C0, end=0x6D56C0)

    def setup(front=0, flags=0xFFFF, current=bits(0.75), delta=bits(2.0)):
        for p in [T, C, V, P, A, H, CLUMP, BLEND, FRONT, HANDLING, SKIN, NODE, MAT, BONE, REFS, OUT]: o.zero(p, 0x1000)
        o.write(V, '<I', 0x871120)
        o.write(V + 0x36, '<B', 2)
        o.write(V + 0x384, '<I', HANDLING)
        # CDamageManager::GetDoorStatus reads six bytes after its other damage members.
        o.uc.mem_write(V + 0x5A0, bytes([4]) * 0x18)
        o.write(P + 0x18, '<I', CLUMP)
        o.write(0xB5F878, '<I', 0)
        o.write(CLUMP, '<I', BLEND)
        o.write(BLEND, '<I', FRONT + 4 if front else 0)
        o.write(FRONT + 0x2E, '<H', 0x800 if front else 0)
        o.write(A + 0x14, '<I', H)
        o.write(A + 0x1C, '<I', delta)
        o.write(A + 0x20, '<I', current)
        o.write(A + 0x2E, '<H', flags)
        o.write(H + 0x10, '<f', 2.0)
        o.write(P + 0x490, '<I', BONE)
        o.write(BONE + 0x14, '<i', 48)
        o.write(SKIN + 4, '<4I', 1, MAT, 0, NODE)
        o.write(NODE, '<i', 48)
        o.write(MAT, '<16f', 1,0,0,0, 0,1,0,0, 0,0,1,0, 1,2,3,0)
        o.write(0xBA1768, '<I', REFS)
        for i in range(4): o.write(REFS + 8*i, '<2I', REFS + 8*(i+1) if i < 3 else 0, 0)
        o.write(0xC97934, '<I', OUT + 0x100)
        o.write(0xC97B24, '<I', 0)
        o.write(OUT + 0x10C, '<I', 0x80D070)
        o.zero(GROUP, 0x94)
        trace.clear()

    def animation():
        callback = o.read(A + 0x34, '<I')[0]
        cb = {0:0, 0x4D1390:1, 0x61FD10:2, 0x646490:3}.get(callback, -1)
        return [*o.read(A + 0x1C, '<2I'), o.read(A + 0x2E, '<H')[0], o.read(A + 0x30, '<I')[0], cb, int(bool(o.read(A + 0x38, '<I')[0]))]

    import itertools
    priorities = [-2147483648, -1, 0, 1, 2, 3, 2147483647]
    with Fixture(args.fixture) as f:
        for op, finished, has_anim, front, priority, flags in itertools.product(range(6), range(2), range(2), range(2), priorities, [0, 8, 0x800, 0xFFFF]):
            delta, time = [bits(2.0), 0x80000000, 0x7FC12345][priority % 3], [bits(.75), 0x80000000, 0x7FC54321][priority % 3]
            success = (priority & 1) != 0
            setup(front, flags, time, delta)
            o.call(0x61FC20, this=T)
            o.write(T + 8, '<B', finished)
            o.write(T + 12, '<I', A if has_anim else 0)
            if has_anim: o.call(0x4CEBE0, 0x61FD10, T, this=A)
            trace.clear(); allocation[0] = C if success else 0
            result, clone = 0, 0
            if op == 0: o.call(0x61FD20, P, this=T)
            elif op == 1: result = o.call(0x61FE00, P, this=T) & 255
            elif op == 2: result = o.call(0x61FCC0, P, priority, 0, this=T) & 255
            elif op == 3: o.call(0x61FD10, A, T)
            elif op == 4: o.call(0x61FC50, this=T)
            else:
                o.write(T + 4, '<I', 0x12345678)
                clone = o.call(0x623120, this=T)
                result = int(bool(clone))
            copied = [int(bool(clone)), int(bool(o.read(C + 4, '<I')[0])) if clone else 0,
                      o.read(C + 8, '<B')[0] if clone else 0, int(bool(o.read(C + 12, '<I')[0])) if clone else 0]
            f.emit('K', op, finished, has_anim, front, priority, flags, delta, time, int(success), result,
                   o.read(T + 8, '<B')[0], int(bool(o.read(T + 12, '<I')[0])), *animation(), *copied,
                   o.call(0x61FC40, this=T), len(trace), *trace)
        for door_id, seed, first, second, flags, alias in itertools.product([-2147483648, -1, 0, 7, 8, 9, 10, 11, 12, 2147483647], [0, 367, 370, -1], [0, 12], [5, 255], [0, 0xFFFFFFFF, 0x550000], range(2)):
            setup(); o.write(GROUP, '<BBHII', first, second, 0, flags, 0)
            o.call(0x646300, V, door_id, 0, this=T)
            o.write(OUT, '<2i', -777, seed)
            if alias: o.write(OUT, '<i', seed)
            o.call(0x646410, OUT, OUT if alias else OUT + 4, this=T)
            group, anim = o.read(OUT, '<2i')
            f.emit('G', door_id, seed, first, second, flags, alias, group, group if alias else anim)
        def refs():
            p, = o.read(V + 0x24, '<I'); count = 0
            while p:
                count += 1; assert count < 5
                p, = o.read(p, '<I')
            return count
        for op, present, door_id, utility, finished, has_anim, priority in itertools.product(range(5), range(2), [8, 9, 10, 11], range(2), range(2), range(2), priorities):
            no_close = priority & 1
            ped_state = 63 if priority in [0, 1] else 0
            group_flags = 0xFFFFFFFF if priority < 0 else 0
            first, second = 12, 25
            time, delta, flags = [bits(.25), 0x80000000, 0x7FC12345][priority % 3], bits(2.0), 0xFFFF
            success = priority != 0
            setup(0, flags, time, delta)
            o.write(GROUP, '<BBHII', first, second, 0, group_flags, no_close * 2)
            o.write(P + 0x530, '<i', ped_state)
            o.call(0x646300, V if present else 0, door_id, BONE if utility else 0, this=T)
            o.write(T + 8, '<B', finished)
            o.write(T + 12, '<I', A if has_anim else 0)
            o.write(A + 0x2C, '<h', 367)
            if has_anim: o.call(0x4CEBE0, 0x646490, T, this=A)
            allocation[0] = C if success else 0
            result, clone = 0, 0
            if op == 0:
                o.write(T + 4, '<I', 0x12345678)
                clone = o.call(0x649AF0, this=T)
                copied = [int(bool(clone)), int(bool(o.read(C + 4, '<I')[0])) if clone else 0,
                          o.read(C + 8, '<B')[0] if clone else 0, int(bool(o.read(C + 12, '<I')[0])) if clone else 0,
                          int(bool(o.read(C + 16, '<I')[0])) if clone else 0, int(bool(o.read(C + 24, '<I')[0])) if clone else 0,
                          o.read(C + 20, '<i')[0] if clone else 0]
                if clone: o.call(0x646380, this=clone)
                result = int(bool(clone))
            else:
                copied = [0] * 7
                if op == 1: result = o.call(0x64D9A0, P, this=T) & 255
                elif op == 2: result = o.call(0x64AF50, P, priority, 0, this=T) & 255
                elif op == 3: o.call(0x646490, A, T)
                else: o.call(0x646380, this=T)
            f.emit('C', op, present, door_id, utility, finished, has_anim, priority, ped_state, no_close,
                   group_flags, first, second, time, delta, flags, int(success), result,
                   o.read(T + 8, '<B')[0], int(bool(o.read(T + 12, '<I')[0])), int(bool(o.read(T + 16, '<I')[0])),
                   int(bool(o.read(T + 24, '<I')[0])), *animation(), *copied, o.call(0x646370, this=T), refs(), len(trace), *trace)

        for kind in range(2):
            setup(front=1)
            if kind == 0: o.call(0x61FC20, this=T)
            else: o.call(0x646300, V, 10, 0, this=T)
            first = o.call(0x61FE00 if kind == 0 else 0x64D9A0, P, this=T) & 255
            callback, data = o.read(A + 0x34, '<2I')
            o.call(callback, A, data)
            after = [o.read(T + 8, '<B')[0], int(bool(o.read(T + 12, '<I')[0]))]
            last = o.call(0x61FE00 if kind == 0 else 0x64D9A0, P, this=T) & 255
            f.emit('R', kind, first, *after, last, *animation(), len(trace), *trace)

        for raw_anim in [0, 367, 0xFFFF, 0x10000, 0x1016F, 0x1FFFF]:
            setup(current=bits(.25))
            o.write(GROUP, '<BBHII', 12, 25, 0, 0xFFFFFFFF, 0)
            o.call(0x646300, V, 10, 0, this=T)
            o.write(T + 12, '<I', A)
            o.write(A + 0x2C, '<H', raw_anim & 0xFFFF)
            result = o.call(0x64D9A0, P, this=T) & 255
            f.emit('W', raw_anim, result, len(trace), *trace)

if __name__ == '__main__':
    main()
