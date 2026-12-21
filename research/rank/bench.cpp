#include "local.hpp"
#include <chrono>
#include <iostream>
#include <vector>
#include <cstring>
struct Example {uint8_t z,a,b;p24::Board board;};
static_assert(sizeof(Example)==28);
using namespace p24;
struct Fast : LocalRank{
    struct Tile {int16_t value;uint8_t f,r;};
    Tile cost[25][25];
    int16_t sq16[10000];
    Fast(){
        for(int i=0;i<10000;i++){
            sq16[i]=sq[i];
            if(int(sq16[i])!=sq[i])throw std::logic_error("table range");
        }
        for(int i=0;i<25;i++)for(int j=0;j<25;j++){
            cost[i][j]={int16_t(tile[i][j]),code[i][j],uint8_t(8-code[i][j])};
            if(int(cost[i][j].value)!=tile[i][j])throw std::logic_error("tile range");
        }
    }
    inline int block(const uint8_t* a)const{
        int w[20];
        #pragma GCC unroll 5
        for(int i=0;i<5;i++){
            #pragma GCC unroll 4
            for(int j=0;j<4;j++)w[4*i+j]=a[5*i+j]+a[5*i+j+1]*10;
        }
        int v=0;
        #pragma GCC unroll 16
        for(int i=0;i<16;i++)v+=sq16[w[i]+100*w[i+4]];
        return v;
    }
    inline int operator()(const Board& b,int z,int m,int n)const{
        uint8_t a[25],d[25];
        int v=high*std::max(m,n)+low*std::min(m,n)-tile[z][b[z]];
        #pragma GCC unroll 25
        for(int i=0;i<25;i++){
            int t=b[i];
            auto r=cost[i][t];v+=r.value;a[i]=r.f;d[t]=r.r;
        }
        a[z]=d[b[z]]=9;
        return v+block(a)+block(d);
    }
};
int main(){
    LocalRank slow;Fast fast;
    std::vector<Example> test;
    Example e;
    while(std::cin.read((char*)&e,sizeof(e))){
        if(!valid(e.board)||e.z>=25||slow(e.board,e.z,e.a,e.b)!=fast(e.board,e.z,e.a,e.b))return 2;
        test.push_back(e);
    }
    if(test.empty())return 2;
    auto run=[&](const auto& fn,int k){
        uint64_t check=0;
        auto a=std::chrono::steady_clock::now();
        for(int i=0;i<4;i++)for(const auto& x:test)check+=fn(x.board,x.z,x.a,x.b);
        double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count();
        std::cout<<k<<','<<test.size()<<','<<elapsed<<','<<check<<std::endl;
    };
    for(int j=0;j<6;j++)if(j&1){run(fast,1);run(slow,0);}else{run(slow,0);run(fast,1);}
}
