"""Issue #51: native user-track scan/COM/file lifecycle on synthetic OS services.

Original recursion, format classification, vector bookkeeping and worker execute.
Only allocation/CRT string locale and OS/COM/filesystem boundaries are services.
N extension; R shortcut failures; S recursive scan; W worker/cancel.
"""
from exe_oracle import ExeOracle, Fixture, oracle_arguments

A = ExeOracle.DATA
PATH, VECTOR, OFFSET, SHELL, PERSIST, VT1, VT2 = [A+n for n in (0x1000,0x2000,0x2100,0x2200,0x2300,0x2400,0x2500)]
NAMES = ['a.lnk','A.LNK','file.lnk.wav','folder.lnk\\name','.lnk','link.LnK ','nomark','name.']


def digest(data):
    n = 2166136261
    for b in data:
        n = ((n ^ b) * 16777619) & 0xFFFFFFFF
    return n


def norm(s):
    while '\\\\' in s:
        s = s.replace('\\\\', '\\')
    return s.rstrip('\\')


class Oracle(ExeOracle):
    def __init__(self, exe):
        super().__init__(exe)
        self.service(0x821195, self.allocate)
        self.service(0x82119A, self.allocate)
        self.service(0x8213AE, self.free)
        self.service(0x8214BD, self.free)
        self.service(0x8229B6, self.compare)
        self.service(0x538860, lambda o,a: self.event(20))
        self.service(0x5387D0, lambda o,a: self.event(21))
        self.service(0x538900, self.open)
        self.service(0x538970, self.writefile)
        self.service(0x5389D0, lambda o,a: self.event(23,a(0)))
        imports = [(0x8580DC,lambda o,a:len(self.string(a(0))),4),
          (0x8580D4,self.copystring,8),(0x8580D8,self.concat,8),
          (0x85810C,self.first,8),(0x858104,self.next,8),(0x858100,lambda o,a:self.event(12,a(0)),4),
          (0x858108,lambda o,a:self.attributes(self.string(a(0))),4),
          (0x85834C,self.create,20),(0x8580F4,self.convert,24),
          (0x858350,lambda o,a:self.event(18),4),(0x858354,lambda o,a:self.event(19),0),
          (0x8580FC,lambda o,a:self.event(24,a(0),a(1)),8),
          (0x8580F8,lambda o,a:self.str_event(25,self.string(a(0))),4)]
        for i,(iat,fn,pop) in enumerate(imports):
            target=A+0x8000+i*16
            self.write(iat,'<I',target)
            self.service(target,fn,pop)
        self.service(A+0x9000,self.query,pop=12)
        self.service(A+0x9010,lambda o,a:self.event(7),pop=4)
        self.service(A+0x9020,self.getpath,pop=20)
        self.service(A+0x9030,lambda o,a:self.event(6),pop=4)
        self.service(A+0x9040,lambda o,a:self.event(4) or self.status(3),pop=12)

    def string(self,p):
        out=bytearray()
        while (c:=self.read(p,'<B')[0]):
            out.append(c); p+=1
        return out.decode('ascii')
    def text(self,p,s):
        self.uc.mem_write(p,s.encode('ascii')+b'\0')
    def event(self,*values):
        self.trace.extend(values); return 0
    def str_event(self,op,s):
        return self.event(op,len(s),digest(s.encode('ascii')))
    def status(self,stage):
        return 0x80004005 if self.failure==stage else 1 if self.failure==5 else 0
    def allocate(self,o,a):
        p=self.heap; self.heap+=(a(0)+15)&~15
        assert self.heap < A+0xF0000
        # Allocation at this return address is the native 260-byte shortcut buffer.
        from unicorn.x86_const import UC_X86_REG_ESP
        ret=self.read(self.uc.reg_read(UC_X86_REG_ESP),'<I')[0]
        if ret==0x4F31A3:
            self.buffers[p]=True; self.event(5)
        return p
    def free(self,o,a):
        if a(0) in self.buffers:
            del self.buffers[a(0)]; self.event(8)
    def compare(self,o,a):
        x,y=self.string(a(0)).lower(),self.string(a(1)).lower()
        return (x>y)-(x<y)
    def copystring(self,o,a):
        self.text(a(0),self.string(a(1))); return a(0)
    def concat(self,o,a):
        self.text(a(0),self.string(a(0))+self.string(a(1))); return a(0)
    def create(self,o,a):
        self.event(1)
        self.write(a(4),'<I',SHELL)
        return self.status(1)
    def query(self,o,a):
        self.event(2); self.write(a(2),'<I',PERSIST); return self.status(2)
    def convert(self,o,a):
        path=self.string(a(2)); self.str_event(3,path)
        self.uc.mem_write(a(4),path.encode('utf-16le')+b'\0\0'); return len(path)+1
    def getpath(self,o,a):
        assert a(2)==260 and a(4)==1
        self.event(9); self.text(a(1),self.target); return self.status(4)
    def entries(self,folder):
        folder=norm(folder)
        if folder==norm(self.root):
            if self.scenario==0: return []
            if self.scenario==1:return [('one.WAV',0)]
            if self.scenario==3:return [(x,0) for x in ('type.WmA','type.WmV','type.M4A','type.MOV','type.aAc','bad.mp3.dat')]
            return [('.',0x10),('..',0x10),('.hidden.ogg',0),('song.MP3',0),('nest',0x10),('shortcut.LNK',0),('bad.txt',0)]
        if folder==norm(self.root)+'\\nest': return [('child.OGG',0),('ignored.lnk',0)]
        if folder=='T\\folder': return [('via.aac',0),('ignored.lnk',0)]
        return []
    def putentry(self,p,e):
        self.zero(p,320); self.write(p,'<I',e[1]); self.text(p+44,e[0])
    def first(self,o,a):
        pattern=self.string(a(0)); self.str_event(10,pattern)
        entries=self.entries(pattern[:-4])
        if not entries:return 0xFFFFFFFF
        self.findid+=1; h=self.findid; self.finds[h]=[entries,0]
        self.putentry(a(1),entries[0]); return h
    def next(self,o,a):
        self.event(11,a(0)); entries,index=self.finds[a(0)]; index+=1; self.finds[a(0)][1]=index
        if index==len(entries):return 0
        self.putentry(a(1),entries[index]); return 1
    def attributes(self,path):
        self.str_event(13,path)
        return [0,0x10,0xFFFFFFFF][self.target_kind]
    def open(self,o,a):
        name=self.string(a(0)); self.str_event(22,name)
        self.opens+=1
        return 0 if self.open_failure==self.opens else self.opens
    def writefile(self,o,a):
        data=bytes(self.uc.mem_read(a(1),a(2)))
        self.event(14,a(0),len(data),digest(data))
        if a(0):self.files.setdefault(a(0),bytearray()).extend(data)
        return len(data)
    def reset(self,scenario=2,failure=0,target_kind=0,open_failure=0,root='R'):
        self.zero(A,0x8000)
        self.trace=[]; self.files={}; self.finds={}; self.findid=0; self.buffers={}; self.heap=A+0x10000
        self.scenario=scenario; self.failure=failure; self.target_kind=target_kind; self.open_failure=open_failure; self.opens=0
        self.root=root; self.target='T\\folder' if target_kind==1 else 'T\\target.wav'
        self.write(SHELL,'<I',VT1); self.write(PERSIST,'<I',VT2)
        self.write(VT1,'<4I',A+0x9000,0,A+0x9010,A+0x9020)
        self.write(VT2+8,'<I',A+0x9030); self.write(VT2+20,'<I',A+0x9040)
        self.write(A+4,'<B',1); self.write(A+6,'<H',9)
        self.write(A+0x14,'<I',17); self.write(A+0x18,'<i',88)
        self.write(0xBA67F4,'<i',42)
        self.text(0xB71A60,'U')
    def data(self,file):
        data=self.files.get(file,b''); return [len(data),*data]


