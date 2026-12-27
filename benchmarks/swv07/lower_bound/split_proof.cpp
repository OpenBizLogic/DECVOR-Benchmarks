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
 waitlist[a]=w;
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
 return true;
}
// Check one machine, with the schedule viewed either forwards or backwards.
// r_i = earliest start. q_i = minimum remaining time after i.
bool sweep(int b){
 int o[n],d[n],r[n],q[n],p[n],next[n];
 for(int i=0;i<n;i++){
    o[i]=d[i]=i;
    r[i]=next[i]=x[b+i];q[i]=x[inv(b+i)];p[i]=len[b+i];
 }
 sort(o,o+n,[&](int i,int j){return r[i]<r[j];});
 sort(d,d+n,[&](int i,int j){return q[i]>q[j];});
 // If i followed by j cannot fit, j must precede i.
 for(int i=0;i<n;i++){
   int t=0;
   for(int j:o)if(i!=j&&r[i]+p[i]+p[j]+q[j]>H)t=max(t,r[j])+p[j];
   next[i]=max(next[i],t);
 }
 // Obligatory completion times. S is the set with q_j >= cutoff.
 // If C(S+i)>D then no member of S can follow i. Release i no earlier
 // than the earliest possible completion of S. Earliest completion here
 // is computed ignoring other constraints by serving jobs in release order.
 for(int a=0;a<n;a++){
   int cutoff=q[d[a]],D=H-cutoff,jobs=0;
   if(a+1<n&&q[d[a+1]]==cutoff)continue;
   int t=0;
   for(int i:o)if(q[i]>=cutoff){t=max(t,r[i])+p[i];jobs+=p[i];}
   if(t>D)return false;
   for(int i=0;i<n;i++)if(q[i]>=cutoff){
      int load=0,minEnd=H+1;
      for(int j=0;j<n;j++)if(q[j]>=cutoff&&r[j]+p[j]>r[i]){
         load+=p[j];if(i!=j)minEnd=min(minEnd,r[j]+p[j]);
      }
      if(load+r[i]>D)next[i]=max(next[i],minEnd);
   }
   int prefix=0,remaining=jobs;
   for(int i:o){
      if(q[i]>=cutoff){
        prefix=max(prefix,r[i])+p[i];
        remaining-=p[i];
      }else if(max(prefix,r[i])+p[i]+remaining>D){
        next[i]=max(next[i],t);
      }
   }
 }
 for(int i=0;i<n;i++)if(!force(b+i,next[i]))return false;
 return true;
}
bool propagate(){
 size_t count=0;
 int m0=0;
 while(true){
   while(count<queue_.size()){
      auto entry=queue_[count++];
      for(int a=entry.from+S*entry.i;a<=entry.to+S*entry.i;a++)if(waitlist[a]!=-1&&!process(a))return false;
   }
   if(!pending)return true;
   while(!(pending>>m0&1))m0=(m0+1)%m;
   pending&=~(1<<m0);
   if(!sweep(n*m0)||!sweep(n*m0+N))return false;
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
 if(argc<3)return 1;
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
 bool possible=true;
 for(int i=0;i<2*N;i++)if(succ[i]>=0&&!force(succ[i],len[i]))possible=false;
 for(int i=3;i<argc;i++){
    int a=stoi(argv[i]);
    if(a<1||a/S>=2*N||a%S<1||a%S>H-len[a/S])invalid("bad assumption");
    cout<<"ASSUME "<<a<<endl;
    if(!force(a/S,a%S))possible=false;
 }
 pending=(1<<m)-1;
 possible=possible&&propagate();memcpy(base,x,sizeof x);
 ifstream f(argv[2]);if(!f)invalid("proof missing");
 int lines=0;clock_t t=clock();
 while(possible){
    vector<int> row;int a;bool del=false;
    while((f>>a)&&a){
      if(a<0){
         if(!row.empty()||a<=-(int)source.size())invalid("deletion range");
         erase_line(-a);del=true;continue;
      }
      if(del||a/S>=2*N||a%S<1||a%S>H-len[a/S])invalid("bad bound");
      row.push_back(a);
    }
    if(!f)break;
    if(del)continue;
    ++lines;source.push_back(-1);
    if(!test(row)){
       cerr<<"row "<<lines<<" failed to imply contradiction\n";return 2;
    }
    possible=accept(row);
    if(lines%25000==0)cout<<lines<<" rows checked in "<<double(clock()-t)/CLOCKS_PER_SEC<<" CPU seconds\n"<<flush;
 }
 if(possible){
   cerr<<"No unconditional contradiction after "<<lines<<" rows.\n";return 3;
 }
 cout<<(argc==3?"INFEASIBILITY CHECKED":"CONDITIONAL INFEASIBILITY CHECKED")<<" horizon "<<H<<" rows "<<lines<<" CPU "<<double(clock()-t)/CLOCKS_PER_SEC<<endl;
 return 0;
}
