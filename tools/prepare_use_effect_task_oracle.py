"""UseEffect task with real attractor manager/queue, scripted lookup and Wanted queries.
Only allocation, entity references and synthetic backend task/event virtuals are serviced.
Native registration constructs GoToAttractor and native retrieval/removal edits its vectors.
"""
import random
from exe_oracle import ExeOracle,Fixture,bits,oracle_arguments,s32,f32
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
T,C,M,A,B=0x2000000,0x2000100,0x2001000,0x2002000,0x2003000
AP,AR,PAIRS,TASKS,LIST,BP,BPAIRS=0x2004100,0x2004200,0x2004300,0x2004400,0x2004500,0x2004600,0x2004700
NEW,NONE,S,S2,P,OTHER,ENTITY,MAT,OMAT,EV,FX,W=0x2005000,0x2005100,0x2005200,0x2005300,0x2010000,0x2011000,0x2012000,0x2013000,0x2014000,0x2015000,0x2016000,0x2017000
VT,EVT,OWNVT,ABORT,TYPE,EVENT,DELETE,FIRST=0x20f0000,0x20f0100,0x20f0200,0x20f1000,0x20f1010,0x20f1020,0x20f1030,0x20f1040
HP={0:0,1:P,2:OTHER,3:ENTITY,7:S,8:A,9:B,10:NONE,11:NEW,12:S2};HH={v:k for k,v in HP.items()}
FP={1:0xc3ab00,2:FX,3:0xc3bac0,4:0xc3bb00};FH={v:k for k,v in FP.items()}

