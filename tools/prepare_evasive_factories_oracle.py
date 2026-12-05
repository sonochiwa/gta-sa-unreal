"""Evasive factory/clone oracle. Actual constructors, heading math, references,
SetSubTask and destructors execute; only task allocation/free are services.
The child scheduler/ProcessPed and entity deletion are outside this fixture.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments

A = ExeOracle.DATA
ENTITY = A + 0x800
VECTOR = A + 0x900
POOL = A + 0x1000
REFS = A + 0x10000

class Runner:
    def __init__(self, exe):
        self.o = ExeOracle(exe)
        self.o.service(0x61A5A0, self.allocate)
        self.o.service(0x61A5B0, self.free)

    def allocate(self, o, arg):
        result = self.next
        self.next += 0x100
        o.zero(result, 0x100)
        return result

    def free(self, o, arg):
        pointer = arg(0)
        assert pointer not in self.freed, 'double free'
        self.freed.add(pointer)

    def reset(self, kind, present, duration, achieve, xyz):
        o = self.o
        o.zero(A, 0x20000)
        o.write(0, '<I', 0xFFFFFFFF)
        self.next, self.freed = POOL, set()
        # Real CEntity reference list with enough entries: no reference callee stub.
        for i in range(32):
            o.write(REFS + 8*i, '<II', REFS + 8*(i+1) if i < 31 else 0, 0)
        o.write(0xBA1768, '<I', REFS)
        o.write(VECTOR, '<3I', *xyz)
        if kind == 0:
            o.call(0x655460, ENTITY if present else 0, VECTOR, this=A)
        else:
            o.call(0x6536B0, ENTITY if present else 0, duration, VECTOR, achieve, this=A)

    def task_type(self, p):
        o = self.o
        vt = o.read(p, '<I')[0]
        return o.call(o.read(vt + 16, '<I')[0], this=p)

    def identity(self, pointer):
        assert pointer in (0, ENTITY)
        return 7 if pointer else -1

    def root(self, p, kind):
        o = self.o
        out = [self.task_type(p), int(o.read(p+4, '<I')[0] != 0), int(o.read(p+8, '<I')[0] != 0)]
        if kind == 0:
            out += [self.identity(o.read(p+24, '<I')[0]), *o.read(p+12, '<3I')]
        else:
            out += [self.identity(o.read(p+12, '<I')[0]), *o.read(p+20, '<3I'), o.read(p+16, '<i')[0], o.read(p+32, '<B')[0]]
        return out

    def child(self, p):
        if not p:
            return [0]
        o = self.o
        t = self.task_type(p)
        out = [1, t, int(o.read(p+4, '<I')[0] != 0)]
        if t == 902:
            out += list(o.read(p+8, '<3I'))
        elif t == 412:
            out += [*o.read(p+16, '<iiI'), o.read(p+12, '<B')[0] & 5, int(o.read(p+8, '<I')[0] != 0)]
        elif t == 503:
            out += [self.identity(o.read(p+8, '<I')[0]), o.read(p+12, '<B')[0], int(o.read(p+16, '<I')[0] != 0)]
        elif t == 202:
            out += [o.read(p+20, '<i')[0], *o.read(p+8, '<2I'), *o.read(p+16, '<2B')]
        elif t == 205:
            out += [*o.read(p+8, '<2B'), int(o.read(p+12, '<I')[0] != 0)]
        else:
            raise AssertionError(t)
        return out

    def delete_child(self, p):
        if p:
            o = self.o
            o.call(o.read(o.read(p, '<I')[0], '<I')[0], 1, this=p)
            assert p in self.freed

    def finish(self, kind):
        self.o.call(0x6554E0 if kind == 0 else 0x653740, this=A)
        assert self.o.read(ENTITY+0x24, '<I')[0] == 0, 'leaked native entity reference'

    def factory(self, kind, present, duration, achieve, xyz, requested):
        self.reset(kind, present, duration, achieve, xyz)
        o = self.o
        p = o.call(0x655570 if kind == 0 else 0x653820, requested, this=A)
        out = self.root(A, kind) + self.child(p)
        if p:
            o.call(0x61A430, p, this=A)
        out += [int(o.call(0x655700 if kind == 0 else 0x653810, 0, this=A) == p)]
        if kind == 0 and p:
            n = o.call(0x6556A0, 0, this=A)
            out += self.child(n)
            self.delete_child(n)
        self.finish(kind)
        if p:
            assert p in self.freed
        return out

    def clone(self, kind, present, duration, achieve, xyz):
        self.reset(kind, present, duration, achieve, xyz)
        o = self.o
        p = o.call(0x6556F0 if kind == 0 else 0x6560A0, 0, this=A)
        out = self.child(p)
        o.call(0x61A430, p, this=A)
        o.write(A+4, '<I', A+0x700)
        clone = o.call(0x655CD0 if kind == 0 else 0x655940, this=A)
        out += self.root(clone, kind) + self.root(A, kind)
        o.call(0x6554E0 if kind == 0 else 0x653740, this=clone)
        self.finish(kind)
        assert p in self.freed
        return out


def main():
    args = oracle_arguments(__doc__, seed=105)
    r = Runner(args.exe)
    rng = random.Random(args.seed)
    dirs = [(0.,0.,0.), (-0.,0.,1.), (0.,-0.,-1.), (-0.,-0.,0.)]
    dirs += [(x,y,3.) for x,y in [(1.,0.),(-1.,0.),(0.,1.),(0.,-1.),(1.,1.),(-1.,1.),(1.,-1.),(-1.,-1.),(1e-12,1.),(1.,1e-12)]]
    dirs += [tuple(rng.uniform(-1000.,1000.) for _ in range(3)) for _ in range(18)]
    dirs = [tuple(bits(v) for v in xyz) for xyz in dirs]
    times = [-0x80000000, -1, 0, 1, 500, 0x7FFFFFFF]
    with Fixture(args.fixture) as f:
        for kind in (0, 1):
            for i, xyz in enumerate(dirs):
                values = (kind, i % 2, times[i % len(times)], (i // 2) % 2, *xyz)
                f.emit('F', *values, 902, *r.factory(*values[:4], xyz, 902))
            for i, requested in enumerate([-0x80000000, -1, 0, 202, 205, 412, 503, 1302, 0x7FFFFFFF]):
                for present in (0, 1):
                    values = (kind, present, times[i % len(times)], i % 2, *dirs[i])
                    f.emit('F', *values, requested, *r.factory(*values[:4], dirs[i], requested))
            for i in range(12):
                values = (kind, i % 2, times[i // 2], (i // 2) % 2, *dirs[i])
                f.emit('C', *values, *r.clone(*values[:4], dirs[i]))
        # A mutation exposed that the generic type sweep used only a positive pause.
        for duration in times:
            for present in (0, 1):
                values = (1, present, duration, 0, *dirs[0])
                f.emit('F', *values, 202, *r.factory(*values[:4], dirs[0], 202))

if __name__ == '__main__':
    main()
