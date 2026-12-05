"""Special, StuckInAir and vehicle events against 1.0 US.
Original event bodies, references and WantedRegisterCrime/AddCrimeToQ execute.
Only event-pool allocation is a service. Synthetic unrelated event vtables expose
input type/priority; no implementation of a function under test is replaced.
"""
from itertools import product
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments

A = ExeOracle.DATA
P, INTEL, V, V2, E, PLAYER, OTHER = (A+i*0x1000 for i in range(1,8))
WANTED, VECTOR, MATRIX, REFS, POOL, ABSTRACT, VTABLE = (A+i*0x1000 for i in range(8,15))
IDS = {0:0, P:7, V:3, V2:4, E:5, PLAYER:1, OTHER:2}

class Runner:
    def __init__(self, exe):
        self.o = ExeOracle(exe)
        self.o.service(0x4B5570, self.allocate)
        # Input CEvent interface: GetType/priority read the supplied object's fields.
        self.o.uc.mem_write(ExeOracle.STOP+0x100, bytes.fromhex('8b4104c3'))
        self.o.uc.mem_write(ExeOracle.STOP+0x110, bytes.fromhex('8b4108c3'))

    def allocate(self, o, arg):
        if not self.allocated: return 0
        o.zero(POOL, 0x100)
        return POOL

    def reset(self):
        o = self.o
        o.zero(A, 0x10000)
        o.write(0, '<I', 0xFFFFFFFF)
        self.allocated = True
        for i in range(32):
            o.write(REFS+i*8, '<II', REFS+(i+1)*8 if i < 31 else 0, 0)
        o.write(0xBA1768, '<I', REFS)
        o.write(P+0x47C, '<I', INTEL)
        o.write(0xB7CD74, '<B', 0)
        o.write(0xB7CD9C, '<I', WANTED)
        o.write(VTABLE+4, '<II', ExeOracle.STOP+0x100, ExeOracle.STOP+0x110)
        o.write(ABSTRACT, '<Iii', VTABLE, -1, 0)

    def abstract(self, event_type, priority):
        self.o.write(ABSTRACT+4, '<ii', event_type, priority)

    def special(self, allocated):
        self.reset(); o = self.o
        o.call(0x4B1AE0, this=A)
        o.write(A+4, '<i', 1234); o.write(A+8, '<B', 1)
        o.write(A+12, '<B', 0); o.write(A+14, '<hh', 999, 300)
        self.allocated = allocated
        p = o.call(0x4B7920, this=A)
        out = [o.call(0x4B1B10, this=A), o.call(0x4B1B20, this=A), o.call(0x4B1B30, 0, this=A)&255, o.call(0x4B1B40, this=A), int(p != 0)]
        if p: out += [o.read(p+4,'<i')[0], o.read(p+8,'<B')[0], o.read(p+12,'<B')[0], *o.read(p+14,'<hh')]
        return out

    def stuck(self, present, current, queued, other_type, priority):
        self.reset(); o = self.o
        o.call(0x4B1490, P if present else 0, this=A)
        self.abstract(current, priority)
        if current != -1: o.write(INTEL+0x34+8, '<I', ABSTRACT)
        o.write(INTEL+0x70, '<i', queued)
        out = [o.read(A+4,'<i')[0], o.read(A+8,'<B')[0], IDS[o.read(A+12,'<I')[0]], o.call(0x4B1600,this=A)]
        # Separate current-event input from the other event of TakesPriorityOver.
        other = ABSTRACT+0x100
        o.write(other,'<Iii',VTABLE,other_type,priority)
        out += [o.call(0x4B15B0,other,this=A)&255]
        o.call(0x4B1520,this=A)
        assert o.read(P+0x24,'<I')[0] == 0
        return out

    def affects_stuck(self, standing, state):
        self.reset(); o = self.o
        o.call(0x4B1490, 0, this=A)
        o.write(P+0x46C,'<B',standing)
        o.write(INTEL+0x272,'<H',state)
        return o.call(0x4B1580,P,this=A)&255

    def damage_affects(self, event_vehicle, inflictor, state, in_vehicle, current_vehicle, passenger, driver):
        self.reset(); o = self.o
        vehicle = [0,V,V2][current_vehicle]
        o.call(0x4B18D0,V if event_vehicle else 0,E if inflictor else 0,0,this=A)
        o.write(P+0x530,'<i',state); o.write(P+0x46C,'<I',in_vehicle<<8)
        o.write(P+0x58C,'<I',vehicle)
        if vehicle:
            o.write(vehicle+0x460,'<I',OTHER if driver else 0)
            if passenger: o.write(vehicle+0x464,'<I',P)
        result = o.call(0x4B1A00,P,this=A)&255
        o.call(0x4B1990,this=A)
        return result

    def collision_snapshot(self, p):
        o = self.o
        return [o.read(p+4,'<i')[0], o.read(p+8,'<B')[0], *o.read(p+12,'<HhI'), IDS[o.read(p+20,'<I')[0]], *o.read(p+24,'<6I'), *o.read(p+48,'<bb')]

    def collision(self, allocated, piece, move, evade, walk, present, xyz):
        self.reset(); o = self.o
        o.write(VECTOR,'<6I',*xyz)
        o.call(0x4AC840,piece,xyz[0],V if present else 0,VECTOR,VECTOR+12,move,evade,this=A)
        o.write(A+49,'<b',walk); o.write(A+4,'<i',1234); o.write(A+8,'<B',1)
        self.allocated = allocated
        p = o.call(0x4B6BC0,this=A)
        out = [int(p != 0)]
        if p:
            out += self.collision_snapshot(p)
            o.call(0x4AC920,this=p)
        out += self.collision_snapshot(A)
        o.call(0x4AC920,this=A)
        assert o.read(V+0x24,'<I')[0] == 0
        return out

    def damage(self, present, entity_type, ped_type, driver, player, victim_type, queue, matrix, seed):
        self.reset(); o = self.o
        drivers = [0,PLAYER,OTHER]
        o.call(0x4B18D0,V,E if present else 0,0,this=A)
        o.write(E+0x36,'<B',entity_type)
        o.write(E+0x598,'<i',ped_type)
        o.write(E+0x460,'<I',drivers[driver])
        o.write(0xB7CD98,'<I',PLAYER if player else 0)
        o.write(P+0x598,'<i',victim_type)
        xyz = [bits(seed+0.125), bits(-seed-0.25), bits(-0.)]
        o.write(E+4,'<3I',*xyz)
        if matrix:
            o.write(E+0x14,'<I',MATRIX); o.write(MATRIX+0x30,'<3I',*xyz)
        o.write(0xB7CB84,'<I',seed+100)
        if queue == 1:
            o.write(WANTED+0x34,'<III3IBB',8,P,1,0,0,0,1,1)
        elif queue == 2:
            for i in range(16): o.write(WANTED+0x34+28*i,'<III3IBB',1,100+i,1,0,0,0,0,0)
        out = [IDS[o.call(0x4B1A70,this=A)], o.call(0x4B1A90,this=A)&255]
        o.call(0x4B50B0,P,this=A)
        for i in range(16):
            t, identity, time, x, y, z, reported, ignored = o.read(WANTED+0x34+28*i,'<III3IBB')
            out += [t,7 if identity == P else identity,time,x,y,z,reported,ignored]
        o.call(0x4B1990,this=A)
        return out


