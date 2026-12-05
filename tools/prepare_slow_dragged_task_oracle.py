"""SlowBeDraggedOut lifecycle and placement routing. Original task bodies,
references, animation-list queries, ComputeAnimID and the full line-up run.
Services: task allocation, clip allocation, ground/animation offsets, and an
input vehicle's virtual door receiver. Seated routing uses the native replay
flag (PutPedInCar returns); seated geometry and animation playback are not proven.
"""
from itertools import product
import struct
from exe_oracle import ExeOracle, Fixture, bits, oracle_arguments
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP
from prepare_car_line_up_oracle import Oracle as LineUpOracle, ENGINE, TABLES

A=ExeOracle.DATA
V,P,UTIL,ANIM,IDLE,HIER,CLUMP,CD,REFS,CLONE,HAND,VT,VM,PM,MI,VS=(A+i*0x1000 for i in range(1,17))
DOOR=ExeOracle.STOP+0x200
HEIGHT=ExeOracle.STOP+0x300

class Runner:
    def __init__(self,exe):
        self.o=ExeOracle(exe);o=self.o
        # Reuse the established oracle's real RenderWare vector-table initialization.
        tables=LineUpOracle(exe)
        o.uc.mem_write(0x850000,bytes(tables.uc.mem_read(0x850000,0x4B0000)))
        for addr,size in ((ENGINE,0x1000),(TABLES,0x8000)):
            o.map(addr,size);o.uc.mem_write(addr,bytes(tables.uc.mem_read(addr,size)))
        for addr,fn,pop in ((0x61A5A0,self.allocate,0),(0x4D4610,self.blend,0),
                            (DOOR,self.door,20),(0x616920,self.ground,0),(0x6E3D10,self.offset,8)):
            o.service(addr,fn,pop)
        for addr in (0x571B70,0x571A00,0x64F680,0x5DF910,0x6513A0,0x4D68B0):
            o.uc.hook_add(UC_HOOK_CODE,self.observe,begin=addr,end=addr)
        o.write(HEIGHT+0x80,'<f',0.5)
        o.uc.mem_write(HEIGHT,b'\xD9\x05'+struct.pack('<I',HEIGHT+0x80)+b'\xC3')
    def allocate(self,o,arg):o.zero(CLONE,0x100);return CLONE
    def blend(self,o,arg):
        group,anim,blend=arg(1),arg(2),arg(3)
        if anim==3:return IDLE # RemoveCarSitAnim's presentation-only idle request.
        self.trace += [5,group,anim,blend]
        o.write(ANIM+0x2C,'<h',anim)
        return ANIM
    def door(self,o,arg):self.trace += [3,3,arg(1),arg(2),arg(3),arg(4)]
    def ground(self,o,arg):o.write(arg(0)+8,'<f',4.0);return 1
    def offset(self,o,arg):o.write(arg(0),'<3f',0.1,0.2,0.3);return arg(0)
    def task_cb(self):return int(self.o.read(ANIM+0x34,'<I')[0]==0x6483A0)
    def observe(self,uc,addr,size,user):
        o=self.o;sp=uc.reg_read(UC_X86_REG_ESP);this=uc.reg_read(UC_X86_REG_ECX)
        if addr in (0x571B70,0x571A00):
            field=o.read(sp+4,'<I')[0]
            if this==V and field in (A+16,CLONE+16):
                self.trace += [1 if addr==0x571B70 else 2,0 if field==A+16 else 1,self.task_cb()]
        elif addr==0x64F680:self.trace += [4]
        elif addr==0x5DF910:self.trace += [6]
        elif addr==0x6513A0:
            self.trace += [7,int(this==UTIL),3,o.read(ANIM+0x2C,'<h')[0]]
        elif addr==0x4D68B0 and o.read(sp,'<I')[0]==0x64C164:
            self.trace += [8,o.read(sp+8,'<i')[0]]
    def reset(self,vehicle,door,utility,self_drag,mask=0,front=0):
        o=self.o;o.zero(A,0x20000);o.write(0,'<I',0xFFFFFFFF);self.trace=[]
        for i in range(32):o.write(REFS+i*8,'<II',REFS+(i+1)*8 if i<31 else 0,0)
        o.write(0xBA1768,'<I',REFS)
        o.write(V,'<I',VT);o.write(VT+0x70,'<I',DOOR);o.write(VT+0xD4,'<I',HEIGHT)
        o.write(V+0x384,'<I',HAND);o.write(HAND+0xDE,'<B',0);o.write(HAND+0xD4,'<f',0.25)
        o.write(0xC1CDC0,'<BB2xII',3,7,0xFFFFFFFF if mask else 0,0)
        o.write(0xC1CDC0+12,'<5f',*[0.5]*5)
        o.write(0xB5F878,'<i',0x10);o.write(CLUMP+16,'<I',CD);o.write(P+24,'<I',CLUMP);o.write(P+0x4D4,'<i',1)
        o.write(ANIM+0x14,'<I',HIER);o.write(HIER+16,'<f',1.0);o.write(ANIM+24,'<ff',0.5,2.5)
        o.write(ANIM+32,'<f',0.5);o.write(ANIM+0x2E,'<H',0x800 if front else 0)
        o.call(0x648230,V if vehicle else 0,door,UTIL if utility else 0,self_drag,this=A)
    def state(self,p):
        o=self.o
        return [o.call(0x6482B0,this=p),o.read(p+8,'<B')[0],int(o.read(p+12,'<I')[0]!=0),
                3 if o.read(p+16,'<I')[0] else 0,o.read(p+20,'<i')[0],*o.read(p+24,'<2B'),int(o.read(p+28,'<I')[0]==UTIL)]
    def assoc(self):
        o=self.o;return [o.read(ANIM+28,'<I')[0],o.read(ANIM+0x2E,'<H')[0],o.read(ANIM+48,'<I')[0],self.task_cb()]
    def destroy(self,p=A):self.o.call(0x6482C0,this=p)
    def seed_anim(self):
        o=self.o;o.write(A+12,'<I',ANIM);o.call(0x4CEBE0,0x6483A0,A,this=ANIM)
    def constructor(self,vehicle,door,utility,self_drag):
        self.reset(vehicle,door,utility,self_drag);o=self.o;out=self.state(A)
        self.seed_anim();o.write(A+8,'<B',1);o.write(A+25,'<B',1)
        clone=o.call(0x64A040,this=A);out+=self.state(clone)
        self.destroy(clone);self.destroy();out+=self.assoc()+[len(self.trace),*self.trace]
        assert o.read(V+0x24,'<I')[0]==0
        return out
    def abort(self,vehicle,door,has_anim,priority,mask):
        self.reset(vehicle,door,1,0,mask);o=self.o
        if has_anim:self.seed_anim()
        result=o.call(0x64C080,P,priority,0,this=A)&255
        out=[result,*self.state(A),*self.assoc()];self.destroy()
        return out+self.assoc()+[len(self.trace),*self.trace]
    def start(self,door,mask,front,finish):
        self.reset(1,door,1,1,mask,front);o=self.o;o.call(0x64C190,P,this=A)
        out=self.state(A)+self.assoc()
        if finish:o.call(o.read(ANIM+0x34,'<I')[0],ANIM,o.read(ANIM+0x38,'<I')[0])
        out+=self.state(A);self.destroy()
        return out+self.assoc()+[len(self.trace),*self.trace]
    def geometry(self,door):
        o=self.o
        for m,pos in ((VM,(10.,20.,5.)),(PM,(1.,2.,3.))):
            o.write(m,'<16f',1,0,0,0,0,1,0,0,0,0,1,0,*pos,0)
        o.write(V+20,'<I',VM);o.write(P+20,'<I',PM)
        o.write(V+0x22,'<h',400);o.write(V+0x590,'<II',0,0)
        o.write(0xA9B0C8+1600,'<I',MI);o.write(MI+0x5C,'<I',VS)
        o.write(VS+0x30,'<3f',0.5,0.2,0.3);o.write(VS+0x3C,'<3f',0.5,-1.0,0.3)
        o.write(UTIL,'<3ffIii',0,0,0,-1000.,100,0,door)
        o.write(0xB7CB84,'<I',100);o.write(0xB7CB5C,'<f',1.0)
        o.write(0xA43088,'<B',1) # Original PutPedInCar's replay no-op, not a stub.
    def position(self,vehicle,door,finished,anim_kind,found):
        self.reset(vehicle,door,1,0);o=self.o;self.geometry(door)
        o.write(ANIM+0x2C,'<h',378 if door in (10,11) else 379)
        o.write(A+8,'<B',finished)
        if anim_kind:
            self.seed_anim();o.write(ANIM+24,'<I',[0,bits(0.),bits(0.5),0x7FC00001][anim_kind])
        if found:o.write(CD,'<I',ANIM+4)
        result=o.call(0x64C0E0,P,this=A)&255
        pose=[*o.read(PM,'<3I'),*o.read(PM+16,'<3I'),*o.read(PM+32,'<3I'),*o.read(PM+48,'<3I'),*o.read(P+0x44,'<3I'),*o.read(P+0x558,'<2I'),*o.read(UTIL,'<4I')]
        out=[result,*self.state(A),*pose];self.destroy()
        return out+[len(self.trace),*self.trace]

def main():
    args=oracle_arguments(__doc__,seed=222);r=Runner(args.exe)
    with Fixture(args.fixture) as f:
        for values in product((0,1),(8,9,10,11),(0,1),(0,1)):f.emit('C',*values,*r.constructor(*values))
        for values in product((0,1),(8,9,10,11),(0,1),(-1,0,1,2,3),(0,1)):f.emit('A',*values,*r.abort(*values))
        for values in product((8,9,10,11),(0,1),(0,1),(0,1)):f.emit('B',*values,*r.start(*values))
        for values in product((0,1),(8,9,10,11),(0,1),range(4),(0,1)):f.emit('P',*values,*r.position(*values))

if __name__=='__main__':main()
