"""Police scanner slot/lifecycle helpers, original state and aliased dialogue arrays.

Only audio hardware loads/queries and frontend output are substituted. Streaming busy,
StopSoundAndForget, Reset and entity/base-scratch destructors execute in the EXE.
"""
import random
from exe_oracle import ExeOracle,Fixture,bits,oracle_arguments
A=ExeOracle.DATA
B,SOUND,SRC1,SRC2=(A+n*0x1000 for n in range(1,5))
FIRST,SECOND,STATES,CURRENT=0xB61D34,0xB61D20,0xB61D14,0xB61D10


def main():
    args=oracle_arguments(__doc__,seed=281);o=ExeOracle(args.exe);rng=random.Random(args.seed)
    trace=[];ready=[0];mode=[0]
    def selector():return {0:0,FIRST:1,SECOND:2}[o.read(CURRENT,'<I')[0]]
    def controller():return {0:0,A:11,B:22}[o.read(0xB61D48,'<I')[0]]
    def load(oracle,arg):
        trace.extend([1,arg(0),arg(1),arg(2),selector()])
        if mode[0]==1:o.write(0xB76850,'<B',1)
        elif mode[0]==2:o.write(CURRENT,'<I',SECOND if selector()==1 else FIRST)
    def loaded(oracle,arg):
        trace.extend([2,arg(0),arg(1),arg(2),selector()])
        return (ready[0]>>(arg(2)-33))&1
    def frontend(oracle,arg):
        assert [arg(i) for i in range(3)]==[48,0,bits(1.)]
        trace.extend([3,o.read(0xB7CB84,'<I')[0],o.read(0xB61D4C,'<h')[0],controller(),selector(),
                      int(o.read(0xB61D00,'<I')[0]!=0),o.read(0xB61CFC,'<B')[0],o.read(0xB61CF8,'<I')[0],
                      o.read(SOUND+0x56,'<H')[0],o.read(SOUND+0x68,'<h')[0]])
        if mode[0]==3:o.write(0xB7CB84,'<I',(o.read(0xB7CB84,'<I')[0]+17)&0xFFFFFFFF)
    o.service(0x4D8ED0,load,pop=12);o.service(0x4D8EF0,loaded,pop=12);o.service(0x506EA0,frontend,pop=12)
    def state():
        return [o.read(0xB61D4C,'<h')[0],controller(),selector(),int(o.read(0xB61D00,'<I')[0]!=0),
                o.read(0xB61D4E,'<B')[0],o.read(0xB61CFC,'<B')[0],o.read(0xB61D50,'<I')[0],
                o.read(0xB61CF8,'<I')[0],o.read(0xB61D04,'<h')[0],*o.read(0xB61D08,'<II'),
                *o.read(FIRST,'<10h'),*o.read(SECOND,'<10h'),*o.read(STATES,'<5h'),
                o.read(0xB7CB84,'<I')[0],o.read(0xB76850,'<B')[0],
                o.read(SOUND+0x56,'<H')[0],o.read(SOUND+0x68,'<h')[0],int(o.read(SOUND+4,'<I')[0]!=0)]
    edge=[-32768,-1,0,1,2,32767]
    with Fixture(args.fixture) as f:
        for i in range(384):
            playback=[0,0,1,2,4,7,-1,32767][(i//6)%8];current=(i//3)%3;cont=i%3
            has_sound=rng.randrange(2);disabled=rng.choice([0,1,128]);stopping=rng.choice([0,1,255])
            now=rng.choice([0,1,10000,0xFFFFFFFE,0xFFFFFFFF]);deadline=rng.choice([0,1,10000,0xFFFFFFFE,0xFFFFFFFF])
            wide=rng.randrange(2);busy=rng.randrange(2);requested=rng.choice([-1,0,5,6,2147483647]);gap=rng.choice([-2147483648,-1,0,1,10000,2147483647])
            ready[0]=rng.randrange(32);alias_a=rng.randrange(3);alias_b=rng.randrange(3);operation=i%6
            soundflags=rng.choice([0,4,0x8004,0xFFFF]);sound_entity=rng.randrange(2);mode[0]=(i//6)%4
            statuses=[rng.choice([-32768,0,1,2,3,4,5,6,32767]) for _ in range(5)]
            arrays=[[rng.choice(edge) for _ in range(10)] for _ in range(4)]
            volume=bits(rng.choice([-8.,-0.,0.,4.]));section=rng.choice([-32768,-1,0,1,32767]);start=rng.getrandbits(32);abort=rng.getrandbits(32)
            inputs=[playback,current,cont,has_sound,disabled,stopping,now,deadline,wide,busy,requested,gap,
                    ready[0],alias_a,alias_b,operation,soundflags,sound_entity,mode[0],*statuses,
                    *sum(arrays,[]),volume,section,start,abort]
            assert len(inputs)==68
            o.zero(A,0x100);o.zero(B,0x100);o.zero(SOUND,0x100)
            for address,data in zip([FIRST,SECOND,SRC1,SRC2],arrays):o.write(address,'<10h',*data)
            o.write(STATES,'<5h',*statuses)
            o.write(CURRENT,'<I',[0,FIRST,SECOND][current]);o.write(0xB61D4C,'<h',playback)
            o.write(0xB61D48,'<I',[0,A,B][cont]);o.write(0xB61D00,'<I',SOUND if has_sound else 0)
            o.write(0xB61D4E,'<B',disabled);o.write(0xB61CFC,'<B',stopping);o.write(0xB61D50,'<I',deadline)
            o.write(0xB61CF8,'<I',volume);o.write(0xB61D04,'<h',section);o.write(0xB61D08,'<II',start,abort)
            o.write(0xB7CB84,'<I',now);o.write(0xB6F065,'<B',wide);o.write(0xB76850,'<B',busy)
            o.write(0x8E4CB8,'<i',requested);o.write(0x8C8140,'<i',gap)
            o.write(SOUND+0x56,'<H',soundflags);o.write(SOUND+4,'<I',A if sound_entity else 0)
            trace.clear();out=[o.call(0x4E6C00)&255]
            o.call(0x4E6DB0);out.append(o.call(0x4E6C00)&255)
            o.call(0x4E6B60,[SRC1,FIRST,SECOND][alias_a],[SRC2,FIRST,SECOND][alias_b])
            o.call(0x4E6BC0,this=A);out.extend(state())
            o.write(STATES,'<5h',*statuses)
            o.call(0x4E6CD0);out.extend(state())
            ready[0]^=31;o.call(0x4E6CD0);out.extend(state())
            if operation==0:o.call(0x4E6C30)
            elif operation==1:o.call(0x4E6DC0,0)
            elif operation==2:o.call(0x4E6DC0,1)
            elif operation==3:o.call(0x4E6E90)
            else:o.call(0x4E6E00,this=A if operation==4 else B)
            out.extend([*state(),len(trace),*trace]);f.emit('S',*inputs,*out)
    print('police_scanner_slots: original helpers, streaming busy and sound stop; hardware/frontend boundaries only')


if __name__=='__main__':main()
