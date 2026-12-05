"""Issue #19: original constructors, clones and IsInterruptable functions.

Only task allocation is a service. Constructors/virtual getters execute original
instructions. Compare initialized fields only (low 3 SimpleAnim bits); pool padding
and untouched upper flag bits are excluded. Dirty source histories prove clones
reconstruct recipes. H proves the actual core HitHead constructor used by jumps.
"""
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments

A = ExeOracle.DATA
COPY = A + 0x100
FUNCTIONS = [(0x62ED10, 0x62ED40, 0x62EDB0), (0x62EDC0, 0x62EDF0, 0x62EE60),
             (0x652F90, 0x652FC0, 0x653030)]


def main():
    args = oracle_arguments(__doc__, seed=19)
    o = ExeOracle(args.exe)
    fail, allocations = [False], [0]

    def allocate(oracle, arg):
        assert arg(0) == 32
        allocations[0] += 1
        return 0 if fail[0] else COPY

    o.service(0x61A5A0, allocate)

    def state(p):
        if not p:
            return [-999] * 9
        flags = o.read(p + 0xC, '<B')[0]
        return [int(o.read(p + 4, '<I')[0] != 0), int(o.read(p + 8, '<I')[0] != 0),
                flags & 1, (flags >> 1) & 1, (flags >> 2) & 1,
                *o.read(p + 0x10, '<iiIH')]

    with Fixture(args.fixture) as f:
        for kind, (ctor, clone_fn, interrupt) in enumerate(FUNCTIONS):
            for dirty in range(4):
                for failed in (0, 1):
                    for p in (A, COPY):
                        o.uc.mem_write(p, bytes([0xA5]) * 128)
                    o.call(ctor, this=A)
                    initial = state(A)
                    o.write(A + 4, '<I', A + 0x400 if dirty & 1 else 0)
                    o.write(A + 8, '<I', A + 0x500 if dirty & 2 else 0)
                    o.write(A + 0xC, '<B', (dirty * 3) & 7)
                    o.write(A + 0x10, '<iiIH', -12, 777, bits(-7.0), 65535)
                    fail[0], allocations[0] = bool(failed), 0
                    result = o.call(clone_fn, this=A)
                    f.emit('C', kind, dirty, failed, *initial, o.call(interrupt, 0, this=A) & 255,
                           int(result != 0), *state(result), allocations[0], *state(A))
        for fill in (0, 0x55, 0xFF):
            o.uc.mem_write(A, bytes([fill]) * 128)
            o.call(0x653060, this=A)
            f.emit('H', fill, int(o.read(A + 4, '<I')[0] != 0), o.read(A + 8, '<B')[0],
                   int(o.read(A + 0xC, '<I')[0] != 0))


if __name__ == '__main__':
    main()
