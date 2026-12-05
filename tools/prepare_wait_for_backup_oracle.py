"""Execute WaitForBackup and real child constructors using synthetic world/weapon inputs.
Allocation, reference ownership, child deletion/current type and CRT rand are host services.
Fixture stays in build; no game tables or content are emitted.
"""
import random
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP

T,C,CHILD,SUB,VT=0x2000000,0x2000100,0x2000200,0x2000300,0x2000400
AGG,BACK,ACT,VEH,ALT=0x2010000,0x2011000,0x2012000,0x2013000,0x2014000
DELETE,TYPE=0x20f0000,0x20f0010
PTR={0:0,1:AGG,2:BACK,3:ACT,4:VEH,5:ALT,7:SUB,9:CHILD}
HANDLE={v:k for k,v in PTR.items()}
CONSTRUCTORS={0x48e750:202,0x63b8c0:704,0x667e20:902,0x61f3f0:1020}

def main():
    args=oracle_arguments(__doc__,seed=333)
    o=ExeOracle(args.exe);rng=random.Random(args.seed)
    events=[];seed=1;success=True;mutate=False;clear_reg=False;clear_clean=False;current_type=0
    def state(t):
        parent,child=o.read(t+4,'<2I');distance,aggressor,backup,start,duration=o.read(t+12,'<5I');active,stopped=o.read(t+32,'<2B')
        return [parent,HANDLE[child],HANDLE[aggressor],HANDLE[backup],distance,start,duration,active,stopped]
    def actor_state():return [HANDLE[o.read(ACT+0x58c,'<I')[0]],o.read(ACT+0x55c,'<I')[0],seed,*o.read(0x86fc7c,'<2I')]
    def allocation(_o,arg):
        nonlocal seed
        size=arg(0);events.extend([3,size,*state(T),*actor_state()])
        ret=o.read(o.uc.reg_read(UC_X86_REG_ESP),'<I')[0]
        if mutate:
            o.write(T+16,'<I',0);o.write(ACT+0x58c,'<I',ALT);o.write(0x86fc7c,'<2I',bits(1.25),bits(0.03))
        return (C if ret==0x697760 else CHILD) if success else 0
    def reference(_o,arg):
        ref=arg(0);target=HANDLE[o.read(ref,'<I')[0]]
        # Calls from a child constructor refer to its target; observe without replacing its logic.
        if CHILD<=ref<CHILD+0x80:
            # Class identity is already established before RegisterReference.
            vtable=o.read(CHILD,'<I')[0]
            assert vtable in (0x86e828,0x86d76c)
            kind=704 if vtable==0x86e828 else 1020
            events.extend([6,kind,target]);return
        owner=T if T<=ref<T+0x24 else C
        assert ref in (owner+16,owner+20)
        backup=int(ref==owner+20);events.extend([1,int(owner==C),backup,target,*state(owner)])
        if clear_reg:o.write(ref,'<I',0);o.write(owner+20,'<I',0)
    def cleanup(_o,arg):
        ref=arg(0);owner=T if T<=ref<T+0x24 else C
        assert ref in (owner+16,owner+20)
        events.extend([2,int(owner==C),int(ref==owner+20),HANDLE[o.read(ref,'<I')[0]],*state(owner)])
        if clear_clean:o.write(ref,'<I',0);o.write(owner+20,'<I',0)
    def delete(_o,arg):
        assert arg(0)==1;events.extend([4,*state(T if o.read(T+8,'<I')[0] else C)])
    def rand(_o,_arg):
        nonlocal seed
        seed=(seed*214013+2531011)&0xffffffff;return (seed>>16)&32767
    o.service(0x61a5a0,allocation);o.service(0x571b70,reference,pop=4);o.service(0x571a00,cleanup,pop=4)
    o.service(DELETE,delete,pop=4);o.service(TYPE,lambda _o,_a:current_type);o.service(0x821b1e,rand)
    o.write(VT,'<I',DELETE);o.write(VT+16,'<I',TYPE);o.write(SUB,'<I',VT)
    def observe(uc,address,_size,_user):
        sp=uc.reg_read(UC_X86_REG_ESP);a=lambda n:o.read(sp+4+4*n,'<I')[0]
        kind=CONSTRUCTORS[address];v=[kind,0,0,0,0,0,0,0,0,0,0,0]
        if kind==202:v[2]=a(0)
        elif kind==704:v[1]=HANDLE[a(0)];v[6:10]=[a(1),a(2),a(3)&255,a(4)&255]
        elif kind==902:v[3:6]=[a(0),a(1),a(2)]
        else:
            assert a(1)==a(2)==0
            v[1]=HANDLE[a(0)];v[2]=a(5);v[10]=a(3)&255;v[11]=a(4)&65535
        events.extend([5,*v])
    for address in CONSTRUCTORS:o.uc.hook_add(UC_HOOK_CODE,observe,begin=address,end=address)
    def reset():
        nonlocal seed,success,mutate,clear_reg,clear_clean
        for address in (T,C,CHILD):o.zero(address,0x80)
        for address in (AGG,BACK,ACT,VEH,ALT):o.zero(address,0x800)
        events.clear();seed=1;success=True;mutate=clear_reg=clear_clean=False
        o.write(0x86fc7c,'<2I',bits(0.5),bits(0.2))
    with Fixture(args.fixture) as f:
        for case in range(256):
            reset();aggressor=case%4;backup=(case//4)%4;distance=bits(rng.uniform(-50,50))
            parent=case+1;sub=7 if case%2 else 0;start=rng.getrandbits(32);duration=rng.getrandbits(32)
            active=case%2;stopped=(case//2)%2;clear_reg=case%7==0;clear_clean=case%3==0;success=case%5!=0
            inputs=[aggressor,backup,distance,parent,sub,start,duration,active,stopped,int(clear_reg),int(clear_clean),int(success)]
            o.call(0x697290,PTR[aggressor],PTR[backup],distance,this=T);out=state(T)+[o.call(0x697320,this=T)]
            o.write(T+4,'<2I',parent,PTR[sub]);o.write(T+24,'<2I2B',start,duration,active,stopped)
            out.append(HANDLE[o.call(0x6973a0,ACT,this=T)])
            result=o.call(0x697740,this=T);out.extend([int(bool(result)),*(state(C) if result else [0]*9)])
            if result:o.call(0x697330,this=C)
            o.call(0x697330,this=T)
            out.extend(state(T)+(state(C) if result else [0]*9));f.emit('L',*inputs,*out,len(events),*events)
        # Direct factory, first and every next-state branch. Explicit edge cases are interleaved
        # with random positions, timer wrap, inactive/stopped timers and allocation failures.
        types=[202,704,902,1020,1302,17]
        axes=[(0.,0.),(1.,0.),(-1.,0.),(0.,1.),(0.,-1.),(-0.,-0.),(1.,1.),(-1.,-1.)]
        for case in range(2304):
            reset();op=case%3;current_type=types[(case//3)%6];aggressor=1;backup=0 if case%11==0 else 2
            vehicle=4 if (case//7)%2 else 0;in_vehicle=(case//13)%2
            parent=case+1;sub=7;start=[0,0xffffffff,0xfffffff0,100,1000][(case//17)%5]
            duration=[0,1,20,20000,0xffffffff][(case//19)%5];active=(case//23)%2;stopped=(case//29)%2
            now=[0,1,99,100,120,0xfffffff0,0xffffffff][(case//31)%7]
            fire_type=(case//37)%4;backup_state=[0,53,54,55,56,-1][(case//41)%6]
            success=case%5!=0;mutate=case%7==0;seed=rng.getrandbits(32)
            if case<1152:
                ax,ay=axes[(case//18)%8];actor=[0.,0.,rng.uniform(-100,100)];agg=[ax,ay,0.]
                back=[(case//54)%3,0.,rng.uniform(-100,100)];distance=[-2.,-1.,0.,1.,2.,1.0000001192092896][(case//108)%6]
            else:
                actor=[rng.uniform(-3000,3000) for _ in range(3)];agg=[rng.uniform(-3000,3000) for _ in range(3)]
                back=[rng.uniform(-3000,3000) for _ in range(3)];distance=rng.uniform(-6000,6000)
            aim=bits(rng.uniform(-3,3));rate=bits([0.5,1.0,2.0][case%3]);tolerance=bits([0.2,0.1,0.01][case%3]);matrix=(case//43)%8
            inputs=[op,current_type,aggressor,backup,bits(distance),vehicle,in_vehicle,parent,sub,start,duration,active,stopped,
                    now,fire_type,backup_state,int(success),int(mutate),seed,*map(bits,actor),*map(bits,agg),*map(bits,back),aim,rate,tolerance,matrix]
            o.write(T+4,'<2I',parent,SUB);o.write(T+12,'<5I2B',bits(distance),AGG,PTR[backup],start,duration,active,stopped)
            for i,(address,position) in enumerate(((ACT,actor),(AGG,agg),(BACK,back))):
                # A misleading inline position tests the matrix-or-placement choice in the exe.
                o.write(address+4,'<3I',*map(bits,([999.,888.,777.] if matrix&(1<<i) else position)))
                if matrix&(1<<i):
                    mat=0x2020000+i*0x100;o.write(address+20,'<I',mat);o.write(mat+0x30,'<3I',*map(bits,position))
            o.write(ACT+0x58c,'<I',PTR[vehicle]);o.write(ACT+0x46c,'<I',in_vehicle*0x100)
            o.write(ACT+0x55c,'<I',aim);o.write(ACT+0x718,'<b',0);o.write(ACT+0x5a0,'<I',22)
            o.write(0xc8aab8+22*0x70,'<i',fire_type);o.write(BACK+0x530,'<i',backup_state)
            o.write(0xb7cb84,'<I',now);o.write(0x86fc7c,'<2I',rate,tolerance)
            if op==0:result=o.call(0x6973b0,current_type,ACT,this=T)
            elif op==1:result=o.call(0x6980c0,ACT,this=T)
            else:result=o.call(0x697f10,ACT,this=T)
            f.emit('S',*inputs,HANDLE[result],*state(T),*actor_state(),len(events),*events)
if __name__=='__main__':main()
