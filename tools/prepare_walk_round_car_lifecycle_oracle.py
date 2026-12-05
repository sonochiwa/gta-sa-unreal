"""WalkRoundCar lifecycle and route dispatch using real geometry and child constructors.
Only reference/resource ownership, allocation, backend child type/deletion and world LOS are serviced.
"""
import random
from exe_oracle import ExeOracle,Fixture,bits,f32,s32,oracle_arguments
from prepare_ped_avoidance_oracle import AvoidanceOracle,make_entity,near,ENTITY,PED,TASK,ROUTE,RADIUS,LOS
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
T,C,R,RC,FOLLOW,RF,CHILD,V1,V2,VT,TYPE,DELETE=0x2000000,0x2001000,0x2002000,0x2003000,0x2004000,0x2005000,0x2006000,0x2010000,0x2011000,0x20f0000,0x20f1000,0x20f1010
VEH={-1:0,1:V1,2:V2};VH={v:k for k,v in VEH.items()}
def nibble(value):
    n=value&15;return n-16 if n>=8 else n
def byte(value):return ((value+128)&255)-128
class Oracle(ExeOracle):
    set_entity=AvoidanceOracle.set_entity
    set_ped=AvoidanceOracle.set_ped
    set_blockers=AvoidanceOracle.set_blockers
    line_of_sight=AvoidanceOracle.line_of_sight

