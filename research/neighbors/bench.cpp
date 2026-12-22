#include "edge.hpp"
#include <chrono>
#include <iostream>
#include <vector>
#include <cstring>
struct Example {uint8_t z,a,b;p24::Board board;};
static_assert(sizeof(Example)==28);
using namespace p24;
int main(){
    EdgeRank slow;FastEdge fast(slow);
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
