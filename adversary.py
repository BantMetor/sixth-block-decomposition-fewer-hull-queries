"""Run after test.py builds have been compiled. No third-party packages."""
from test import encode, run
from statistics import median
def compare(data,answer):
    for mode in ['fast','tiny','eager']:
        out=run(mode,data)[0]
        assert list(map(int,out.split()))==answer,mode

def limits():
    # Last partial modification rebases the first block at -2e9.
    # Exercise tags differing by 4e9 and a 2e14 answer.
    n=100000
    ops=['1 1 100000 -1000000000','1 1 1 1','1 1 1 -1']
    expected=[]
    for direction in [1,-1]*15:
        for j in range(4):
            ops.append(f'1 1 100000 {direction*10**9}')
            ops.append('2 1 100000')
            expected.append(n*max(0,(-2+j+1 if direction==1 else 2-j-1)*10**9))
    compare(encode([-10**9]*n,ops),expected)
    # Rebase exactly at the positive limit, too.
    ops=['1 1 100000 1000000000','1 1 1 -1','1 1 1 1']
    expected=[]
    for direction in [-1,1]*15:
        for j in range(4):
            ops.append(f'1 1 100000 {direction*10**9}')
            ops.append('2 1 100000')
            expected.append(n*max(0,(-2+j+1 if direction==1 else 2-j-1)*10**9))
    compare(encode([10**9]*n,ops),expected)
    print('Limit cases passed')

def hard():
    # Each length-410 tile has an isolated 1-term optimum at x=0
    # and a different 3-term optimum at x=300, with the empty optimum at -300.
    n=100000
    a=[-1000000]*n
    for i in range(0,n-410,410):
        a[i+40]=240
        a[i+80:i+83]=[50]*3
    ops=[];answers=[]
    for j in range(10000):
        pos=1+(j%243)*410+2
        ops += [f'1 {pos} {pos} 1','1 1 100000 -300','2 1 100000',
                '1 1 100000 300','2 1 100000','2 1 100000',
                '1 1 100000 300','2 1 100000','1 1 100000 -300','2 1 100000']
        answers.extend([0,240,240,1050,240])
    data=encode(a,ops)
    ref,_,stats=run('stat',data)
    assert list(map(int,ref.split()))==answers
    times={'fast':[],'eager':[]}
    for j in range(3):
        for mode in list(times)[::(-1)**j]:
            out,elapsed,_=run(mode,data);assert out==ref
            times[mode].append(elapsed)
    print(stats)
    print('hard:', {k:round(median(v),4) for k,v in times.items()})
if __name__=='__main__':
    limits()
    hard()
