"""Group, fire and collision events: original bodies over synthetic state.
Only allocation, references and host task lookup are serviced. No game content.
"""
import itertools
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX

ROOT,COPY,ENTITY,GROUP,PEDS,INTELS,TASK_A,TASK_S,VT,CODE,V1,V2,GE,BASE = (
    0x2010000,0x2010100,0x2020000,0x2030000,0x2040000,0x2050000,
    0x2060000,0x2060100,0x2070000,0x2071000,0x2080000,0x2080100,0x2090000,0x2090100)
VTABLES=[0x85B7C0,0x859540,0x85B898,0x86E6B0,0x86F878,0x86CC30,0x86D0A0,0x85ACA8]
CTORS={1:0x43E1C0,2:0x4B8300,3:0x63A110,4:0x65DAF0,6:0x608F70,7:0x4ACCF0}
DTORS={1:0x4B2210,4:0x65DC10,6:0x609080,7:0x4ACDD0}

def main():
    args=oracle_arguments(__doc__)
    o=ExeOracle(args.exe);events=[];allocate_ok=True;task_masks=[0]*7
    active_type=secondary_type=-1
    def snapshot(a):
        kind=VTABLES.index(o.read(a,'<I')[0])
        out=[kind,*o.read(a+4,'<i'),*o.read(a+8,'<B')]
        out += list(o.read(a+0xC,'<B'))+list(o.read(a+0xE,'<2h')) if kind in [2,5] else [0]*3
        source=o.read(a+(0x14 if kind==7 else 0xC),'<I')[0] if kind in [0,1,4,6,7] else 0
        assert source in [0,ENTITY]
        out += [int(source!=0),o.read(a+0x10,'<i')[0] if kind==4 else 0]
        out += [*o.read(a+0xC,'<Hh'),*o.read(a+0x10,'<I'),*o.read(a+0x18,'<6I')] if kind==7 else [0]*9
        return out
    def reference(code,oracle,arg):
        address=arg(0);base=ROOT if ROOT<=address<ROOT+128 else COPY
        kind=VTABLES.index(o.read(base,'<I')[0]);assert address==base+(0x14 if kind==7 else 0xC)
        events.extend([code,*snapshot(base)])
    o.service(0x571B70,lambda oracle,arg:reference(1,oracle,arg),pop=4)
    o.service(0x571A00,lambda oracle,arg:reference(2,oracle,arg),pop=4)
    def allocate(oracle,arg):
        assert arg(0)==20
        events.append(3);o.zero(COPY,128)
        return COPY if allocate_ok else 0
    o.service(0x4B5620,allocate)
    def find_task(oracle,arg):
        index=(oracle.uc.reg_read(UC_X86_REG_ECX)-INTELS)//512
        assert 0<=index<7 and arg(0) in [0x2BC,0x2CE]
        events.extend([4,index+1,arg(0)])
        return TASK_A if task_masks[index]&(1 if arg(0)==0x2BC else 2) else 0
    o.service(0x600EE0,find_task,pop=4)
    def active(oracle,arg):
        events.append(5);return TASK_A if active_type!=-1 else 0
    def secondary(oracle,arg):
        assert arg(0)==4
        events.append(6);return TASK_S if secondary_type!=-1 else 0
    o.service(0x681720,active)
    o.service(0x681810,secondary,pop=4)
    o.write(VT+0x10,'<I',CODE);o.uc.mem_write(CODE,b'\x8b\x41\x04\xc3')
    def getter(uc,a,z,u): events.extend([7,*o.read(uc.reg_read(UC_X86_REG_ECX)+4,'<i')])
    o.uc.hook_add(UC_HOOK_CODE,getter,begin=CODE,end=CODE)
    o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u:events.extend([8,1]),begin=0x5E0170,end=0x5E0170)
    o.uc.mem_write(CODE+16,b'\x8b\x41\x04\xc3');o.write(VT+0x104,'<I',CODE+16)
    def emit(f,tag,inputs,outputs): f.emit(tag,*inputs,*outputs,len(events),*events)
    rng=random.Random(args.seed)
    with Fixture(args.fixture) as f:
        for kind in CTORS:
            for source,time,move in itertools.product([0,1],[-2147483648,0,2147483647],[-2147483648,-65537,-32768,-1,0,32767,65535,65536,2147483647] if kind==7 else [0]):
                piece=rng.randrange(65536);impulse=rng.getrandbits(32);vectors=[rng.getrandbits(32) for _ in range(6)]
                o.zero(ROOT,128);o.write(V1,'<3I',*vectors[:3]);o.write(V2,'<3I',*vectors[3:]);events.clear()
                values=[source,time,move,piece,impulse,*vectors]
                callargs=[ENTITY if source else 0]
                if kind in [2,3]: callargs=[]
                elif kind==4: callargs+=[time]
                elif kind==7: callargs=[piece,impulse,ENTITY if source else 0,V1,V2,move]
                o.call(CTORS[kind],*callargs,this=ROOT)
                result=snapshot(ROOT)
                if kind in DTORS: o.call(DTORS[kind],this=ROOT)
                emit(f,'C',[kind,*values],result)
        for allocate_ok in [False,True]:
            o.zero(ROOT,128);o.write(ROOT,'<I',VTABLES[5]);o.write(ROOT+4,'<iB',123,1);o.write(ROOT+0xC,'<B',0);o.write(ROOT+0xE,'<2h',-32768,32767)
            events.clear();result=o.call(0x5FF610,this=ROOT)
            emit(f,'L',[int(allocate_ok)],[int(result!=0),*(snapshot(result) if result else []),*snapshot(ROOT)])
        events.clear();emit(f,'P',[],[o.call(a,this=ROOT) for a in [0x5FF5F0,0x5FF600,0x5FF910]])
        for state in [0,1,53,54,55,56,-1,2147483647]:
            o.write(PEDS+0x530,'<i',state);events.clear()
            emit(f,'A',[state],[o.call(0x4B0EA0,PEDS,this=ROOT)&255])
        for present,persistent,age,state in itertools.product([0,1],[0,1],[-2147483648,-1,0,1,2147483647],[0,54,55]):
            o.call(0x65DAF0,0,123,this=ROOT);o.write(ROOT+4,'<iB',age,persistent);o.write(PEDS+0x530,'<i',state);events.clear()
            emit(f,'V',[present,persistent,age,state],[o.call(0x4B16C0,PEDS if present else 0,this=ROOT)&255])
        for fire,immune,state,active_type,secondary_type in itertools.product([0,1],[0,1],[0,54,55],[-1,0,249,250,251,255],[-1,0,250,254,255,256]):
            o.write(PEDS+0x730,'<I',ENTITY if fire else 0);o.write(PEDS+0x40,'<I',0x80000 if immune else 0);o.write(PEDS+0x530,'<i',state)
            o.write(PEDS+0x47C,'<I',INTELS);o.write(TASK_A,'<Ii',VT,active_type);o.write(TASK_S,'<Ii',VT,secondary_type);events.clear()
            emit(f,'F',[fire,immune,state,active_type,secondary_type],[o.call(0x4B1050,PEDS,this=ROOT)&255])
        for typ in [-1,0,53,54,55,2147483647]:
            o.write(GROUP+0x34,'<I',0 if typ==-1 else GE);o.write(GE+0x10,'<I',BASE);o.write(BASE,'<Ii',VT+0x100,typ);events.clear()
            emit(f,'Q',[typ],[o.call(0x4B1010,GROUP,this=ROOT)&255])
        cases=[]
        for index in range(7):
            for mode in range(6):
                followers=[[0,0,0,0] for _ in range(7)]
                followers[index]=[1,1 if mode in [0,1,2] else 0,1 if mode in [0,2] else 0,1 if mode==3 else 2 if mode==4 else 0]
                cases.append((1 if mode!=2 else 2,followers))
        cases.append((0,[[0,0,0,0] for _ in range(7)]))
        for _ in range(1200): cases.append((rng.randrange(3),[[rng.randrange(2),rng.randrange(3),rng.randrange(2),rng.randrange(4)] for _ in range(7)]))
        for leader,followers in cases:
            o.zero(GROUP,256);o.write(GROUP+8+0x20,'<I',PEDS+7*2048);o.write(PEDS+7*2048+0x58C,'<I',ENTITY+leader*256 if leader else 0)
            inputs=[leader]
            for index,(present,vehicle,inside,mask) in enumerate(followers):
                ped=PEDS+index*2048;intel=INTELS+index*512
                o.write(GROUP+8+4+4*index,'<I',ped if present else 0);o.write(ped+0x58C,'<I',ENTITY+vehicle*256 if vehicle else 0)
                o.write(ped+0x46C,'<I',0x100 if inside else 0);o.write(ped+0x47C,'<I',intel);task_masks[index]=mask
                inputs += [present,vehicle,inside,mask]
            events.clear();emit(f,'G',inputs,[o.call(0x4B0F80,GROUP,this=ROOT)&255])

if __name__=='__main__': main()
