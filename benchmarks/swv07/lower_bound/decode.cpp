// Text trace decompressor. Read a single .pack from stdin, write decimal
// proof rows to stdout. No scheduling, optimization or proof checking.
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
using namespace std;
using U=uint32_t;
struct Counts {unsigned short a,b;};
Counts model[1u<<22];
U lo,hi=~0u,code;
int byteIn(){
    int ch=getchar_unlocked();
    if(ch==EOF)throw runtime_error("unexpected end of compressed file");
    return ch;
}
U bit(U c){
    Counts &f=model[c];
    U n=f.a+f.b;
    U p=(4096u*f.a+2048)/(n+1);
    U pivot=lo+U((uint64_t(hi-lo)*p)>>12);
    U value=code<=pivot;
    if(value){hi=pivot; ++f.a;}
    else{lo=pivot+1; ++f.b;}
    if(n>=220){f.a=(f.a+1)/2;f.b=(f.b+1)/2;}
    while((lo>>24)==(hi>>24)){
        lo<<=8;hi=(hi<<8)|255;code=(code<<8)|byteIn();
    }
    return value;
}
U field(U c,U width){
    U x=1;
    for(U j=0;j<width;j++)x=2*x+bit(c+x);
    return x-(1u<<width);
}
U natural(U c){
    U k=0,x=1;
    while(bit(c+k))if(++k>=31)throw runtime_error("integer too large");
    for(U j=k;j;j--)x=2*x+bit(c+32+k*32+j);
    return x-1;
}
struct History{
    U a[4];
    void remember(U value){
        int j=0;
        while(j<3&&a[j]!=value)++j;
        for(;j;j--)a[j]=a[j-1];
        a[0]=value;
    }
};
History memory[1u<<18];
U lastColumn[128],ring[1u<<20],countRead;
int main(){
    for(int j=0;j<4;j++)code=(code<<8)|byteIn();
    U i=0,prev=0,older=0,del=0;
    for(;;){
        U col=min(i,127u);
        U tag=field(4*col+(del?512:0),2);
        if(tag==3)break;
        if(tag==2){
            fputs_unlocked("0\n",stdout);
            i=prev=older=del=0;
            continue;
        }
        U v;
        if(tag==1){
            U delta=natural(2048+(del?1024:0));
            if(delta>=0x3fffffffu||delta>0x7fffffffu-del)throw runtime_error("bad deletion");
            v=(del+=delta);
            putchar_unlocked('-');
        }else{
            History &a=memory[(prev*9283791u)>>15];
            History &b=memory[(1u<<17)+(((prev*990911u)^(older*913919u))>>15)];
            U dict[]={b.a[0],a.a[0],lastColumn[col],a.a[1],b.a[1],a.a[2],a.a[3]};
            U block=col<12?col:(col<20?12:13);
            U ix=field(4096+8*(4096*block+((prev*905231u)>>20)),3);
            if(ix<7)v=dict[ix];
            else if(bit(600000+col))v=field(1u<<21,21);
            else{
                U age=1+natural(610000+1024*min(col,10u));
                if(age>countRead||age>=1u<<20)throw runtime_error("invalid back reference");
                v=ring[(countRead+1-age)&((1u<<20)-1)];
            }
            if(!v)throw runtime_error("zero literal");
            a.remember(v);b.remember(v);
            lastColumn[col]=v;
            ring[(++countRead)&((1u<<20)-1)]=v;
            older=prev;prev=v;
        }
        char buf[16];
        auto end=to_chars(buf,buf+15,v).ptr;
        *end++=' ';
        fwrite_unlocked(buf,1,end-buf,stdout);
        ++i;
    }
    if(i)throw runtime_error("incomplete row");
    return fflush(stdout)||ferror(stdout);
}
