#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <vector>
using namespace std;
using ll = long long;
using ull = unsigned long long;
#ifndef BLOCK
#define BLOCK 0
#endif
#ifdef STATS
ll tickets, skipped, anchors, forced, epochs, pulls, reused;
#define HIT(x) (++x)
#else
#define HIT(x) ((void)0)
#endif
static int readInt(){
    static unsigned char buf[1<<16]; static int p=0,n=0;
    auto get=[]()->int{
        if(p==n){n=(int)fread(buf,1,sizeof buf,stdin);p=0;if(!n)return -1;}
        return buf[p++];
    };
    int c=get();while(c>=0&&c<=32)c=get();
    int neg=(c=='-');if(neg)c=get();
    int v=0;while(c>='0'&&c<='9'){v=10*v+c-'0';c=get();}
    return neg?-v:v;
}
struct Op{int l,r,x,id;}; // half-open, id=-1 for an update
struct State{ll tail=0,ans=0;};
struct Point{ll y; int x;};
struct Hull{
    Point *a=nullptr;int n=0;
    inline void push(int x,ll y){
        while(n>=2){
            auto u=a[n-2],v=a[n-1];
            if((v.y-u.y)*(x-v.x)>(y-v.y)*(v.x-u.x))break;
            --n;
        }
        a[n++]={y,x};
    }
    inline ll eval(int& i,ll t)const{
        while(i+1<n && a[i+1].y-a[i].y+t*(a[i+1].x-a[i].x)>=0)++i;
        return a[i].y+t*a[i].x;
    }
};
struct Node{
    Hull pre,suf,best;ll shift=0,sum=0;
};
// Effective hull values include the node's shift. Each node is independent.
struct Cache{
    vector<Node> tr;
    vector<Point> pool;
    vector<ll> old,tmp;
    int used=0;bool ready=false;
    void layout(int p,int l,int r){
        int s=r-l;
        for(Hull *h:{&tr[p].pre,&tr[p].suf,&tr[p].best}){
            h->a=pool.data()+used;used+=s+1;
        }
        if(s>1){int m=(l+r)/2;layout(p*2,l,m);layout(p*2+1,m,r);}
    }
    void init(int s){
        int layers=1;while((1<<(layers-1))<s)++layers;
        tr.resize(4*s+4);pool.resize(3*(s*layers+2*s));old.resize(s);tmp.resize(s+1);
        used=0;layout(1,0,s);ready=false;
    }
    static void join(Hull& out,const Hull& a,ll da,const Hull& b,ll db,ll sa){
        out.n=0;
        for(int i=0;i<a.n;i++){auto v=a.a[i];out.push(v.x,v.y+da*v.x);}
        int len=a.a[a.n-1].x;
        for(int i=1;i<b.n;i++){auto v=b.a[i];out.push(len+v.x,sa+v.y+db*v.x);}
    }
    void pull(int p,int s){
        HIT(pulls);
        Node &v=tr[p],&a=tr[p*2],&b=tr[p*2+1];
        v.sum=a.sum+b.sum;v.shift=0;
        join(v.pre,a.pre,a.shift,b.pre,b.shift,a.sum);
        join(v.suf,b.suf,b.shift,a.suf,a.shift,b.sum);
        constexpr ll none=-(1LL<<60);
        fill_n(tmp.data(),s+1,none);
        for(Node* c:{&a,&b})for(int i=0;i<c->best.n;i++){
            auto u=c->best.a[i];tmp[u.x]=max(tmp[u.x],u.y+c->shift*u.x);
        }
        const auto &f=a.suf,&g=b.pre;
        int i=0,j=0;
        for(;;){
            auto u=f.a[i],w=g.a[j];int x=u.x+w.x;
            tmp[x]=max(tmp[x],u.y+a.shift*u.x+w.y+b.shift*w.x);
            if(i+1==f.n && j+1==g.n)break;
            if(i+1==f.n){++j;continue;}
            if(j+1==g.n){++i;continue;}
            int dx=f.a[i+1].x-u.x,dy=g.a[j+1].x-w.x;
            ll cmp=(f.a[i+1].y-u.y+a.shift*dx)*dy-(g.a[j+1].y-w.y+b.shift*dy)*dx;
            i+=cmp>=0;j+=cmp<=0;
        }
        v.best.n=0;
        for(int k=0;k<=s;k++)if(tmp[k]!=none)v.best.push(k,tmp[k]);
    }
    // Update all nodes bottom-up, even when an ancestor is reusable.
    // Return the common delta or a sentinel if nonuniform.
    ll sync(int p,int l,int r,const ll *a){
        constexpr ll mixed=1LL<<60;
        Node &v=tr[p];
        if(r-l==1){
            ll d=a[l]-old[l];old[l]=a[l];v.sum=a[l];v.shift=0;
            for(Hull *h:{&v.pre,&v.suf,&v.best}){
                h->a[0]={0,0};h->a[1]={a[l],1};h->n=2;
            }
            return d;
        }
        int m=(l+r)/2;
        ll x=sync(p*2,l,m,a),y=sync(p*2+1,m,r,a);
        if(ready && x==y && x!=mixed){
            HIT(reused);v.shift+=x;v.sum+=x*(r-l);return x;
        }
        pull(p,r-l);return mixed;
    }
    void refresh(int n,const ll *a){sync(1,0,n,a);ready=true;}
};
constexpr ll OFF=4000000000LL;
constexpr int D=17;
constexpr ull MASK=(1ULL<<D)-1;
static void sortTags(vector<ull>& v,vector<ull>& buf){
    int s=(int)v.size();
    if(s<96){sort(v.begin(),v.end());return;}
    if(is_sorted(v.begin(),v.end()))return;
    // LSD radix sort by tag only. Query IDs need not be ordered.
    buf.resize(s);ull diff=0;
    for(auto k:v)diff|=k^v.front();
    for(int bit=D;bit<D+33;bit+=8){
        if(!((diff>>bit)&255))continue;
        int cnt[256]={};
        for(auto k:v)++cnt[(k>>bit)&255];
        int acc=0;for(int &x:cnt){int t=x;x=acc;acc+=t;}
        for(auto k:v)buf[cnt[(k>>bit)&255]++]=k;
        v.swap(buf);
    }
}
struct Edge{
    ll high=0,low=0,best=0;
    int hi=0,lo=0,len=0;
    inline void add(int i,ll y){
        if(y>=high){high=y;hi=i;}
        if(y-low>best){best=y-low;len=i-lo;}
        if(y<low){low=y;lo=i;}
    }
};
struct Solver{
    vector<ll>a;
    vector<State> states;
    vector<ull> q,buf;
    vector<Point> mem;
    Cache cache;
    int s;
    void brute(int l,int r,ll t,State& z){
        ll x=z.tail,b=z.ans;
        for(int i=l;i<r;i++){x=max(0LL,x+a[i]+t);b=max(b,x);}
        z={x,b};
    }
    void flush(){
        if(q.empty())return;
        HIT(epochs);
        if(q.size()<=4){
            for(auto k:q)brute(0,s,ll(k>>D)-OFF,states[k&MASK]);
            q.clear();return;
        }
#ifdef EAGER
        sortTags(q,buf);
        cache.refresh(s,a.data());
        Node &root=cache.tr[1];
        Hull f=root.pre,g=root.suf;
        ll sum=root.sum,delta=root.shift;
        bool have=true;
#else
        ll delta=0;
        bool have=false;
        ull first=q.front(),lastKey=first;
        for(ull k:q){first=min(first,k);lastKey=max(lastKey,k);}
        ll l=ll(first>>D)-OFF,h=ll(lastKey>>D)-OFF;
        Hull f{mem.data()},g{mem.data()+s+1};
        Edge low,high;
        ll sum=0;
        for(int i=1;i<=s;i++){
            sum+=a[i-1];
            low.add(i,sum+i*l);high.add(i,sum+i*h);
        }
        // The two endpoint witnesses are sufficient on an affine span.
        bool affine=high.best-low.best==high.len*(h-l);
        ll fp=low.high-low.hi*l,gs=sum-low.low+low.lo*l;
        if(affine && low.hi==high.hi && low.lo==high.lo){
            for(ull k:q){
                HIT(tickets);HIT(anchors);
                ll t=ll(k>>D)-OFF;State &z=states[k&MASK];
                z.ans=max({z.ans,z.tail+fp+low.hi*t,high.best-high.len*(h-t)});
                z.tail=max(gs+(s-low.lo)*t,z.tail+sum+s*t);
            }
            q.clear();return;
        }
        f.push(low.hi,fp);g.push(s-low.lo,gs);
        for(int i=low.hi;i<high.hi;i++){
            fp+=a[i];f.push(i+1,fp);
        }
        for(int i=low.lo-1;i>=high.lo;i--){
            gs+=a[i];g.push(s-i,gs);
        }
        sortTags(q,buf);
#endif
        int ip=0,is=0,ib=0;
        ll last=-(1LL<<60),val=0;
        for(ull k:q){
            HIT(tickets);
            ll t=ll(k>>D)-OFF;State &z=states[k&MASK];
            ll p=f.eval(ip,t+delta),u=g.eval(is,t+delta),w=sum+s*t;
            ll b=max(z.ans,z.tail+p);
            z.tail=max(u,z.tail+w);
#ifndef EAGER
            // The range of prefix sums bounds every forward difference.
            ll range=p+u-w;
            if(b>=range){HIT(skipped);z.ans=b;continue;}
            if(f.a[ip].x+g.a[is].x>=s){HIT(skipped);z.ans=range;continue;}
            // The integral optimum lies between witness lines and the chord.
            b=max({b,low.best+low.len*(t-l),high.best-high.len*(h-t)});
            if(affine || b>=high.best ||
               (__int128)(high.best-low.best)*(t-l)<(__int128)(b+1-low.best)*(h-l)){
                HIT(anchors);z.ans=b;continue;
            }
#endif
            HIT(forced);
            if(t!=last){
                if(!have){cache.refresh(s,a.data());have=true;}
                Node &v=cache.tr[1];val=v.best.eval(ib,t+v.shift);last=t;
            }
            z.ans=max(b,val);
        }
        q.clear();
    }
    void solve(){
        int n=readInt(),m=readInt(),cnt=0;
        vector<int> initial(n);for(int &x:initial)x=readInt();
        vector<Op> ops;ops.reserve(m);
        for(int i=0;i<m;i++){
            int type=readInt(),l=readInt()-1,r=readInt();
            if(type==1){int x=readInt();if(x)ops.push_back({l,r,x,-1});}
            else ops.push_back({l,r,0,cnt++});
        }
        states.resize(cnt);q.reserve(cnt);buf.reserve(cnt);
        int B=BLOCK?BLOCK:max(1,int(sqrt(n)*1.3));
        a.resize(B);mem.resize(2*B+2);
        for(int L=0;L<n;L+=B){
            int R=min(n,L+B);s=R-L;cache.init(s);
            for(int i=0;i<s;i++)a[i]=initial[L+i];
            ll tag=0;
            for(auto v:ops){
                if(v.r<=L||v.l>=R)continue;
                if(v.l<=L&&v.r>=R){
                    if(v.id<0)tag+=v.x;
                    else q.push_back((ull(tag+OFF)<<D)|v.id);
                }else{
                    int l=max(v.l,L)-L,r=min(v.r,R)-L;
                    if(v.id>=0)brute(l,r,tag,states[v.id]);
                    else{
                        flush();
                        for(int i=0;i<s;i++)a[i]+=tag;
                        for(int i=l;i<r;i++)a[i]+=v.x;
                        tag=0;
                    }
                }
            }
            flush();
        }
        for(auto z:states)printf("%lld\n",z.ans);
#ifdef STATS
        fprintf(stderr,"epochs=%lld tickets=%lld range=%lld anchor=%lld fallback=%lld pull=%lld reuse=%lld\n",epochs,tickets,skipped,anchors,forced,pulls,reused);
#endif
    }
};
int main(){Solver().solve();}
