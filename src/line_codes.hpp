#pragma once
#include "puzzle.hpp"
namespace p24 {
// Base-six digits encode the target coordinate of a tile already in its
// goal line (1..5), or zero for an irrelevant tile / blank.
class LineCodes {
    static constexpr std::array<int,5> powers{1,6,36,216,1296};
    static constexpr auto make_table(){
        std::array<uint8_t,7776> a{};
        for(int code=0;code<7776;++code){
            int x=code,n=0,len=0,lis[5]{};
            for(int i=0;i<5;++i){int t=x%6;x/=6;if(!t)continue;
                int j=0;while(j<len&&lis[j]<t)++j;
                lis[j]=t;if(j==len)++len;++n;
            }
            a[code]=uint8_t(2*(n-len));
        }
        return a;
    }
    static const std::array<uint8_t,7776>& table(){
        static constexpr auto a=make_table();return a;
    }
    std::array<int,10> codes{};
    int total=0;
    static int contribution(int axis,int tile,int pos){
        if(tile==BLANK)return 0;
        if(axis==0)return tile/5==pos/5?(tile%5+1)*powers[pos%5]:0;
        return tile%5==pos%5?(tile/5+1)*powers[pos/5]:0;
    }
    template<class F> static void changes(int tile,int from,int to,F f){
        for(int axis=0;axis<2;++axis){
            int a=axis?from%5:from/5,b=axis?to%5:to/5;
            int x=contribution(axis,tile,from),y=contribution(axis,tile,to);
            if(a==b){if(x!=y)f(5*axis+a,y-x);}
            else{if(x)f(5*axis+a,-x);if(y)f(5*axis+b,y);}
        }
    }
public:
    void reset(const Board& b){
        codes.fill(0);total=0;
        for(int p=0;p<N;++p){int t=b[p];codes[p/5]+=contribution(0,t,p);codes[5+p%5]+=contribution(1,t,p);}
        for(int c:codes)total+=table()[c];
    }
    int value()const{return total;}
    const std::array<int,10>& raw()const{return codes;}
    std::array<int,10> after_codes(int tile,int from,int to)const{auto c=codes;changes(tile,from,to,[&](int i,int delta){c[i]+=delta;});return c;}
    int after(int tile,int from,int to)const{
        int result=total;
        changes(tile,from,to,[&](int i,int delta){result+=int(table()[codes[i]+delta])-table()[codes[i]];});
        return result;
    }
    void move(int tile,int from,int to){
        changes(tile,from,to,[&](int i,int delta){int old=codes[i];codes[i]+=delta;total+=int(table()[codes[i]])-table()[old];});
    }
};
}
