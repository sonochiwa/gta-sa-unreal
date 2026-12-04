"""Car wait tasks from the hash-pinned 1.0 US executable, using shared ExeOracle.

Only CTask allocation is substituted. Real reference registration/cleanup, event
virtual getters and IsCarDoorInUse execute. Position dispatch executes the real
CPed callee with replay mode 1 (native early return); ordinary seat geometry is
outside this fixture's domain, independently covered by traffic_drivers.
"""
import itertools
from unicorn import UC_HOOK_CODE
from exe_oracle import ExeOracle, Fixture, oracle_arguments, s32

TASK, CLONE, VEHICLE, PED, EVENT, REFS = [ExeOracle.DATA + i * 0x1000 for i in range(6)]
CTOR = [0x646B70, 0x646990]
DTOR = [0x646C00, 0x646A00]
CLONER = [0x649D20, 0x649CB0]
TYPE = [0x646BE0, 0x6469F0]
ABORT = [0x646BF0, 0x646A60]


def main():
    args = oracle_arguments(__doc__, seed=181)
    o = ExeOracle(args.exe)
    allocated = [CLONE]
    trace = []
    positions = []
    def allocate(_, arg):
        assert arg(0) == 20
        trace.append(3)
        return allocated[0]
    o.service(0x61A5A0, allocate)
    for address, tag in [(0x571B70, 1), (0x571A00, 2)]:
        o.uc.hook_add(UC_HOOK_CODE, lambda uc, a, n, user, tag=tag: trace.append(tag), begin=address, end=address)
    o.uc.hook_add(UC_HOOK_CODE, lambda *args: positions.append(1), begin=0x5DF910, end=0x5DF910)

    def setup():
        o.zero(VEHICLE, 0x800)
        o.write(VEHICLE + 0x36, '<B', 2)
        o.write(0xBA1768, '<I', REFS)
        for i in range(4):
            o.write(REFS + 8 * i, '<2I', REFS + 8 * (i + 1) if i < 3 else 0, 0)
        o.zero(PED, 0x800)
        trace.clear()

    def construct(kind, present, door, other, slow, at=TASK):
        o.uc.mem_write(at, bytes([0xA5]) * 20)
        o.call(CTOR[kind], VEHICLE if present else 0, *([door, other] if kind == 0 else [slow]), this=at)

    def references():
        p, = o.read(VEHICLE + 0x24, '<I')
        count = 0
        while p:
            count += 1
            assert count < 5
            p, = o.read(p, '<I')
        return count

    with Fixture(args.fixture) as f:
        for kind, present, success, disappear, value in itertools.product(range(2), range(2), range(2), range(2), [-2147483648, -1, 0, 1, 2, 8, 18, 2147483647]):
            setup()
            construct(kind, present, value, -value if value != -2147483648 else 2147483647, value)
            parent, vehicle = o.read(TASK + 4, '<2I')
            native_type = o.call(TYPE[kind], this=TASK)
            initial_refs = references()
            o.write(TASK + 4, '<I', 0x12345678)
            allocated[0] = CLONE if success else 0
            clone = o.call(CLONER[kind], this=TASK)
            clone_fields = list(o.read(CLONE + 4, '<2I')) if clone else [0, 0]
            clone_value = s32(o.read(CLONE + (12 if kind == 0 else 16), '<I')[0]) if clone else 0
            clone_other = s32(o.read(CLONE + 16, '<I')[0]) if clone and kind == 0 else 0
            after_clone = references()
            if disappear: o.call(0x571A40, this=VEHICLE)
            if clone: o.call(DTOR[kind], this=clone)
            after_destroy_clone = references()
            o.call(DTOR[kind], this=TASK)
            after_destroy = references()
            f.emit('L', kind, present, success, value, -value if value != -2147483648 else 2147483647,
                   parent, int(bool(vehicle)), native_type, initial_refs, int(bool(clone)),
                   clone_fields[0], int(bool(clone_fields[1])), clone_value, clone_other,
                   after_clone, after_destroy_clone, after_destroy, len(trace), disappear, *trace)
        # Concrete CEventDamage and InAir vtables; no fabricated getter return stubs.
        for kind, priority, event_kind, health, witnessed, slow in itertools.product(range(2), [-2147483648, -1, 0, 1, 2, 3, 2147483647], range(3), range(2), range(2), [-1, 0, 1, 2, 2147483647]):
            setup()
            construct(kind, 1, 10, 8, slow)
            o.zero(EVENT, 0x80)
            o.write(EVENT, '<I', 0x85AD78 if event_kind == 1 else 0x85B3C0)
            o.write(EVENT + 0x40, '<B', health)
            o.write(EVENT + 0xC, '<B', witnessed)
            result = o.call(ABORT[kind], PED, priority, EVENT if event_kind else 0, this=TASK) & 255
            after = s32(o.read(TASK + 16, '<I')[0]) if kind else slow
            f.emit('A', kind, priority, event_kind, health, witnessed, slow, result, after)
        doors = [-2147483648, -1, 0, 1, 7, 8, 9, 10, 11, 12, 17, 18, 19, 2147483647]
        for present, door, other, incoming, outgoing in itertools.product(range(2), doors, doors, [0, 1, 2, 4, 8, 15, 128, 255], [0, 1, 2, 4, 8, 15, 128, 255]):
            setup()
            construct(0, present, door, other, 0)
            o.write(VEHICLE + 0x486, '<2B', incoming, outgoing)
            result = o.call(0x646C90, PED, this=TASK) & 255
            f.emit('D', present, door, other, incoming, outgoing, result)
        o.write(0xA43088, '<B', 1)  # real CPed::SetPedPositionInCar replay early-return branch
        for kind, present, ped_vehicle, in_vehicle in itertools.product(range(2), range(2), range(3), range(2)):
            setup()
            construct(kind, present, 10, 8, 0)
            o.write(PED + 0x58C, '<I', [0, VEHICLE, VEHICLE + 0x800][ped_vehicle])
            o.write(PED + 0x46C, '<I', in_vehicle * 0x100)
            positions.clear()
            result = o.call(0x646CC0 if kind == 0 else 0x646AB0, PED, this=TASK) & 255
            f.emit('P', kind, present, ped_vehicle, in_vehicle, len(positions), result)

if __name__ == '__main__':
    main()
