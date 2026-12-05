"""Nine ScreamInCarThenLeave functions in the reviewed EXE, including real child factories.

Drive, LeaveCarAndFlee and WanderStandard constructors execute, as do mission lookup
and CanPedStepOutCar/CanPedJumpOutCar. Services replace only task allocation/reference
ownership, child virtual metadata/abort/delete, task-manager delivery, speech and CRT RNG.
"""
import random
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments, s32

TASK = ExeOracle.DATA
CHILD, ALT, NEW = TASK+0x1000, TASK+0x1100, TASK+0x2000
VEHICLES = [TASK+0x10000, TASK+0x12000]
PED, EVENT, PARENT, INTEL = TASK+0x20000, TASK+0x21000, TASK+0x22000, TASK+0x23000
VT, TYPE, ABORT, DELETE = TASK+0x30000, TASK+0x31000, TASK+0x31010, TASK+0x31020
ADDRESSES = [0x63C240, 0x63C2B0, 0x63C2C0, 0x63C320, 0x63DBB0,
             0x642510, 0x6442D0, 0x644320, 0x644360]
POINTERS = {0:0, 1:TASK, 2:CHILD, 3:ALT, 4:NEW, 5:VEHICLES[0],
            6:VEHICLES[1], 7:PED, 8:EVENT, 9:PARENT}
IDS = {p:i for i,p in POINTERS.items()}


def state(o, p):
    return [IDS[o.read(p+4, '<I')[0]], IDS[o.read(p+8, '<I')[0]],
            IDS[o.read(p+12, '<I')[0]], o.read(p+16, '<i')[0],
            *o.read(p+20, '<II'), *o.read(p+28, '<BB')]


