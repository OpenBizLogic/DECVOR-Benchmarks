// Conditional proof segment. Accept the first "skip" rows as hypotheses,
// then check each row through "limit" inclusive. This file alone cannot
// certify a result. The driver checks coverage without any untested gaps.
#include <cstdint>
// Small stand-alone verifier, independent of the solver's search or conflict
// analysis. Each proof row is a list of joint lower bounds ending in 0.
// It is accepted only if propagating that row, the input constraints and
// previously accepted rows establishes a contradiction. A final contradiction
// with no extra restrictions is required to certify an infeasible horizon.
#include <algorithm>
#include <iostream>
#include <fstream>
#include <vector>
#include <cstring>
#include <stdexcept>
#include <ctime>
#include <numeric>
using namespace std;
constexpr int n=20, m=15, N=n*m,S=2048;
int H,len[2*N],succ[2*N],x[2*N],base[2*N],waitlist[2*N*S],pending;
uint64_t has[2*N*S/64];
struct at {int i,from,to;};
vector<at> queue_;
struct Ban{vector<int> v;int key;};
struct Witness{int id,next,prev;};
vector<int> source(1,-1),freelist;
vector<Witness> watcher;
vector<Ban> bans;
inline int inv(int i){return i>=N?i-N:i+N;}
inline int opposite(int a){int i=a/S;return S*inv(i)+H-len[i]+1-a%S;}
inline bool yes(int a){return x[a/S]>=a%S;}
void invalid(const char* msg){throw runtime_error(msg);}
void attach(int a,int w){
 watcher[w].next=waitlist[a];watcher[w].prev=-1;
 if(waitlist[a]!=-1)watcher[waitlist[a]].prev=w;
 waitlist[a]=w;has[a>>6]|=1ULL<<(a&63);
}
void unlink(int a,int w){
 int next=watcher[w].next,prev=watcher[w].prev;
 if(prev<0)waitlist[a]=next;else watcher[prev].next=next;
 if(next>=0)watcher[next].prev=prev;
}
void erase_line(int i){
 if(i<1||i>=(int)source.size())invalid("row deletion");
 int ci=source[i];if(ci<0)return;
 auto& b=bans[ci];source[i]=-1;
 for(int j=0;j<2;j++)unlink(b.v[j],b.key+j);
 b.v.clear();freelist.push_back(ci);
}
bool force(int i,int v){
 while(i>=0&&v>x[i]){
  if(v+x[inv(i)]+len[i]>H)return false;
  queue_.push_back({i,x[i]+1,v});
  x[i]=v;pending|=1<<((i%N)/n);
  v+=len[i];i=succ[i];
 }
 return true;
}
bool force_not(int a){int b=opposite(a);return force(b/S,b%S);}
bool process(int a){
 int* l=waitlist+a;
 while(*l!=-1){
  int w=*l;
  auto& B=bans[watcher[w].id];
  int k=w-B.key,other=B.v[1-k];
  if(B.v[k]!=a)invalid("bad watch");
  if(!yes(opposite(other))){
    int j=2;
    while(j<(int)B.v.size()&&yes(B.v[j]))j++;
    if(j<(int)B.v.size()){
      unlink(a,w);
      swap(B.v[k],B.v[j]);attach(B.v[k],w);continue;
    }
    if(!force_not(other))return false;
  }
  l=&watcher[w].next;
 }
 if(waitlist[a]==-1)has[a>>6]&=~(1ULL<<(a&63));
 return true;
}
// Check one machine, with the schedule viewed either forwards or backwards.
// r_i = earliest start. q_i = minimum remaining time after i.
#include <immintrin.h>
using vec=__m512i;
using Mask=__mmask32;
constexpr Mask FULL=(1u<<n)-1;
inline vec V(int k){return _mm512_set1_epi16(k);}
inline vec plusv(vec u,vec v){return _mm512_add_epi16(u,v);}
inline vec minusv(vec u,vec v){return _mm512_sub_epi16(u,v);}
inline vec maxv(vec u,vec v){return _mm512_max_epi16(u,v);}
inline Mask gt(vec u,vec v){return _mm512_cmpgt_epi16_mask(u,v)&FULL;}
int sorted[2*N];
bool sweep(int b){
 int *o=sorted+b;
 int c=inv(b);
 for(int i=1;i<n;i++){
   int k=i,t=o[i];while(k>0&&x[b+t]<x[b+o[k-1]])o[k]=o[k-1],--k;o[k]=t;
 }
 alignas(64) short R[32],Q[32],P[32],t[32],ub[32];
 vec r,q;
 vec qr=V(0),s=V(0),load=V(0),det=V(0);
 for(int j=0;j<32;j++){
   R[j]=j<n?x[b+j]:0;Q[j]=j<n?x[c+j]:0;P[j]=j<n?len[b+j]:0;
 }
 r=_mm512_load_si512(R);q=_mm512_load_si512(Q);
 vec p=_mm512_load_si512(P),end=plusv(r,p),deadline=minusv(V(H),q);
 Mask group[n],consequence[n]; int maxq=0;
 // Lane i is the set of operations whose deadline is <= D_i.
 // A separate 20-lane vector computes detectable predecessors for each job.
 for(int j=0;j<n;j++){
   int y=o[j];
   vec proj=plusv(maxv(det,V(R[y])),V(P[y]));
   Mask before=gt(end,V(H-Q[y]-P[y]))&~(1u<<y);
   det=_mm512_mask_mov_epi16(det,before,proj);
   group[j]=FULL&~gt(q,V(Q[y]));
   load=_mm512_mask_add_epi16(load,group[j],load,V(P[y]));
 }
 for(int j=0;j<n;j++){
   int y=o[j]; Mask set=group[j];
   vec proj=plusv(maxv(s,V(R[y])),V(P[y]));
   // If y is not in S and its insertion in release order would overload
   // the deadline, then y must follow all of S. The prefix before y has
   // earliest completion s; all later durations are in load.
   consequence[y]=gt(plusv(proj,load),deadline)&~set;
   s=_mm512_mask_mov_epi16(s,set,proj);
   load=_mm512_mask_sub_epi16(load,set,load,V(P[y]));
 }
 if(gt(s,deadline))return false;
 _mm512_store_si512(t,s);_mm512_store_si512(ub,maxv(r,det));
 for(int i=0;i<n;i++){
   int z=ub[i];Mask bits=consequence[i];
   while(bits){z=max(z,(int)t[__builtin_ctz(bits)]);bits&=bits-1;}
   if(z>x[b+i]&&!force(b+i,z))return false;
 }
 return true;
}
bool propagate(){
 size_t count=0;
 int m0=0;
 while(true){
   while(count<queue_.size()){
      auto entry=queue_[count++];
      int a=entry.from+S*entry.i,b=entry.to+S*entry.i;
      for(int i=a>>6;i<=(b>>6);++i){
         uint64_t f=has[i];if(i==(a>>6))f&=~0ULL<<(a&63);if(i==(b>>6))f&=~0ULL>>(63-(b&63));
         while(f){if(!process(i*64+__builtin_ctzll(f)))return false;f&=f-1;}
      }
   }
   if(!pending)return true;
   while(!(pending>>m0&1))m0=(m0+1)%m;
   pending&=~(1<<m0);
   if(!sweep(n*m0)||!sweep(n*m0+N))return false; m0=(m0+1)%m;
 }
}
bool test(const vector<int>& row){
 pending=0;queue_.clear();
 memcpy(x,base,sizeof x);
 for(int a:row)if(!force(a/S,a%S))return true;
 return !propagate();
}
bool accept(vector<int>& row){
 pending=0;queue_.clear();memcpy(x,base,sizeof x);
 vector<int> keep;
 for(int a:row){
    if(yes(opposite(a)))return true;
    if(!yes(a))keep.push_back(a);
 }
 if(keep.empty())return false;
 if(keep.size()==1){
    if(!force_not(keep[0])||!propagate())return false;
    memcpy(base,x,sizeof x);return true;
 }
 int ci=bans.size();
 if(freelist.empty()){
    bans.push_back({{},2*ci});watcher.push_back({ci,-1,-1});watcher.push_back({ci,-1,-1});
 }else{ci=freelist.back();freelist.pop_back();}
 source.back()=ci;
 for(int i=0;i<2;i++)attach(keep[i],2*ci+i);
 bans[ci].v=std::move(keep);
 return true;
}
int main(int argc,char** argv){
 if(argc<5)return 1;
 int skip=stoi(argv[3]),limit=stoi(argv[4]);
 if(skip<0||limit<=skip)invalid("invalid row range");
 ios::sync_with_stdio(false);
 int jobs,machines,tmp;
 if(!(cin>>jobs>>machines>>tmp)||n!=jobs||m!=machines)invalid("shape");
 H=stoi(argv[1]);if(H<1||H>=S)invalid("horizon");
 memset(waitlist,-1,sizeof waitlist);
 memset(succ,-1,sizeof succ);
 for(int j=0;j<n;j++){
   int prev=-1;
   for(int k=0;k<m;k++){
      int a,t;if(!(cin>>a>>t)||a<0||a>=m||t<1||t>S)invalid("task");
      int i=a*n+j;if(len[i])invalid("repeated machine");
      len[i]=len[i+N]=t;
      if(prev>=0){succ[prev]=i;succ[i+N]=prev+N;}
      prev=i;
   }
 }
 for(int i=0;i<2*N;i++)sorted[i]=i%n;
 for(int i=0;i<N;i+=n){
    int total=0;for(int j=0;j<n;j++)total+=len[i+j];
    if(total>H){cout<<"Direct machine overload"<<endl;return 0;}
 }
 bool possible=true;
 for(int i=0;i<2*N;i++)if(succ[i]>=0&&!force(succ[i],len[i]))possible=false;
 for(int i=5;i<argc;i++){
    int a=stoi(argv[i]);
    if(a<1||a/S>=2*N||a%S<1||a%S>H-len[a/S])invalid("bad assumption");

    if(!force(a/S,a%S))possible=false;
 }
 pending=(1<<m)-1;
 possible=possible&&propagate();memcpy(base,x,sizeof x);
 FILE* f=fopen(argv[2],"rb");if(!f)invalid("proof missing");
 int lines=0;clock_t t=clock();long long offset=0;
 vector<int> row;unsigned long long k=0;bool del=false,negative=false,have=false;
 static unsigned char buf[1<<18];
 while(possible&&lines<limit){
   size_t count=fread(buf,1,sizeof buf,f);if(!count)break;
   for(size_t j=0;j<count&&possible&&lines<limit;j++){
      int c=buf[j];++offset;
      if(c>='0'&&c<='9'){
         k=k*10+c-'0';if(k>0x7fffffff)invalid("overflow");have=true;continue;
      }
      if(c=='-'&&!have&&!negative){negative=true;continue;}
      if(c!=' '&&c!='\n')invalid("unrecognized character");
      if(!have)invalid("empty field");
      int a=int(k);k=0;have=false;
      if(negative){
         if(c!=' '||a<=0||a>=(int)source.size()||!row.empty())invalid("invalid deletion");
         erase_line(a);del=true;negative=false;continue;
      }
      if(a){
         if(c!=' '||del||a/S>=2*N||a%S<1||a%S>H-len[a/S])invalid("bad bound");
         row.push_back(a);continue;
      }
      if(c!='\n')invalid("unfinished line");
      if(del){del=false;continue;}
      ++lines;source.push_back(-1);
      if(lines>skip&&!test(row)){
         cerr<<"RUP failure at row "<<lines<<endl;return 2;
      }
      possible=accept(row);row.clear();
      if(lines>skip&&lines%250000==0)cerr<<"segment "<<skip<<" to "<<limit<<" accepted through "<<lines<<endl;
   }
 }
 fclose(f);
 if(possible&&lines<limit){cerr<<"proof too short"<<endl;return 3;}
 cout<<(possible?"RANGE":"CONTRADICTION")<<" "<<skip<<" "<<lines<<" "<<offset<<" "
     <<double(clock()-t)/CLOCKS_PER_SEC<<endl;
 return 0;
}
