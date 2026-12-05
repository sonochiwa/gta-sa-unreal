"""CEventGroup queue operations against gta_sa.exe 1.0 US.

512 sequences: constructor, compact queries, tick, remove, sparse queries,
compaction or sparse flush, keeper flush and destructor. Real Death/ScriptCommand
and BeInGroup/IgnoreWeaponRange objects use native vtables and deleting destructors.
Synthetic allocated pools let native frees run unchanged; an observer records frees.
No replaced callees. C lines: inputs then executable states/results/frees; pointers
normalized to pool indices. Derived fixtures remain in the build tree.
"""
import random
from unicorn import UC_HOOK_MEM_WRITE
from exe_oracle import ExeOracle, Fixture, oracle_arguments

GROUP = ExeOracle.DATA
PED = GROUP + 0x800
EVENTS, FLAGS, POOL = GROUP + 0x1000, GROUP + 0x5000, GROUP + 0x6000
TASKS, TASK_FLAGS, TASK_POOL = GROUP + 0x10000, GROUP + 0x12000, GROUP + 0x13000


def event(h):
    return EVENTS + (h - 1) * 0x44 if h else 0


def handle(p):
    if not p:
        return 0
    assert EVENTS <= p < EVENTS + 18 * 0x44 and (p - EVENTS) % 0x44 == 0
    return (p - EVENTS) // 0x44 + 1


def run_case(o, owner, count, kinds, ages, order, probe, query, task_query, remove, sparse, keep):
    o.zero(GROUP, 0x14000)
    o.write(POOL, '<4I', EVENTS, FLAGS, 18, 18)
    o.write(TASK_POOL, '<4I', TASKS, TASK_FLAGS, 18, 18)
    o.write(0xB744AC, '<I', POOL)
    o.write(0xB744A8, '<I', TASK_POOL)
    deleted = []

    def observe(uc, access, address, size, value, user):
        if value & 0x80:
            deleted.append(address - FLAGS + 1)

    hook = o.uc.hook_add(UC_HOOK_MEM_WRITE, observe, begin=FLAGS, end=FLAGS + 17)
    result = []

    def state():
        ped, n = o.read(GROUP + 4, '<Ii')
        assert ped == (PED if owner else 0)
        result.extend([owner if ped else 0, n])
        result.extend(handle(p) for p in o.read(GROUP + 12, '<16I'))

    def payloads():
        for i in range(18):
            alive = int(not (o.read(FLAGS + i, '<B')[0] & 0x80))
            result.extend([alive, o.read(event(i + 1) + 4, '<i')[0] if alive else 0])

    try:
        o.uc.mem_write(GROUP, b'\xa5' * 0x4C)
        o.call(0x4AB340, PED if owner else 0, this=GROUP)
        state()
        for i, kind in enumerate(kinds):
            task = TASKS + i * 0x80
            if kind == 2:
                o.call(0x632E50, 0, 0, this=task)
            elif kind == 3:
                o.call(0x474620, 0, this=task)
            if kind:
                o.call(0x4B0A00, 0, task if kind >= 2 else 0, 0, this=event(i + 1))
            else:
                o.call(0x4ADDF0, 0, this=event(i + 1))
            o.write(event(i + 1) + 4, '<i', ages[i])
        slots = [event(i) for i in order[:count]] + [0] * (16 - count)
        if count < 16:
            slots[15] = event(18)  # unowned stale slot, outside counted prefix
        o.write(GROUP + 8, '<i16I', count, *slots)
        result.extend([o.call(0x4AB5E0, event(probe), this=GROUP) & 0xFF,
                       handle(o.call(0x4AB650, query, this=GROUP)),
                       o.call(0x4AB6A0, event(probe), this=GROUP) & 0xFF,
                       o.call(0x4AB840, task_query, this=GROUP) & 0xFF])
        o.call(0x4AB6D0, this=GROUP)
        state()
        payloads()
        o.call(0x4AB5A0, event(remove), this=GROUP)
        result.extend([o.call(0x4AB6A0, 0, this=GROUP) & 0xFF,
                       o.call(0x4AB6A0, event(remove), this=GROUP) & 0xFF,
                       o.call(0x4AB840, task_query, this=GROUP) & 0xFF])
        state()
        if sparse:
            o.call(0x4AB370, 0, this=GROUP)
        else:
            o.call(0x4AB700, this=GROUP)
            state()
            result.extend([o.call(0x4AB5E0, event(probe), this=GROUP) & 0xFF,
                           handle(o.call(0x4AB650, query, this=GROUP))])
            o.call(0x4AB370, keep, this=GROUP)
        state()
        payloads()
        o.call(0x4AB980, this=GROUP)
        payloads()
        result.extend([len(deleted), *deleted])
        return result
    finally:
        o.uc.hook_del(hook)


def main():
    args = oracle_arguments(__doc__, seed=1842)
    o = ExeOracle(args.exe)
    rng = random.Random(args.seed)
    with Fixture(args.fixture) as fixture:
        for case in range(512):
            owner = 0 if case % 5 == 0 else rng.randint(1, 0xFFFFFFFF)
            count = case % 17
            kinds = [rng.randrange(4) for _ in range(18)]
            kinds[17] = 2
            ages = [rng.choice([0, -1, 0x7FFFFFFF, -0x80000000, rng.randint(-0x80000000, 0x7FFFFFFF)]) for _ in range(18)]
            order = rng.sample(range(1, 17), 16)
            probe = 0 if case % 3 == 0 else 17
            query = [10, 32, 33, -1, 0x7FFFFFFF][case // 3 % 5]
            task_query = [243, 1033, 0, -1][case // 15 % 4]
            remove = order[case % count] if case % 3 == 0 and count else (0 if case % 3 == 1 else 17)
            sparse, keep = int(case % 4 == 0), case % 2
            inputs = [owner, count, *kinds, *ages, *order, probe, query, task_query, remove, sparse, keep]
            fixture.emit('C', *inputs, *run_case(o, owner, count, kinds, ages, order, probe, query, task_query, remove, sparse, keep))


if __name__ == '__main__':
    main()
