"""CSetPieces dispatch/storage, vehicle scanner wrapper and Wanted boundaries.

Synthetic state only. The original CSetPiece::Update executes with a recent activation
so it returns without spawning. Its calls are traced, never replaced. Scanner world
queries and entity reference ownership use the same boundary as PedList (ADR 0202).
"""
import random
import struct
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX

COUNT, DEBUG, PIECES = 0xA957FC, 0xA957F8, 0xA95818
PED, SCANNER, VEHICLE, OLD, WANTED = (0x2010000, 0x2020000, 0x2030000, 0x2040000, 0x2050000)


def main():
    args = oracle_arguments(__doc__)
    o = ExeOracle(args.exe)
    # Skip only the protection helper's unsupported push ss/pop ss.
    o.skip(0xCB73F2, 2)
    rng = random.Random(args.seed)
    events, updates, buffers = [], [], []
    partial_size = None
    o.uc.hook_add(UC_HOOK_CODE, lambda uc,a,s,d: updates.append((uc.reg_read(UC_X86_REG_ECX)-PIECES)//32),
                      begin=0x499A80, end=0x499A80)

    def scan(oracle, arg):
        assert arg(0) == 0 and arg(1) == PED
        events.append(1)
        # Host world query: deliberately replaces closest to prove post-scan cleanup.
        oracle.write(SCANNER+0x4C, '<I', OLD)
    def clean(oracle, arg):
        assert arg(0) == SCANNER+0x4C
        events.extend([2, handle(oracle.uc.reg_read(UC_X86_REG_ECX))])
    def register(oracle, arg):
        assert arg(0) == SCANNER+0x4C
        events.extend([3, handle(oracle.uc.reg_read(UC_X86_REG_ECX))])
    def save(oracle, arg):
        buffers.append(bytes(oracle.uc.mem_read(arg(0), arg(1))))
        return 0 # native wrapper ignores a failed storage return
    def load(oracle, arg):
        data = buffers.pop(0)
        assert len(data) == arg(1)
        if partial_size is None:
            oracle.uc.mem_write(arg(0), data)
        elif len(data) != 4:
            oracle.uc.mem_write(arg(0), data[:partial_size])
        return 0
    def handle(ptr):
        return {0:0, VEHICLE:1, OLD:2}[ptr]
    o.service(0x5FFA20, scan, pop=8)
    o.service(0x571A00, clean, pop=4)
    o.service(0x571B70, register, pop=4)
    o.service(0x5D1270, save)
    o.service(0x5D1300, load)
    with Fixture(args.fixture) as f:
        initial = bytes([0xA5])*6720
        for count in [0,1,209,210]:
            o.uc.mem_write(PIECES, initial)
            o.write(COUNT, '<i', count)
            o.write(DEBUG, '<B', 1)
            o.call(0x4994F0)
            f.emit('I', count, *o.read(COUNT, '<i'), *o.read(DEBUG, '<B'), *o.uc.mem_read(PIECES, 6720))
        special = [0.0, -0.0, 0.249, -0.249, 8191.75, 8192.0, -8192.25,
                   65536.75, -65536.75, float('nan'), float('inf'), -float('inf'), 2.0**63]
        for i in range(500):
            count = [0,1,209,210][i%4]
            c = [rng.choice(special) if i < 160 else rng.uniform(-20000,20000) for _ in range(12)]
            c = [struct.unpack('<f',struct.pack('<f',x))[0] for x in c]
            kind = rng.randrange(256)
            o.uc.mem_write(PIECES, initial)
            o.write(COUNT, '<i', count)
            o.call(0x499500, kind, *map(bits,c))
            index = min(count,209)
            f.emit('A', count, kind, *map(bits,c), *o.read(COUNT,'<i'), *o.uc.mem_read(PIECES+index*32,32))
        for count in [0,1,2,7,8,9,15,17,209,210]:
            for frame in list(range(16))+[0xFFFFFFFF]:
                updates.clear()
                o.zero(PIECES,6720)
                for i in range(210): o.write(PIECES+i*32,'<I',1)
                o.write(COUNT,'<i',count)
                o.write(0xB7CB4C,'<I',frame)
                o.write(0xB7CB84,'<I',0)
                o.call(0x49AA00)
                f.emit('U',count,frame,len(updates),*updates)
        for i in range(8):
            count = [0,1,17,210][i%4]
            data = rng.randbytes(6720)
            o.write(COUNT,'<i',count)
            o.uc.mem_write(PIECES,data)
            buffers.clear()
            result = o.call(0x5D3C70)&255
            f.emit('S',count,result,len(buffers),*(len(b) for b in buffers),*b''.join(buffers))
            # Keep the buffers produced by the exe; load them into unrelated state.
            o.zero(PIECES,6720)
            o.write(COUNT,'<i',0)
            o.write(DEBUG,'<B',1)
            result = o.call(0x5D3CA0)&255
            f.emit('L',count,result,*o.read(COUNT,'<i'),*o.read(DEBUG,'<B'),*o.uc.mem_read(PIECES,6720))
        for limit in [0,1,7,6719]:
            o.uc.mem_write(PIECES, initial)
            o.write(COUNT,'<i',17)
            o.write(DEBUG,'<B',1)
            buffers[:] = [struct.pack('<i',210),rng.randbytes(6720)]
            partial_size = limit
            result = o.call(0x5D3CA0)&255
            f.emit('F',limit,result,*o.read(COUNT,'<i'),*o.read(DEBUG,'<B'),*o.uc.mem_read(PIECES,6720))
        partial_size = None
        for state in [0,1,53,54,55,56]:
            for vehicle in [0,1]:
                for in_vehicle in [0,1]:
                    for created in [0,1,2,3]:
                        for closest in [0,1,2]:
                            events.clear()
                            o.zero(PED,0x800)
                            o.zero(SCANNER,0x100)
                            ptr = [0,VEHICLE,OLD][closest]
                            o.write(PED+0x530,'<I',state)
                            o.write(PED+0x58C,'<I',VEHICLE if vehicle else 0)
                            o.write(PED+0x46C,'<I',in_vehicle*256)
                            o.write(PED+0x484,'<B',created)
                            o.write(SCANNER+0x4C,'<I',ptr)
                            o.call(0x5FFE60,PED,this=SCANNER)
                            f.emit('V',state,vehicle,in_vehicle,created,closest,
                                   handle(o.read(SCANNER+0x4C,'<I')[0]),len(events),*events)
        for level in [-2147483648,-1,0,1,2,3,4,6,2147483647]:
            o.write(WANTED+0x2C,'<i',level)
            f.emit('W',level,o.call(0x561F30,this=WANTED)&255)
        # RET must preserve the pursuit state, including count and handles.
        for count in [0,1,10,255]:
            o.write(WANTED+0x18,'<B',count)
            o.write(WANTED+0x1F4,'<10I',*range(1,11))
            o.call(0x561FD0,this=WANTED)
            f.emit('P',count,*o.read(WANTED+0x18,'<B'),*o.read(WANTED+0x1F4,'<10I'))
        for leave in [0,1]:
            o.uc.mem_write(WANTED, bytes([0x11])*0x2A0)
            o.write(WANTED+0x298,'<B',leave)
            o.call(0x562400,this=WANTED)
            f.emit('R',leave,*o.read(WANTED+0x298,'<B'),*o.read(WANTED+0x18,'<B'),
                   *o.read(WANTED+0x1F4,'<10I'),*o.read(WANTED,'<I'),*o.read(WANTED+0x2C,'<i'),
                   *o.read(WANTED+0x20,'<2I'),*o.read(WANTED+0x34,'<6I'))

if __name__ == '__main__':
    main()


