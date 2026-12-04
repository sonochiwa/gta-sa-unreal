"""SitIdle/Slide lifecycle, real native constructors/clones/animation abort; x87 PC=24."""
import random
from exe_oracle import ExeOracle, Fixture, oracle_arguments, s32
from unicorn import UC_HOOK_CODE

SRC, DST, POS, NAME, BLOCK, PED, ANIM = [ExeOracle.DATA + n for n in (0x1000,0x2000,0x3000,0x4000,0x4100,0x5000,0x6000)]


def name_hash(o, at):
    value = 2166136261
    for b in bytes(o.uc.mem_read(at, 24)):
        if not b: break
        value = ((value ^ b) * 16777619) & 0xFFFFFFFF
    return value


def main():
    args = oracle_arguments(__doc__, seed=228)
    o, rng = ExeOracle(args.exe), random.Random(args.seed)
    allow, size, abort_calls = True, 0, 0
    def allocate(oracle, arg):
        assert arg(0) == size
        return DST if allow else 0
    o.service(0x61A5A0, allocate)
    o.service(0x4D3940, lambda oracle, arg: 0)  # animation block resource lookup: absent
    def observe(uc, at, n, data):
        nonlocal abort_calls
        abort_calls += 1
    o.uc.hook_add(UC_HOOK_CODE, observe, begin=0x61A790, end=0x61A790)
    with Fixture(args.fixture) as f:
        for i in range(512):
            clone, allow = bool(i & 1), bool(i & 2)
            duration = [0,-1,1,-2147483648,2147483647][i%5] if i<64 else s32(rng.getrandbits(32))
            step, parent, anim = bool(i&4), bool(i&8), bool(i&16)
            start, interval = rng.getrandbits(32), rng.getrandbits(32)
            started, stopped = (i>>5)&1, (i>>6)&1
            o.uc.mem_write(SRC, rng.randbytes(64)); o.uc.mem_write(DST,rng.randbytes(64))
            o.write(SRC,'<II',0x86DF18,PED if parent else 0)
            o.write(SRC+8,'<B',int(step)); o.write(SRC+0xC,'<iI',duration,ANIM if anim else 0)
            o.write(SRC+0x14,'<IIBB',start,interval,started,stopped)
            before=bytes(o.uc.mem_read(SRC,64)); size=32
            result=o.call(0x636280,this=SRC) if clone else o.call(0x631160,duration,int(step),this=SRC)
            at=DST if clone else SRC
            present=int(result!=0)
            out=[o.call(0x6311A0,this=at), int(o.read(at+4,'<I')[0]!=0),o.read(at+8,'<B')[0],
                 *o.read(at+0xC,'<iI'),*o.read(at+0x14,'<IIBB')] if present else [0]*9
            if present: out[4]=int(out[4]!=0)
            if clone: assert bytes(o.uc.mem_read(SRC,64))==before
            f.emit('S',int(clone),int(allow),duration,int(step),int(parent),int(anim),start,interval,started,stopped,present,*out)
        for i in range(1024):
            mode=i%4; clone=mode>=2; named=bool(mode&1); allow=bool(i&4)
            values=[rng.getrandbits(32) for _ in range(5)]
            # Float state is copied, never evaluated: include all IEEE bit patterns.
            flags,blend,time=rng.getrandbits(32),rng.getrandbits(32),s32(rng.getrandbits(32))
            seq=bool(i&8); source_end=rng.getrandbits(32); prior_end=source_end^0xA5A5A5A5
            source_first=bool(i&16)
            o.uc.mem_write(SRC,rng.randbytes(0x100)); o.uc.mem_write(DST,rng.randbytes(0x100))
            o.write(SRC,'<II',0x86FFEC,PED)
            o.write(SRC+8,'<IB',ANIM,0x10 if seq else 0)
            o.write(SRC+0x38,'<I',blend);o.write(SRC+0x40,'<i',time);o.write(SRC+0x5C,'<I',flags)
            o.write(SRC+0x64,'<IIIII',*values)
            o.write(SRC+0x78,'<B',0xFC|int(source_first)|(2 if named else 0))
            o.write(SRC+0x7C,'<I',source_end)
            name=(f'clip_{i:04d}_'+('x'*13 if i&8 else '')).encode()+b'\0';block=f'block_{i%17}'.encode()+b'\0'
            o.uc.mem_write(NAME,name);o.uc.mem_write(BLOCK,block)
            o.uc.mem_write(SRC+0x10,name);o.uc.mem_write(SRC+0x28,block)
            before=bytes(o.uc.mem_read(SRC,0x100)); size=128
            at=DST if clone else SRC
            if clone: o.write(DST+0x7C,'<I',prior_end)
            result=o.call(0x66D300,this=SRC) if clone else 0
            # Position argument is a pointer; initialize before calling constructors.
            if not clone:
                o.write(POS,'<III',*values[:3])
                result=o.call(0x66C450 if named else 0x66C3E0,POS,values[3],values[4],
                    *([NAME,BLOCK,flags,blend,int(seq),time] if named else []),this=SRC)
            present=int(result!=0)
            output=[]
            if present:
                packed=o.read(at+0x78,'<B')[0]
                output=[o.call(0x66C440,this=at),int(o.read(at+4,'<I')[0]!=0),*o.read(at+0x64,'<IIIII'),
                        packed&1,(packed>>1)&1,o.read(at+0x7C,'<I')[0]]
                if named: output += [name_hash(o,at+0x10),name_hash(o,at+0x28),o.read(at+0x5C,'<I')[0],o.read(at+0x38,'<I')[0],o.read(at+0x40,'<i')[0],(o.read(at+0xC,'<B')[0]>>4)&1]
                else: output += [0]*6
                assert o.read(at+8,'<I')[0]==0
                assert o.read(at+0x44,'<IIBB')==(0,0,0,0)
                if not named: assert output[9]==(prior_end if clone else source_end)
            else: output=[0]*16
            if clone: assert bytes(o.uc.mem_read(SRC,0x100))==before
            f.emit('L',mode,int(allow),i,*values,flags,blend,time,int(seq),source_end,prior_end,int(source_first),present,*output)
        for i in range(512):
            running=bool(i&1);exists=bool(i&2);hold=bool(i&4);finished=bool(i&8)
            priority=[-2147483648,-1,0,1,2,2147483647][(i//16)%6]
            delta=rng.getrandbits(32);flags=(rng.getrandbits(16)|0x10)
            o.zero(SRC,0x100);o.zero(ANIM,0x80)
            o.write(SRC+8,'<IB',ANIM if exists else 0,int(finished)|(4 if hold else 0))
            o.write(SRC+0x78,'<B',2 if running else 0)
            o.write(ANIM+0x1C,'<I',delta);o.write(ANIM+0x2E,'<H',flags)
            abort_calls=0
            result=o.call(0x66C4D0,PED,priority,0,this=SRC)&255
            state=o.read(SRC+0xC,'<B')[0]
            f.emit('A',int(running),int(exists),int(hold),int(finished),priority,delta,flags,result,abort_calls,
                   int(o.read(SRC+8,'<I')[0]!=0),state&1,(state>>2)&1,o.read(ANIM+0x1C,'<I')[0],o.read(ANIM+0x2E,'<H')[0])
    print('sit_slide_primitives: 2048 cases; native constructors, clones and animation abort retained')

if __name__=='__main__': main()