class World:
    def __init__(self, exe):
        self.o = o = ExeOracle(exe)
        o.service(0x61A5A0, self.allocate)
        o.service(0x571B70, self.register, pop=4)
        o.service(0x571A00, self.clean, pop=4)
        o.service(TYPE, self.kind)
        o.service(ABORT, self.abort, pop=12)
        o.service(DELETE, self.delete, pop=4)
        o.service(0x821B1E, self.random)
        o.service(0x681AF0, self.set_task, pop=12)
        o.service(0x5EFFE0, self.say, pop=24)
        for address, callback in [(0x464D50,self.mission), (0x63C340,self.drive),
                                  (0x63BF90,self.flee), (0x673D00,self.wander),
                                  (0x6D1F30,self.step), (0x6D2030,self.jump)]:
            o.uc.hook_add(UC_HOOK_CODE, callback, begin=address, end=address)

    def arg(self, n):
        return self.o.read(self.o.uc.reg_read(UC_X86_REG_ESP)+4+4*n, '<I')[0]

    def owner(self, field):
        if TASK <= field < TASK+32:
            return 1
        assert NEW <= field < NEW+96
        return 4

    def allocate(self, o, arg):
        self.size = arg(0)
        self.trace.extend([1,self.size])
        if self.flags & 2:
            o.write(TASK+12, '<Ii', VEHICLES[1], -123)
        self.allocated = not (self.flags & 1)
        return NEW if self.allocated else 0

    def register(self, o, arg):
        owner = self.owner(arg(0))
        self.trace.extend([2,IDS[o.uc.reg_read(UC_X86_REG_ECX)],owner])
        if self.flags & 32 and (owner == 1 or self.size == 32):
            o.write(POINTERS[owner]+12, '<Ii', VEHICLES[1], -7)

    def clean(self, o, arg):
        self.trace.extend([3,IDS[o.uc.reg_read(UC_X86_REG_ECX)],self.owner(arg(0))])
        if self.flags & 4:
            o.write(TASK+8, '<I', ALT)

    def kind(self, o, arg):
        self.trace.extend([4,IDS[o.uc.reg_read(UC_X86_REG_ECX)],self.child_kind])
        if self.flags & 8:
            o.write(TASK+8, '<I', ALT)
        return self.child_kind

    def abort(self, o, arg):
        self.trace.extend([5,IDS[o.uc.reg_read(UC_X86_REG_ECX)],IDS[arg(0)],s32(arg(1)),IDS[arg(2)]])
        return self.abort_result

    def delete(self, o, arg):
        self.trace.extend([6,IDS[o.uc.reg_read(UC_X86_REG_ECX)],arg(0)])

    def random(self, o, arg):
        self.trace.extend([7,self.roll])
        return self.roll

    def set_task(self, o, arg):
        assert o.uc.reg_read(UC_X86_REG_ECX) == INTEL+4
        self.trace.extend([8,7,IDS[arg(0)],arg(1),arg(2)])

    def say(self, o, arg):
        self.trace.extend([9,IDS[o.uc.reg_read(UC_X86_REG_ECX)],*[arg(i) for i in range(6)]])
        if self.flags & 16:
            o.write(TASK+8, '<I', ALT)
        return 0

    def mission(self, uc, address, size, user):
        answer = (self.mission_mask >> min(self.queries,1)) & 1
        self.queries += 1
        self.trace.extend([10,answer])
        self.o.write(0xA476AC, '<I', 4)
        self.o.write(0xA49964, '<I', answer)

    def drive(self, uc, address, size, user):
        self.trace.extend([11,4,IDS[self.arg(0)],self.arg(1),self.arg(2)])

    def flee(self, uc, address, size, user):
        self.trace.extend([12,4,IDS[self.arg(0)],*self.o.read(self.arg(1),'<III'),
                           s32(self.arg(2)),s32(self.arg(3)),self.arg(4)&255])

    def wander(self, uc, address, size, user):
        self.trace.extend([13,IDS[self.arg(0)]])

    def step(self, uc, address, size, user):
        # Only the parent's call, not the nested step query inside JumpOut.
        if self.o.read(uc.reg_read(UC_X86_REG_ESP),'<I')[0] == 0x6443DE:
            self.trace.extend([14,IDS[uc.reg_read(UC_X86_REG_ECX)],self.arg(0)])

    def jump(self, uc, address, size, user):
        self.trace.extend([15,IDS[uc.reg_read(UC_X86_REG_ECX)],IDS[self.arg(0)]])

    def run(self, inputs):
        o, it = self.o, iter(inputs)
        mode,self.flags,vehicle,door,parent,child,start,interval,started,stopped,now,self.mission_mask,self.roll,self.child_kind,self.abort_result,priority,subtype = [next(it) for _ in range(17)]
        self.trace,self.allocated,self.size,self.queries = [],False,0,0
        o.zero(TASK,0x40000)
        o.write(TASK, '<IIIIiIIBB',0x86E8D8,POINTERS[parent],POINTERS[child],POINTERS[vehicle],door,start,interval,started,stopped)
        for p in [CHILD,ALT]:
            o.write(p,'<I',VT)
        o.write(VT,'<I',DELETE)
        o.write(VT+0x10,'<I',TYPE)
        o.write(VT+0x18,'<I',ABORT)
        o.write(PED+0x47C,'<I',INTEL)
        o.write(PED+0x598,'<i',4) # Real standard wander factory, not other subclasses.
        o.write(0xB7CB84,'<I',now)
        for p in VEHICLES:
            driver,typ,sub,up,x,y,z,tx,ty,tz,collision,step,passenger,px,py,pz = [next(it) for _ in range(16)]
            matrix = p+0x900
            o.write(p,'<I',0x871120)
            o.write(p+0x14,'<I',matrix)
            o.write(matrix+0x20,'<III',0,0,up)
            o.write(matrix+0x30,'<III',px,py,pz)
            o.write(p+0x44,'<IIIIII',x,y,z,tx,ty,tz)
            o.write(p+0x3C,'<I',collision)
            o.write(p+0x460,'<I',PED if driver else 0)
            o.write(p+0x464,'<I',PED if passenger == 1 else EVENT if passenger == 2 else 0)
            o.write(p+0x590,'<II',typ,sub)
            o.write(0xB7CB5C,'<I',step)
        assert list(it) == []
        args = [POINTERS[vehicle],door] if mode == 0 else [PED,priority,EVENT] if mode == 3 else [subtype,PED] if mode == 5 else [PED] if mode >= 6 else []
        result = o.call(ADDRESSES[mode],*args,this=TASK)
        result = 0 if mode in [0,2] else result & 255 if mode == 3 else result if mode == 1 else IDS[result]
        output = [result,*state(o,TASK),len(self.trace),*self.trace,int(self.allocated)]
        if mode == 4 and self.allocated:
            output.extend(state(o,NEW))
        for p in VEHICLES:
            output.extend(o.read(p+0x44,'<IIIIII'))
        return output