def main():
    args=oracle_arguments(__doc__,seed=141);o=Oracle(args.exe);o.map(0x3060000,0x10000)
    o.uc.hook_add(UC_HOOK_CODE,o.line_of_sight,begin=LOS,end=LOS);o.calls=[];o.rng=random.Random(141);o.hit_chance=0.5
    rng=random.Random(args.seed);events=[];freed=set();success=route_success=True;mutation=0;clear_reg=clear_clean=False;current_type=902
    owner=T;clone_side=0
    def state(t=T):
        parent,child=o.read(t+4,'<2I');move,flags,force=o.read(t+12,'<bBB');target=o.read(t+16,'<3I')
        vehicle,route=o.read(t+28,'<2I');present=route!=0 and route not in freed
        start,duration,active,stopped=o.read(t+36,'<2I2B');enter=o.read(t+84,'<i')[0]
        return [parent,int(bool(child))*7,move,flags&1,(flags>>1)&1,(flags>>2)&15,nibble(force),*target,VH[vehicle],int(present),o.read(route,'<i')[0] if present else 0,start,duration,active,stopped,enter]
    def reference(_o,arg):
        t=arg(0)-28;assert t in (T,C);events.extend([2,int(t==C),*state(t)])
        if clear_reg:o.write(t+28,'<I',0)
        if mutation&2:
            flags=o.read(t+13,'<B')[0];o.write(t+13,'<B',flags&~2);o.write(t+14,'<B',7)
            route=o.read(t+32,'<I')[0]
            if route:o.write(route,'<i',5)
    def clean(_o,arg):
        t=arg(0)-28;assert t in (T,C);events.extend([3,int(t==C),*state(t)])
        if clear_clean:o.write(t+28,'<I',0)
    def allocate(_o,arg):
        size=arg(0);events.extend([1,size,*state()])
        if size==88:
            if mutation&1:
                o.write(T+12,'<bBB',-128,1,8);o.write(T+16,'<3f',1,2,3);o.write(T+28,'<I',V2)
            o.zero(C,0x58);o.write(C+13,'<B',clone_side<<2)
            return C if success else 0
        assert size==60
        if mutation&16:
            o.write(T+12,'<b',-128);o.write(R,'<i',0 if mutation&32 else 3);o.write(R+4,'<3f',40,41,42);o.write(0x86fc98,'<f',3.25)
        return FOLLOW if success else 0
    def allocate_route(_o,arg):
        assert arg(0)==100
        sp=o.uc.reg_read(UC_X86_REG_ESP);ret=o.read(sp,'<I')[0]
        if ret==0x671599:return RF
        assert ret==0x654250
        events.extend([4,1,*state(C)])
        if mutation&8:o.write(C+28,'<I',0);o.write(C+14,'<B',1);flags=o.read(C+13,'<B')[0];o.write(C+13,'<B',(flags&3)|(12<<2))
        return RC if route_success else 0
    def release_route(_o,arg):
        route=arg(0);t=C if route==RC else T;events.extend([5,int(t==C),*state(t)]);freed.add(route)
    def delete(_o,arg):
        assert arg(0)==1;events.extend([7,*state(owner)])
        if mutation&4:o.write(owner+4,'<2I',(o.read(owner+4,'<I')[0]+11)&0xffffffff,CHILD)
    def observe(uc,address,_size,_user):
        sp=uc.reg_read(UC_X86_REG_ESP);a=lambda n:o.read(sp+4+4*n,'<I')[0]
        assert address==0x671510
        count=o.read(a(1),'<i')[0];points=o.read(a(1)+4,'<'+'I'*(count*3)) if count else []
        events.extend([6,s32(a(0)),s32(a(2)),a(3),a(4),a(5)&1,a(6)&1,a(7)&1,count,*points,*state()])
    for address,fn,pop in [(0x571b70,reference,4),(0x571a00,clean,4),(0x61a5a0,allocate,0),(0x41b7c0,allocate_route,0),(0x41b7d0,release_route,0),(TYPE,lambda _o,_a:current_type,0),(DELETE,delete,4)]:o.service(address,fn,pop=pop)
    o.uc.hook_add(UC_HOOK_CODE,observe,begin=0x671510,end=0x671510)
    o.write(VT,'<I',DELETE);o.write(VT+16,'<I',TYPE);o.write(CHILD,'<I',VT)
    blockers=[{'type':3,'move':4,'forward':[f32(.6),f32(.8),0.],'bound':1.}, {'type':3,'move':1,'forward':[-.8,.6,0.],'bound':1.}, {'type':2,'move':0,'forward':[0.,1.,0.],'bound':3.5}, {'type':4,'move':0,'forward':[1.,0.,0.],'bound':.7}]
    for b in blockers:b['forward']=list(map(f32,b['forward']));b['bound']=f32(b['bound'])
    o.set_blockers(blockers)
    with Fixture(args.fixture) as fixture:
        for case in range(1536):
            op=case%6;move=rng.getrandbits(32);vehicle=[-1,1,2][(case//6)%3];new_vehicle=(case//11)%2+1
            going=(case//13)%2;new_flag=(case//17)%2;side=(case//19)%16;force=rng.getrandbits(32);new_force=rng.getrandbits(32)
            parent=case+1;child=7 if case%7 or op==5 else 0;count=(case//23)%9;present=1 if op in (0,4,5) else (case//29)%2
            start=rng.getrandbits(32);duration=rng.getrandbits(32);active=(case//31)%2;stopped=(case//37)%2;enter=s32(rng.getrandbits(32))
            target=[rng.getrandbits(32) for _ in range(3)];points=[bits(rng.uniform(-100,100)) for _ in range(24)]
            success=(case//7)%4!=0;route_success=(case//41)%3!=0;clear_reg=case%11==0;clear_clean=case%13==0
            mutation=[0,1,2,4,8,16,48,31][(case//43)%8];clone_side=(case//47)%16;current_type=[902,905,508,17][(case//53)%4]
            big=(case//59)%2;radius=bits([.5,0.,1.,3.25][(case//61)%4]);owner=T
            inputs=[op,move,vehicle,new_vehicle,going,new_flag,side,force,new_force,parent,child,count,present,start,duration,active,stopped,enter,*target,*points,
                    int(success),int(route_success),int(clear_reg),int(clear_clean),mutation,clone_side,current_type,big,radius]
            for at,size in ((T,0x58),(C,0x58),(R,100),(RC,100),(RF,100),(FOLLOW,0x3c)):o.zero(at,size)
            freed.clear();events.clear()
            o.write(T,'<I',0x86f308);o.write(T+4,'<2I',parent,CHILD if child else 0);o.write(T+12,'<bBB',byte(move),going|(new_flag<<1)|(side<<2),force&15)
            o.write(T+16,'<3I',*target);o.write(T+28,'<2I',VEH[vehicle],R if present else 0)
            o.write(T+36,'<2I2B',start,duration,active,stopped);o.write(T+84,'<i',enter)
            o.write(R,'<i24I',count,*points);o.write(V1+0x429,'<B',big*4);o.write(V2+0x429,'<B',big*4);o.write(0x86fc98,'<I',radius)
            if op==0:o.call(0x654290,VEH[new_vehicle],new_force,this=T);out=state()
            elif op==1:out=[o.call(0x654280,this=T),o.call(0x654720,this=T)&255,*state()]
            elif op==2:
                clone=o.call(0x655b00,this=T);out=[int(bool(clone)),*(state(C) if clone else [0]*18)]
                if clone:owner=C;o.call(0x656b00,this=C)
                owner=T;o.call(0x656b00,this=T);out.extend(state()+(state(C) if clone else [0]*18))
            elif op==3:o.call(0x656b00,this=T);out=state()
            elif op==4:out=[int(bool(o.call(0x6542e0,PED,this=T)))*9,*state()]
            else:out=[int(bool(o.call(0x656b70,PED,this=T)))*9,*state()]

            if op in (0,4,5):out.extend(o.read(R+4,'<24I'))
            out.extend([o.read(0x86fc98,'<I')[0],len(events),*events]);fixture.emit('C',*inputs,*out)
        for case in range(512):
            e=make_entity(rng,'car');o.set_entity(e);p=near(rng,e,8);target=near(rng,e,8);o.set_ped(p)
            big=case%2;going=(case//2)%2;force=case%3;side=(case//3)%16
            o.zero(TASK,0x58);o.zero(ROUTE,100);o.write(TASK+13,'<BB',going|(side<<2),force);o.write(TASK+16,'<3f',*target);o.write(TASK+28,'<2I',ENTITY,ROUTE)
            o.write(ENTITY+0x429,'<B',big*4);o.write(RADIUS,'<f',.35);o.hit_chance=[0.,.3,.8,1.][case%4];o.calls=[]
            result=o.call_float(0x657b80,PED,this=TASK);count=o.read(ROUTE,'<i')[0]
            inputs=[big,going,force,side,*map(bits,e['right']+e['forward']+e['up']+e['position']+e['min']+e['max']),bits(e['bound']),*map(bits,p),*map(bits,target),len(o.calls),*[call[-1] for call in o.calls]]
            out=[result,*o.read(TASK+16,'<3I'),(o.read(TASK+13,'<B')[0]>>2)&15,count,*o.read(ROUTE+4,'<'+'I'*(count*3)),len(o.calls),*[v for call in o.calls for v in call]]
            fixture.emit('R',*inputs,*out)
if __name__=='__main__':main()
