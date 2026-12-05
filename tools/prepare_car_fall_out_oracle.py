"""CarFallOut task and native RemoveCarSitAnim on synthetic association lists.
Native group selection, door damage getters/setters, callbacks and list walks execute.
Services cover allocation/references, engine blending, physical placement and door presentation.
"""
import random
from exe_oracle import ExeOracle,Fixture,bits,oracle_arguments,s32
from unicorn.x86_const import UC_X86_REG_ECX
T,C,V1,V2,P,CLUMP,CD,H1,H2,U1,U2,A,VT,OPEN,USER=0x2000000,0x2000100,0x2010000,0x2011000,0x2020000,0x2021000,0x2022000,0x2023000,0x2024000,0x2025000,0x2025100,0x2030000,0x20f0000,0x20f1000,0x20f1010
VP={0:0,1:V1,2:V2};VH={v:k for k,v in VP.items()};UP={1:U1,2:U2};UH={v:k for k,v in UP.items()}
def main():
    args=oracle_arguments(__doc__,seed=337);o=ExeOracle(args.exe);rng=random.Random(args.seed)
    events=[];owner=T;clear_reg=clear_clean=False;success=True;mutation=0;return_anim=1
    def anim_handle(ptr):return 0 if not ptr else (ptr-A)//0x100+1
    def state(t=T):
        parent=o.read(t+4,'<I')[0];finished=o.read(t+8,'<B')[0];anim,vehicle,door,utility=o.read(t+12,'<4I')
        return [parent,VH[vehicle],s32(door),UH[utility],finished,anim_handle(anim)]
    def animations():
        out=[]
        for k in range(3):
            at=A+0x100*k;blend,delta,time=o.read(at+24,'<3I');flags,=o.read(at+46,'<H');kind,callback,_data=o.read(at+48,'<3I')
            out.extend([blend,delta,time,flags,kind,int(callback not in (0,0x4d1390))])
        return out
    def snapshot():
        return [*state(),*animations(),*o.read(V1+0x5a9,'<6B'),*o.read(V2+0x5a9,'<6B'),int(bool(o.read(P+0x46c,'<I')[0]&0x100))]
    def reference(_o,arg):
        ref=arg(0);t=ref-16;assert t in (T,C)
        events.extend([2,int(t==C),*state(t)])
        if clear_reg:o.write(ref,'<I',0)
    def clean(_o,arg):
        ref=arg(0);t=ref-16;assert t in (T,C)
        events.extend([3,int(t==C),*state(t)])
        if clear_clean:o.write(ref,'<I',0)
    def allocate(_o,arg):
        assert arg(0)==28;events.extend([1,28,*state()])
        if mutation&32:o.write(T+16,'<3I',V2,11,U2)
        return C if success else 0
    def position(_o,_arg):
        assert o.uc.reg_read(UC_X86_REG_ECX)==P;events.extend([4,*state()])
        if mutation&1:o.write(T+8,'<B',1);o.write(T+16,'<I',V2)
    def line_up(_o,arg):
        assert arg(0)==P;utility=UH[o.uc.reg_read(UC_X86_REG_ECX)]
        events.extend([5,utility,VH[arg(1)],anim_handle(arg(2)),*state()])
        if mutation&1:o.write(T+8,'<B',1);o.write(T+16,'<I',V2)
        return 0
    def blend(_o,arg):
        assert arg(0)==CLUMP;group,anim,delta=s32(arg(1)),s32(arg(2)),arg(3)
        events.extend([6,group,anim,delta,*state(),*animations()])
        if anim==3:
            if mutation&2:o.write(T+16,'<3I',V2,11,U2)
            return A+0x300
        if mutation&4:o.write(T+8,'<B',128);o.write(T+16,'<I',V2)
        return A+(return_anim-1)*0x100
    def open_door(_o,arg):
        assert arg(0)==P
        events.extend([7,VH[o.uc.reg_read(UC_X86_REG_ECX)],s32(arg(1)),s32(arg(2)),s32(arg(3)),arg(4),*state()])
        if mutation&8:o.write(T+12,'<3I',0,V2,9)
        if mutation&16:o.write(P+0x46c,'<I',o.read(P+0x46c,'<I')[0]^0x100)
    for address,fn,pop in [(0x61a5a0,allocate,0),(0x571b70,reference,4),(0x571a00,clean,4),(0x5df910,position,0),(0x6513a0,line_up,12),(0x4d4610,blend,0),(OPEN,open_door,20)]:o.service(address,fn,pop=pop)
    with Fixture(args.fixture) as fixture:
        for case in range(2048):
            op=case%8;vehicle=(case//8)%3;door=[10,11,8,9,0,-1,2,0x7fffffff][(case//24)%8];utility=(case//17)%2+1
            if op in (1,5,7) and not vehicle:vehicle=1
            finished=[0,1,128,255][(case//29)%4];anim=(case//31)%4;parent=case+1;priority=[-1,0,1,2,3][(case//37)%5]
            clear_reg=case%7==0;clear_clean=case%3==0;success=(case//7)%4!=0;mutation=[0,1,2,4,8,16,32,31][(case//11)%8]
            return_anim=(case//41)%3+1;inside=(case//43)%2;motion_group=[0,2,127,128,-1][(case//47)%5]
            if op==7:finished=anim=0;clear_reg=False
            groups=[rng.randrange(256),rng.randrange(256),rng.getrandbits(32),rng.randrange(256),rng.randrange(256),rng.getrandbits(32)]
            base1,base2=(case//53)%3,(case//59)%3
            statuses=[(case+j)%6 for j in range(12)]
            if case%13==0:statuses=[rng.randrange(256) for _ in range(12)]
            associations=[]
            blend_edges=[0,0x80000000,bits(1.),bits(-.25),0x7fc00000,1]
            for k in range(3):
                associations.extend([blend_edges[(case//5+k)%6],bits(rng.uniform(-10,10)),bits(rng.uniform(-2,3)),rng.randrange(65536),(case+k)%3])
            inputs=[op,vehicle,door,utility,finished,anim,parent,priority,int(clear_reg),int(clear_clean),int(success),mutation,return_anim,inside,motion_group,*groups,base1,base2,*statuses,*associations]
            for at,size in ((T,0x200),(V1,0x1000),(V2,0x1000),(P,0x800),(CLUMP,0x100),(CD,0x100),(H1,0x100),(H2,0x100),(A,0x400)):o.zero(at,size)
            for at in (T,C):o.write(at,'<I',0x86efd0);o.write(at+24,'<I',UP[utility])
            for k in range(4):
                at=A+k*0x100;o.write(at+4,'<I',A+(k+1)*0x100+4 if k<2 else 0)
                if k<3:
                    vals=associations[k*5:k*5+5];o.write(at+24,'<3I',*vals[:3]);o.write(at+46,'<H',vals[3]);o.write(at+48,'<3I',vals[4],USER,T)
            o.write(0xb5f878,'<I',0x20);o.write(CLUMP+0x20,'<I',CD);o.write(CD,'<I',A+4)
            o.write(P+24,'<I',CLUMP);o.write(P+0x4d4,'<i',motion_group);o.write(P+0x46c,'<I',inside*0x100)
            o.write(VT+0x70,'<I',OPEN)
            for n,(veh,handling,base) in enumerate(((V1,H1,base1),(V2,H2,base2))):
                index=(case+n*127)%256;o.write(veh,'<I',VT);o.write(veh+0x384,'<I',handling);o.write(handling+0xde,'<B',index)
                first,second,flags=groups[n*3:n*3+3];o.write(0xc1cdc0+index*0x94,'<2B',first,second);o.write(0xc1cdc4+index*0x94,'<I',flags)
                o.write(veh+0x590,'<i',base);o.write(veh+0x5a9,'<6B',*statuses[n*6:n*6+6])
            events.clear();owner=T
            if op==0:
                o.call(0x648d60,VP[vehicle],door,UP[utility],this=T);out=state()+[o.call(0x648dd0,this=T)]
                o.write(T+4,'<I',parent);o.write(T+8,'<B',finished);o.write(T+12,'<I',A+(anim-1)*0x100 if anim else 0)
                clone=o.call(0x64a280,this=T);out.extend([int(bool(clone)),*(state(C) if clone else [0]*6)])
                if clone:owner=C;o.call(0x648de0,this=C)
                owner=T;o.call(0x648de0,this=T);out.extend(state()+(state(C) if clone else [0]*6)+animations())
            else:
                o.write(T+4,'<I',parent);o.write(T+8,'<B',finished);o.write(T+12,'<4I',A+(anim-1)*0x100 if anim else 0,VP[vehicle],door&0xffffffff,UP[utility])
                if op==1:
                    o.call(0x648e90,0x2040000,0x2040004,this=T);out=[*o.read(0x2040000,'<2i'),*snapshot()]
                elif op==2:out=[o.call(0x648e40,P,this=T)&255,*snapshot()]
                elif op==3:o.call(0x648ee0,0,T);out=snapshot()
                elif op==4:out=[o.call(0x64cc60,P,priority,0,this=T)&255,*snapshot()]
                elif op==5:o.call(0x64cce0,P,this=T);out=snapshot()
                elif op==6:out=[o.call(0x64e2c0,P,this=T)&255,*snapshot()]
                else:
                    out=[o.call(0x64e2c0,P,this=T)&255,*snapshot()];saved=A+(return_anim-1)*0x100
                    out.extend([o.call(0x648e40,P,this=T)&255,*snapshot()])
                    out.extend([o.call(0x64e2c0,P,this=T)&255,*snapshot()])
                    callback,data=o.read(saved+52,'<2I');assert callback==0x648ee0 and data==T
                    o.call(callback,saved,data);out.extend(snapshot())
                    out.extend([o.call(0x64e2c0,P,this=T)&255,*snapshot()]);o.call(0x648de0,this=T);out.extend(snapshot())
            fixture.emit('C',*inputs,*out,len(events),*events)
if __name__=='__main__':main()
