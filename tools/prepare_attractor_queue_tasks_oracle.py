"""Attractor queue/pending-task ownership and arrival: original executable bodies.
Uses synthetic preallocated vectors, real placement/math and task constructors.
Virtual departure dispatch, task deletion, allocation and entity cleanup are serviced.
"""
import random
from exe_oracle import ExeOracle,Fixture,bits,oracle_arguments,s32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
A,ATTRACTED,ARRIVED,PAIRS,PENDING,TASKS,VT,CODE = (0x2010000,0x2020000,0x2030000,0x2040000,0x2050000,0x2060000,0x2070000,0x2080000)
GLOBAL=0xC09860
CTORS=[0x66B640,0x6326F0,0x6331A0,0x6325F0]
TV=[0x86FF3C,0x86E134,0x86E258,0x86E108]
def ptr(h): return TASKS+128*h if h else 0
def handle(p): return (p-TASKS)//128 if p else 0

def main():
    args=oracle_arguments(__doc__);o=ExeOracle(args.exe);events=[];created=[];seed=0;fail=0;kind=0;current_ped=0;next_task=100;departure=False;mutate=False
    def vector(header,base,values,width=4):
        o.write(header,'<3I',base,base+len(values)*width,base+256*width)
        for i,v in enumerate(values):
            if width==4: o.write(base+4*i,'<I',v)
            else: o.write(base+20*i,'<IIiiB',v[0],ptr(v[1]),v[2],v[3],v[4])
    def values(header):
        begin,end=o.read(header,'<2I');return list(o.read(begin,'<'+'I'*((end-begin)//4))) if begin and end!=begin else []
    def pairs():
        begin,end=o.read(A+0x30,'<2I');result=[]
        for i in range((end-begin)//20 if begin else 0):
            ped,t,slot,match,used=o.read(begin+20*i,'<4IB');result.append([ped,handle(t),s32(slot),s32(match),used])
        return result
    def snapshot():
        at,ar,ps,pe=values(A+0x10),values(A+0x20),pairs(),list(map(handle,values(GLOBAL)))
        return [*o.read(A+8,'<I'),len(at),*at,len(ar),*ar,len(ps),*[x for p in ps for x in p],len(pe),*pe]
    def clean(oracle,arg):
        assert arg(0)==A+8;events.extend([1,*snapshot()])
    def delete(oracle,arg):
        assert arg(0)==1
        h=handle(oracle.uc.reg_read(UC_X86_REG_ECX));ps=pairs();index=next(i for i,p in enumerate(ps) if p[0]==current_ped)
        events.extend([2,h,index,*snapshot()])
        if mutate:
            base=o.read(A+0x30,'<I')[0]+20*index;o.write(base,'<4IB',77,0,321,0x1234,1)
    def alloc(oracle,arg):
        nonlocal next_task
        size=arg(0);k={44:0,16:1,36:2,20:3}[size];h=next_task;next_task+=1
        events.extend([3,k,h]);o.zero(ptr(h),128)
        return 0 if fail&(1<<k) else ptr(h)
    def ctor(uc,address,size,user):
        sp=uc.reg_read(UC_X86_REG_ESP);h=handle(uc.reg_read(UC_X86_REG_ECX));k=CTORS.index(address)
        assert o.read(sp+4,'<I')[0]==A
        slot=move=0;v=[0]*3;heading=time=0
        if k==0:
            p,heading,time,slot,move=o.read(sp+8,'<5I');v=list(o.read(p,'<3I'))
        elif k==3: slot=o.read(sp+8,'<I')[0]
        events.extend([4,h,k,s32(slot),s32(move),*v,heading,time]);created.append((h,k))
    def rand(oracle,arg):
        nonlocal seed
        seed=(seed*214013+2531011)&0xFFFFFFFF;return (seed>>16)&32767
    def set_ped(uc,a,z,u):
        nonlocal current_ped
        current_ped=o.read(uc.reg_read(UC_X86_REG_ESP)+4,'<I')[0]
    def depart(oracle,arg): events.extend([5,arg(0),*snapshot()]);return int(departure)
    o.service(0x571A00,clean,pop=4);o.service(0x8214BD,lambda oracle,arg:None);o.service(CODE,delete,pop=4);o.service(0x61A5A0,alloc);o.service(0x821B1E,rand)
    o.service(CODE+16,depart,pop=4);o.uc.mem_write(CODE+32,b'\x8b\x81\x80\x00\x00\x00\xc3')
    o.write(VT,'<6I',CODE+32,0x5EC410,0x5EB530,0x5EA110,0x5EA1C0,CODE+16)
    for k,vtable in enumerate(TV): o.service(o.read(vtable,'<I')[0],delete,pop=4)
    for address in CTORS: o.uc.hook_add(UC_HOOK_CODE,ctor,begin=address,end=address)
    o.uc.hook_add(UC_HOOK_CODE,set_ped,begin=0x5EECA0,end=0x5EECA0)
    for address,code in [(0x5EB530,6),(0x5E9680,6),(0x5EA110,7),(0x5EA1C0,8)]:
        def log(uc,a,z,u,c=code): events.extend([c,*o.read(uc.reg_read(UC_X86_REG_ESP)+4,'<i')])
        o.uc.hook_add(UC_HOOK_CODE,log,begin=address,end=address)
    o.uc.hook_add(UC_HOOK_CODE,lambda uc,a,z,u:events.append(9),begin=CODE+32,end=CODE+32)
    rng=random.Random(args.seed)
    with Fixture(args.fixture) as f:
        for case in range(512):
            at=[rng.randrange(1,6) for _ in range(case%6)];ar=[rng.randrange(1,6) for _ in range((case//6)%6)]
            ps=[[rng.randrange(1,6),i+1 if i%3 else 0,rng.randrange(-3,4),rng.getrandbits(31),rng.randrange(2)] for i in range(case%6)]
            pending=[rng.randrange(8) for _ in range((case//3)%8)];ped=case%7;new=7 if case%2 else 0
            entity=case%2;typ=[0,7,4][case%3];shelter_head=typ==4;fail=case%16;departure=case%2!=0;mutate=case%3==0
            initial_seed=rng.getrandbits(32);params=[bits(x) for x in [1.25,-2.5,3.75,1,0,0,0,1,0,1.5,2345.0,12.0,0.2,0.1]]
            prefix=[ped,new,entity,typ,fail,int(departure),int(mutate),initial_seed,*params,len(at),*at,len(ar),*ar,len(ps),*[x for p in ps for x in p],len(pending),*pending]
            for tag,address in [('T',0x5EB5B0),('G',0x5EC500),('S',0x5EECA0),('R',0x5EC5B0),('A',0x5EEF80),('D',0x5EC410)]:
                o.zero(A,256);o.write(A,'<I',VT);o.write(A+4,'<I',1);o.write(A+8,'<I',entity);o.write(A+0x80,'<i',typ)
                vector(A+0x10,ATTRACTED,at);vector(A+0x20,ARRIVED,ar);vector(A+0x30,PAIRS,ps,20);vector(GLOBAL,PENDING,list(map(ptr,pending)))
                o.write(A+0x5C,'<9I',*params[:9]);o.write(A+0x40,'<3I',*params[9:12]);o.write(A+0x54,'<2I',*params[12:]);o.write(VT+8,'<I',0x5E9680 if shelter_head else 0x5EB530)
                for h in range(1,8): o.write(ptr(h),'<I',VT+0x100)
                o.write(VT+0x100,'<I',CODE);events.clear();created.clear();seed=initial_seed;next_task=100;current_ped=ped
                callargs=[] if tag in ['T','D'] else [ped,ptr(new)] if tag=='S' else [ped]
                value=o.call(address,*callargs,this=A)
                if tag=='G': value=handle(value)
                if tag in ['R','A']: value &=255
                if tag in ['S','D']: value=0
                output=[value,*snapshot(),seed,len(created)]
                for h,k in created:
                    parent,sub,owner=o.read(ptr(h)+4,'<3I');assert owner==A
                    payload=list(o.read(ptr(h)+0x10,'<7I')) if k==0 else [0]*7
                    if k==3: payload[5]=o.read(ptr(h)+0x10,'<I')[0]
                    if k==2: assert o.read(ptr(h)+0x10,'<IB3x3I')==(0,0,0,0,0)
                    output += [h,k,parent,sub,*payload]
                f.emit(tag,*prefix,*output,len(events),*events)

if __name__=='__main__': main()