def main():
    args=oracle_arguments(__doc__,seed=329);o=ExeOracle(args.exe);rng=random.Random(args.seed)
    events=[];owner=T;accept=success=True;clear_reg=clear_clean=False;mutation=0;child_type=915;event_type=2
    trace_enabled=False;wanted_calls=0
    def state(t=T):
        parent,sub,fx,entity,attr,ped,move=o.read(t+4,'<7I')
        return [parent,HH[sub],FH[fx],HH[entity],HH[attr],HH[ped],s32(move),o.read(t+32,'<B')[0]]
    def mutate_backend(kind):
        if mutation&1 and kind==3:o.write(T+16,'<3I',0,B,OTHER)
        if mutation&2 and kind==4:o.write(T+20,'<2I',B,0)
        if mutation&4 and kind==5:o.write(T+20,'<I',B)
    def allocate(_o,arg):
        size=arg(0)
        if size!=44:
            events.extend([12,size,*state(owner)])
            if mutation&32:o.write(T+12,'<2I',FP[3],0)
        return (C if size==36 else NONE if size==8 else NEW) if success else 0
    def reference(_o,arg):
        ref=arg(0);t=T if T<=ref<T+36 else C;ped=int(ref==t+24)
        assert ref in (t+16,t+24)
        if trace_enabled:events.extend([1,int(t==C),ped,HH[o.read(ref,'<I')[0]],*state(t)])
        if clear_reg:o.write(ref,'<I',0)
    def clean(_o,arg):
        ref=arg(0);t=T if T<=ref<T+36 else C;ped=int(ref==t+24)
        assert ref in (t+16,t+24)
        events.extend([2,int(t==C),ped,HH[o.read(ref,'<I')[0]],*state(t)])
        if clear_clean:o.write(ref,'<I',0)
    def abort(_o,arg):
        this=o.uc.reg_read(UC_X86_REG_ECX)
        events.extend([9,HH[this],HH[arg(0)],s32(arg(1)),int(bool(arg(2))),*state()])
        if mutation&8:o.write(T+8,'<I',S2)
        return int(accept)
    def type_query(_o,_arg):
        events.extend([10,HH[o.uc.reg_read(UC_X86_REG_ECX)],*state()]);return child_type
    def event_query(_o,_arg):
        events.extend([11,*state()])
        if mutation&16:o.write(T+8,'<I',S2)
        return event_type
    def delete(_o,arg):
        assert arg(0)==1;events.extend([13,HH[o.uc.reg_read(UC_X86_REG_ECX)],*state(owner)])
    def first(_o,arg):
        events.extend([14,HH[arg(0)],*state()]);return NONE
    for address,fn,pop in [(0x5ea9f0,lambda _o,_a:0,0),(0x61a5a0,allocate,0),(0x571b70,reference,4),(0x571a00,clean,4),(ABORT,abort,12),(TYPE,type_query,0),(EVENT,event_query,0),(DELETE,delete,4),(FIRST,first,4)]:o.service(address,fn,pop=pop)
    def observe(uc,address,_size,_user):
        nonlocal wanted_calls
        if not trace_enabled:return
        sp=uc.reg_read(UC_X86_REG_ESP);arg=lambda n:o.read(sp+4+4*n,'<I')[0];ret=o.read(sp,'<I')[0]
        if address==0x5ec850:
            events.extend([3,HH[arg(0)],HH[arg(1)],*state(owner)]);mutate_backend(3)
        elif address==0x5efca0:
            events.extend([4,HH[arg(0)],FH[arg(1)],HH[arg(2)],s32(arg(3)),*state()]);mutate_backend(4)
        elif address==0x5ebf50 and ret==0x632444:
            events.extend([5,HH[arg(0)],FH[arg(1)],HH[arg(2)],*state()]);mutate_backend(5)
        elif address==0x5ec500:
            events.extend([6,HH[uc.reg_read(UC_X86_REG_ECX)],HH[arg(0)],*state()])
        elif address==0x6f9f60 and ret==0x6324bc:events.extend([7,FH[arg(0)],*state()])
        elif address==0x56e230:
            wanted_calls+=1;events.extend([8,wanted_calls,*state()])
    for address in (0x5ec850,0x5efca0,0x5ebf50,0x5ec500,0x6f9f60,0x56e230):o.uc.hook_add(UC_HOOK_CODE,observe,begin=address,end=address)
    def setup(effect,entity,registered,task_present,valid_effect,mismatch,backoff,max_cops,wanted_level,position,other_position,point,matrix):
        nonlocal trace_enabled,wanted_calls
        trace_enabled=False;wanted_calls=0;point=list(map(f32,point))
        for address,size in ((T,0x200),(M,0x100),(A,0x200),(B,0x200),(AP,0x800),(NEW,0x400),(P,0x800),(OTHER,0x800),(ENTITY,0x800),(MAT,0x200),(EV,0x100),(W,0x300)):
            o.zero(address,size)
        for fx in FP.values():o.zero(fx,0x40);o.write(fx+12,'<B',3 if valid_effect else 2);o.write(fx+0x34,'<B',1)
        fx=FP[effect];o.write(0xc09840,'<I',M);o.write(LIST,'<I',A);o.write(M+4,'<3I',LIST,LIST+4,LIST+32)
        # Existing seat, one other ped retained so actual deregistration need not delete the seat.
        for attr,attracted,pairs in ((A,AP,PAIRS),(B,BP,BPAIRS)):
            o.write(attr,'<I',0x86c568);o.write(attr+4,'<3I',FP[2] if mismatch else fx,HP[entity],4)
            n=2 if registered else 1;o.write(attracted,'<2I',OTHER,P)
            o.write(attr+16,'<3I',attracted,attracted+4*n,attracted+32)
            o.write(attr+32,'<3I',AR,AR,AR+32)
            n_pairs=int(registered)
            o.write(attr+48,'<3I',pairs,pairs+20*n_pairs,pairs+160)
            if registered:o.write(pairs,'<4IB',P,S if task_present else 0,0xffffffff,0,0)
            o.write(attr+0x3c,'<i',2);o.write(attr+0x40,'<6f',.5,1000,500,1,1,0);o.write(attr+0x58,'<f',0)
            o.write(attr+0x5c,'<9f',*point,0,1,0,0,1,0);o.write(attr+0x80,'<i',4)
        o.write(0xc09860,'<3I',TASKS,TASKS+4*int(registered),TASKS+32);o.write(TASKS,'<I',S if task_present else 0)
        o.write(VT,'<I',DELETE);o.write(VT+16,'<I',TYPE);o.write(VT+24,'<I',ABORT)
        for sub,point_value in ((S,point),(S2,[point[0]+5,point[1]-5,point[2]])):
            o.write(sub,'<I',VT);o.write(sub+16,'<3f',*point_value)
        for i,(ped,pos,mat) in enumerate(((P,position,MAT),(OTHER,other_position,OMAT))):
            o.write(ped+4,'<3f',*(pos if not(matrix&(1<<i)) else [999,888,777]))
            if matrix&(1<<i):o.write(ped+20,'<I',mat);o.write(mat+0x30,'<3f',*pos)
        o.write(EVT+4,'<I',EVENT);o.write(EV,'<I',EVT)
        o.write(W+0x2c,'<i',wanted_level);o.write(W+0x19,'<B',max_cops);o.write(W+0x1e,'<B',backoff)
        o.write(0xb7cd74,'<B',0);o.write(0xb7cd9c,'<I',W)
        # Non-scripted entity effects fail the actual active-effect lookup (zero model effects).
        o.write(ENTITY+0x22,'<h',1000);o.write(0xa9b0c8+4000,'<I',0x2019000);o.zero(0x2019000,0x40)
        events.clear();trace_enabled=True
    with Fixture(args.fixture) as fixture:
        for case in range(256):
            effect=case%4+1;entity=3 if case%3 else 0;registered=case%2;task_present=True
            clear_reg=case%7==0;clear_clean=case%5==0;success=case%4!=0;mutation=32 if case%11==0 else 0;owner=T
            setup(effect,entity,registered,task_present,True,False,0,1,1,[0,0,0],[0,0,0],[0,0,0],0)
            parent=case+1;sub=7 if case%2 else 0;attr=8 if case%3 else 0;ped=1 if case%4 else 0;move=-case;ab=case%256
            inputs=[effect,entity,int(clear_reg),int(clear_clean),int(success),mutation,parent,sub,attr,ped,move,ab,int(registered)]
            o.call(0x6321f0,FP[effect],HP[entity],this=T);out=state()+[o.call(0x632260,this=T)]
            o.write(T+4,'<2I',parent,HP[sub]);o.write(T+20,'<2IiB',HP[attr],HP[ped],move,ab)
            result=o.call(0x636710,this=T);out.extend([int(bool(result)),*(state(C) if result else [0]*8)])
            if result:owner=C;o.call(0x632270,this=C)
            owner=T;o.call(0x632270,this=T);out.extend(state()+(state(C) if result else [0]*8))
            fixture.emit('L',*inputs,*out,len(events),*events)
        for case in range(2048):
            op=case%4;effect=(case//4)%4+1;entity=3 if (case//16)%2 else 0;registered=(case//32)%2
            task_present=(case//64)%2;valid_effect=case%13!=0;mismatch=case%17==0;owner=T
            clear_reg=case%11==0;clear_clean=case%7==0;success=case%5!=0;accept=(case//128)%2!=0
            mutation=[0,1,2,4,8,16,32,31][(case//9)%8];child_type=915 if case%3 else 902;event_type=[1,2,3,4][(case//256)%4]
            parent=case+1;sub=7;attr=[0,8,9][(case//19)%3];ped=[0,1,2][(case//23)%3];move=[0,4,7,-1][(case//29)%4];ab=[0,0,1,128][(case//31)%4]
            priority=[-1,0,1,2,0x7fffffff][(case//37)%5];event=int(case%5!=0);collision=1 if case%41==0 else (0 if case%43==0 else 2)
            ped_type=6 if (case//47)%2 else 4;wanted_level=[0,1,6,-1][(case//53)%4];backoff=(case//59)%2;max_cops=(case//61)%2
            other_move=[0,1,4,7][(case//67)%4];matrix=(case//71)%4;override=case%73==0
            point=[0.,0.,rng.uniform(-20,20)]
            offsets=[0.,1.,1.5,1.49999988,1.50000012,2.]
            position=[offsets[(case//4)%6],0.,rng.uniform(-100,100)]
            other_pos=[offsets[(case//24)%6],0.,rng.uniform(-100,100)]
            if case>=1536:
                point=[rng.uniform(-1000,1000) for _ in range(3)]
                position=[point[0]+rng.uniform(-2,2),point[1]+rng.uniform(-2,2),point[2]+10]
                other_pos=[point[0]+rng.uniform(-2,2),point[1]+rng.uniform(-2,2),point[2]-10]
            inputs=[op,effect,entity,int(registered),int(task_present),int(valid_effect),int(mismatch),int(clear_reg),int(clear_clean),
                    int(success),int(accept),mutation,child_type,event_type,parent,sub,attr,ped,move,ab,priority,event,collision,ped_type,
                    wanted_level,backoff,max_cops,other_move,matrix,int(override),*map(bits,point),*map(bits,position),*map(bits,other_pos)]
            setup(effect,entity,registered,task_present,valid_effect,mismatch,backoff,max_cops,wanted_level,position,other_pos,point,matrix)
            trace_enabled=False;o.call(0x6321f0,FP[effect],HP[entity],this=T);trace_enabled=True;events.clear()
            o.write(T+4,'<2I',parent,S);o.write(T+20,'<2IiB',HP[attr],HP[ped],move,ab)
            o.write(P+0x598,'<i',ped_type);o.write(OTHER+0x534,'<i',other_move);o.write(P+0x534,'<i',other_move)
            o.write(EV+20,'<I',HP[collision])
            if override:
                o.uc.mem_write(OWNVT,bytes(o.uc.mem_read(0x86e0d8,44)));o.write(OWNVT+36,'<I',FIRST);o.write(T,'<I',OWNVT)
            if op==0:result=o.call(0x6322f0,P,priority,EV if event else 0,this=T)&255
            elif op==1:result=HH[o.call(0x632420,P,this=T)]
            elif op==2:result=HH[o.call(0x632460,P,this=T)]
            else:result=HH[o.call(0x632570,P,this=T)]
            fixture.emit('S',*inputs,result,*state(),len(events),*events)
if __name__=='__main__':main()