def main():
    args=oracle_arguments(__doc__,seed=51); o=Oracle(args.exe)
    with Fixture(args.fixture) as f:
        for i,name in enumerate(NAMES):
            o.reset(); o.text(PATH,name)
            f.emit('N',i,o.call(0x4F32C0,PATH,this=A)&255)
        for failure in range(6):
            o.reset(failure=failure);o.text(PATH,'R\\link.lnk')
            result=o.call(0x4F30F0,PATH,this=A)
            values=[int(bool(result)),len(o.buffers)]
            if result:
                value=o.string(result).encode('ascii');values += [len(value),*value]
                o.call(0x8213AE,result)
            f.emit('R',failure,*values,len(o.buffers),len(o.trace),*o.trace)
        for i in range(52):
            scenario=i%4;depth=[0,1,14,15][(i//4)%4];target_kind=(i//16)%3
            root_length=1
            if i>=48: scenario,depth,target_kind,root_length=1,0,0,65526+i-48
            o.reset(scenario,target_kind=target_kind,root='R'*root_length)
            path=PATH if root_length==1 else o.heap
            if root_length>1:o.heap+=(root_length+16)&~15
            o.text(path,o.root)
            o.write(OFFSET,'<I',0xFFFFFFF0)
            count=o.call(0x4F4690,path,VECTOR,7,OFFSET,depth,this=A,count=20000000)
            begin,end=o.read(VECTOR+4,'<II')
            tracks=[]
            for p in range(begin,end,4): tracks += list(o.read(o.read(p,'<I')[0],'<IIi'))
            f.emit('S',scenario,depth,target_kind,root_length,count,o.read(OFFSET,'<I')[0],len(tracks)//3,*tracks,
                   *o.data(7),len(o.buffers),len(o.trace),*o.trace)
        for i in range(72):
            scenario,failure,open_failure=i%4,(i//4)%6,(i//24)%3
            o.reset(scenario,failure,open_failure=open_failure,root='U\\User Tracks\\')
            result=o.call(0x4F4A20,A)
            f.emit('W',scenario,failure,open_failure,result,o.read(A+0x18,'<i')[0],o.read(0xBA67F4,'<i')[0],o.read(A+4,'<B')[0],o.read(A+6,'<H')[0],
                   *o.data(1),*o.data(2),len(o.buffers),len(o.trace),*o.trace)
        o.reset();o.write(A+0x18,'<i',2);o.call(0x4F32F0,this=A)
        f.emit('C',o.read(A+0x18,'<i')[0],o.read(0xBA67F4,'<i')[0],o.read(A+4,'<B')[0],o.read(A+6,'<H')[0],len(o.trace),*o.trace)


if __name__=='__main__':main()