def main():
    args = oracle_arguments(__doc__,seed=53); r = Runner(args.exe)
    with Fixture(args.fixture) as f:
        for allocated in (0,1): f.emit('S',allocated,*r.special(allocated))
        for standing,state in product((0,1),(0,1,2,0x8000,0xFFFF)):
            f.emit('A',standing,state,r.affects_stuck(standing,state))
        for values in product((0,1),(-1,42,93),(-1,0,1,2,0x7FFFFFFF),(42,93),(62,63,64,73,74,75,76)):
            f.emit('T',*values,*r.stuck(*values))
        for values in product((0,1),(0,1),(0,54,55),(0,1),(0,1,2),(0,1),(0,1)):
            f.emit('V',*values,r.damage_affects(*values))
        for i,move in enumerate((-129,-128,-1,0,127,128,255,256)):
            xyz = [bits(v) for v in (i+0.25,-i-0.5,-0.,12.5,0.,-33.)]
            for allocated,present in product((0,1),(0,1)):
                values = (allocated, (i*9973)&0xFFFF, move, -i-1, i-4, present)
                f.emit('C',*values,*xyz,*r.collision(*values,xyz))
        sources = [(0,0,0,0,1),(1,1,0,0,1)]
        sources += [(1,3,p,0,1) for p in (-1,0,1,2,6)]
        sources += [(1,2,0,d,p) for d,p in product((0,1,2),(0,1))]
        for seed,(source,victim,queue,matrix) in enumerate(product(sources,(0,6,7),(0,1,2),(0,1))):
            values = (*source,victim,queue,matrix,seed)
            f.emit('D',*values,*r.damage(*values))

if __name__ == '__main__': main()
