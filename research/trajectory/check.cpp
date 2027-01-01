#include "../neighbors/edge.hpp"
#include <iostream>
using namespace p24;

int main(int argc,char** argv){
    if(argc!=2)return 2;
    FastEdge rank{EdgeRank(argv[1])};
    std::array<uint8_t,86> record;
    while(std::cin.read(reinterpret_cast<char*>(record.data()),record.size())){
        int scores[3];
        for(int j=0;j<3;++j){
            const auto* x=record.data()+28*j;
            Board b;
            std::copy_n(x+3,N,b.begin());
            if(!valid(b)||x[0]>=N)return 2;
            scores[j]=rank(b,x[0],x[1],x[2]);
        }
        std::cout<<scores[2]-scores[1]<<' '<<scores[0]-scores[1]<<'\n';
    }
    return std::cin.eof()&&std::cin.gcount()==0?0:2;
}
