from pathlib import Path
import subprocess as sp, random, sys, time, statistics, os
root=Path(__file__).resolve().parent
def run(mode,data):
    start=time.perf_counter()
    x=sp.run([str(root/(mode+('.exe' if os.name=='nt' else '')))],input=data,capture_output=True,check=True)
    return x.stdout,time.perf_counter()-start,x.stderr.decode().strip()

def encode(a,ops):
    return (f'{len(a)} {len(ops)}\n'+' '.join(map(str,a))+'\n'+'\n'.join(ops)+'\n').encode()
def small(seed):
    rng=random.Random(seed)
    n=rng.randint(1,120)
    a=[rng.randint(-10**9,10**9) if seed%3==0 else rng.randint(-90,70) for i in range(n)]
    b=a.copy(); ops=[];ans=[]
    for j in range(500 if seed%4 else 1300):
        l,r=sorted(rng.sample(range(n+1),2))
        if rng.random() < [0.97,0.1,0.55,0.88][seed%4]:l,r=0,n
        if rng.random()<0.48:
            v=rng.randint(max(-10**9,-2000000000-min(b[l:r])),min(10**9,2000000000-max(b[l:r]))) if seed%3==0 else rng.randint(-24,24)
            ops.append(f'1 {l+1} {r} {v}')
            for i in range(l,r):b[i]+=v
        else:
            ops.append(f'2 {l+1} {r}')
            best=tail=0
            for v in b[l:r]:tail=max(tail+v,0);best=max(best,tail)
            ans.append(best)
    data=encode(a,ops)
    for mode in ['fast','tiny','eager']:
        values=list(map(int,run(mode,data)[0].split()))
        if values!=ans:
            (root/'fail.in').write_bytes(data)
            raise AssertionError((mode,seed,next((i,x,y) for i,(x,y) in enumerate(zip(values,ans)) if x!=y)))
def large(kind):
    rng=random.Random(8989);n=100000
    if kind=='negative':a=[-1000000]*n
    elif kind=='alternating':a=[(-1)**i*900000 for i in range(n)]
    elif kind=='islands':a=[100000 if i%411 in range(175,225) else -100000 for i in range(n)]
    elif kind=='monotone':a=[(50000-i)*10000 for i in range(n)]
    else:a=[rng.randint(-10**7,10**7) for i in range(n)]
    ops=[]
    for j in range(n):
        l,r=sorted((rng.randint(1,n),rng.randint(1,n)))
        if kind=='wide':l,r=rng.randint(1,10000),rng.randint(90000,n)
        if kind=='local':r=min(n,l+350)
        if j%2:ops.append(f'2 {l} {r}')
        else:
            x=rng.choice([-1,1])*rng.randint(1,10 if kind in ('negative','islands') else 10000)
            ops.append(f'1 {l} {r} {x}')
    return encode(a,ops)
def bench(rounds):
    for kind in ['random','negative','alternating','islands','monotone','wide','local']:
        data=large(kind)
        ref,_,stats=run('stat',data)
        ts={'fast':[],'eager':[]}
        for j in range(rounds):
            for mode in list(ts)[::(-1)**j]:
                v,dt,_=run(mode,data);assert v==ref
                ts[mode].append(dt)
        f,e=map(statistics.median,ts.values())
        print(f'{kind:12} fast={f:.4f}s eager={e:.4f}s ratio={e/f:.2f}x {stats}',flush=True)
if __name__=='__main__':
    if sys.argv[1:2]==['bench']:bench(int(sys.argv[2]) if len(sys.argv)>2 else 3)
    else:
        count=int(sys.argv[1]) if len(sys.argv)>1 else 200
        for i in range(count):small(i)
        print('Kadane differential tests passed:',count,'seeds, 3 builds.')
