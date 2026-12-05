"""Turn-to-face task: native constructors, clone, references, heading and child control.

Only task allocation/deallocation are substituted. Vector normalisation, angle math,
AchieveHeading construction/destruction and entity reference routines execute unchanged.
Synthetic scenes and all derived fixtures stay in the build tree.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_ECX

A = ExeOracle.DATA
B, CHILD, ENTITY, PED, MATRIX, TARGET, REFS = (A + n * 0x1000 for n in range(1, 8))


def main():
    args = oracle_arguments(__doc__, seed=327)
    o = ExeOracle(args.exe)
    rng = random.Random(args.seed)
    trace = []
    allocated = [B]
    freed = []

    def allocate(oracle, arg):
        assert arg(0) in (0x18, 0x28)
        return allocated[0]

    o.service(0x61A5A0, allocate)
    o.service(0x61A5B0, lambda oracle, arg: freed.append(arg(0)))

    def observe(uc, address, size, data):
        if address == 0x66B9DA:
            trace.append(3)  # world position read in entity mode
        else:
            slot = o.read(uc.reg_read(UC_X86_REG_ESP) + 4, '<I')[0]
            assert slot in (A + 12, B + 12)
            trace.extend([1 if address == 0x571B70 else 2, int(slot == B + 12)])

    for address in (0x571B70, 0x571A00, 0x66B9DA):
        o.uc.hook_add(UC_HOOK_CODE, observe, begin=address, end=address)

    def reset(ped, target, matrix):
        for address, size in ((A, 0x100), (B, 0x100), (CHILD, 0x100), (ENTITY, 0x600),
                              (PED, 0x600), (MATRIX, 0x100)):
            o.zero(address, size)
        o.write(ENTITY + 0x36, '<B', 3)
        o.write(PED + 0x14, '<I', MATRIX if matrix else 0)
        o.write(MATRIX + 0x30 if matrix else PED + 4, '<III', *ped)
        o.write(ENTITY + 4, '<III', *target)
        o.write(TARGET, '<III', *target)
        for i in range(8):
            o.write(REFS + 8*i, '<II', REFS + 8*(i+1) if i < 7 else 0, 0)
        o.write(0xBA1768, '<I', REFS)
        trace.clear()
        freed.clear()

    def active():
        head = o.read(ENTITY + 0x24, '<I')[0]
        count = 0
        while head:
            count += 1
            assert count <= 8
            head = o.read(head, '<I')[0]
        return count

    def ctor(mode, rate, tolerance):
        if mode == 0:
            o.call(0x66B910, TARGET, rate, tolerance, this=A)
        else:
            o.call(0x66B890, ENTITY if mode == 1 else 0, rate, tolerance, this=A)

    def snap(task):
        return [o.call(0x66B900, this=task), int(o.read(task+4, '<I')[0] != 0),
                int(o.read(task+8, '<I')[0] != 0), int(o.read(task+12, '<I')[0] != 0),
                o.read(task+16, '<B')[0], *o.read(task+32, '<II'),
                *(o.read(task+20,'<III') if not o.read(task+16,'<B')[0] else (0,0,0))]

    def child_snap():
        return [*o.read(CHILD + 8, '<III')]

    vectors = [(0.,0.,0.), (1.,0.,0.), (-1.,0.,0.), (0.,1.,0.), (0.,-1.,0.),
               (1.,1.,0.), (1e-30,2e-30,3e-30), (1e30,-2e30,3e30),
               (1e-4,-0.,1e30), (3.,4.,1e20), (-0.,0.,0.)]
    with Fixture(args.fixture) as f:
        for i in range(352):
            mode, matrix = i % 2, (i // 2) % 2
            target = vectors[(i//4) % len(vectors)] if i < 88 else tuple(rng.uniform(-1e5,1e5) for _ in range(3))
            ped = (0.,0.,0.) if i < 88 else tuple(rng.uniform(-1e5,1e5) for _ in range(3))
            pb, tb = list(map(bits,ped)), list(map(bits,target))
            reset(pb,tb,matrix)
            # Alternate entity matrix and simple placement too.
            if i % 4 == 3:
                o.write(ENTITY + 0x14, '<I', MATRIX + 0x80)
                o.write(MATRIX + 0xB0, '<III', *tb)
            ctor(mode,bits(.5),bits(.2))
            heading = o.call_float(0x66B9D0, PED, this=A)
            o.call(0x66B960,this=A)
            f.emit('H',mode,matrix,*pb,*tb,heading)

        for i in range(216):
            mode, phase = i % 3, (i//3) % 3
            matrix = (i//9) % 2
            rate = [bits(.5),bits(-0.),bits(2.),bits(-1.)][(i//18)%4]
            tolerance = [bits(.2),bits(0.),bits(-.2)][(i//72)%3]
            ped = list(map(bits, (1.,-2.,3.)))
            target = list(map(bits, (5.,7.,-4.)))
            moved = list(map(bits, (-9.,2.,11.)))
            current = [bits(-0.),bits(1.3),bits(-4.)][(i//9)%3]
            # Equal signed-zero parameters must preserve existing child bits.
            initial = [bits(0.),bits(0.) if rate == bits(-0.) else rate,tolerance]
            reset(ped,target,matrix)
            ctor(mode,rate,tolerance)
            out = [*snap(A), active()]
            o.write(A+4,'<I',PED)  # clone must not copy parent/child/progress
            o.call(0x667E20,bits(9.),bits(.5),bits(.2),this=CHILD)
            o.call(0x61A430,CHILD,this=A)
            if phase == 1:
                o.call(0x571A40,this=ENTITY)
            allocated[0] = B
            clone = o.call(0x66D250,this=A)
            assert clone == B
            out.extend([*snap(B),active()])
            o.call(0x61A430,0,this=A)
            if phase == 2:
                o.call(0x571A40,this=ENTITY)
            out.extend([int(o.read(A+12,'<I')[0] != 0),int(o.read(B+12,'<I')[0] != 0),active()])
            allocated[0] = CHILD
            first = o.call(0x670850,PED,this=A)
            out.append(int(first != 0))
            if first:
                vtable=o.read(CHILD,'<I')[0]
                out.extend([o.call(o.read(vtable+16,'<I')[0],this=CHILD),
                            o.call(o.read(vtable+12,'<I')[0],this=CHILD)&255,
                            int(o.read(CHILD+4,'<I')[0] != 0),*child_snap()])
            else:
                out.extend([0,0,0,0,0,0])
                o.call(0x667E20,*initial,this=CHILD)
            o.call(0x61A430,CHILD,this=A)
            # Independent initial child parameters test all-or-nothing SetHeading.
            o.write(CHILD+8,'<III',*initial)
            o.write(ENTITY+4,'<III',*moved)
            o.write(PED+0x558,'<I',current)
            controlled = o.call(0x670920,PED,this=A)
            out.extend([int(controlled == CHILD),*child_snap(),int(o.read(CHILD+4,'<I')[0] == A),
                        o.call(0x66B9C0,PED,this=A)])
            o.call(0x66B960,this=B)
            out.append(active())
            o.call(0x66B960,this=A)
            out.append(active())
            assert freed == [CHILD, CHILD], freed
            out.extend([len(trace),*trace])
            f.emit('L',mode,phase,matrix,rate,tolerance,current,*initial,*out)
    print('turn_to_face: original math, reference chains and owned child; allocation boundaries only')


if __name__ == '__main__':
    main()