def cases(seed):
    r = random.Random(seed)
    for n in range(2304):
        mode = n % 9
        flags = r.randrange(64)
        now = r.choice([0,1,4999,5000,0xFFFFFFFF,r.getrandbits(32)])
        start = r.choice([now,(now-5000)&0xFFFFFFFF,(now-5001)&0xFFFFFFFF,r.getrandbits(32)])
        interval = r.choice([0,1,5000,0x7FFFFFFF,0xFFFFFFFF])
        subtype = r.choice([706,709,1302,200,-1])
        vehicle = r.choice([0,5,6]) if mode in [0,1,2,3,4,8] else r.choice([5,6])
        header = [mode,flags,vehicle,r.choice([-1,0,8,11,-2147483648,2147483647]),9,r.choice([2,3]),
                  start,interval,r.randrange(2),r.randrange(2),now,r.randrange(4),
                  r.choice([0,1,511,512,513,1023,1024,32767,r.randrange(32768)]),
                  r.choice([706,709,200,1302]),r.randrange(2),r.choice([-1,0,1,2,3,256]),subtype]
        vehicles = []
        step = bits(r.choice([0.25,1.,1.6666666]))
        for _ in range(2):
            vehicles.extend([r.randrange(2),r.choice([0,0,9,5]),r.choice([0,0,2,3,4]),bits(r.choice([1.,0.3,0.1,-0.1,-1.])),
                             *[bits(r.choice([0.,0.005,0.02,0.3,0.6])) for _ in range(3)],
                             *[bits(r.choice([0.,0.01,0.03])) for _ in range(3)],
                             r.choice([now,(now-999)&0xFFFFFFFF,0]),step,r.randrange(3),
                             *[bits(r.uniform(-500.,500.)) for _ in range(3)]])
        yield header+vehicles

    # Directed deadline/resume/driver/exit matrix. Speeds exercise step, panic,
    # jump, and already absent vehicle; wrap uses the original unsigned sum.
    base = header+vehicles
    for n in range(512):
        c = base.copy()
        start = 1000 if n & 1 else 0xFFFFFF00
        now = (start+5000+[-1,0,1][n % 3]) & 0xFFFFFFFF
        c[:17] = [8, (8 if n & 8 else 0)+(16 if n & 16 else 0), 0 if n % 7 == 0 else 5,
                  11,9,2,start,5000,0 if n % 11 == 0 else 1,1 if n & 2 else 0,
                  now,0,[511,512,513,1536][n % 4],709,1,2,706]
        for i in range(2):
            c[17+i*16:33+i*16] = [0 if n & 4 else 1,0,0,bits(1.),
                                   bits([0.,0.02,0.3,0.6][(n//4) % 4]),0,0,0,0,0,
                                   now,bits(1.),0,bits(1.),bits(2.),bits(3.)]
        yield c
    for n in range(128):
        c = base.copy()
        c[:17] = [5,n % 64,5,11,9,2,123,456,1,1,7000,n % 4,
                  [511,512,513,1023,1024,1536,1537,32767][(n//4) % 8],709,0,2,706]
        yield c

    # Isolate a speech callback changing child 2 to 3, without an earlier
    # virtual GetTaskType callback already making the same change.
    for n in range(64):
        c = base.copy()
        c[:17] = [8,16 if n & 1 else 0,5,11,9,2,1000,5000,1,0,
                  6000 if n & 2 else 5999,0,512,709,1,2,706]
        for i in range(2):
            c[17+i*16:33+i*16] = [1,0,0,bits(1.),bits(0.02),0,0,0,0,0,
                                   0,bits(1.),0,bits(1.),bits(2.),bits(3.)]
        yield c


def main():
    args = oracle_arguments(__doc__,seed=323)
    world = World(args.exe)
    with Fixture(args.fixture) as fixture:
        for inputs in cases(args.seed):
            fixture.emit('C',*inputs,*world.run(inputs))


if __name__ == '__main__':
    main()
