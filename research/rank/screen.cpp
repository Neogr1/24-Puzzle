#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "local.hpp"
#include <iomanip>
int main(int argc,char**argv){
    Pdb p("6666","db",true,true,false,0,true);
    Atlas atlas(p);LocalRank rank;
    int id,k,count=0;
    if(argc==2)rank=LocalRank(argv[1]);
    std::cout<<"case,opt,first,variant,length,expanded,seconds,path\n";
    while(std::cin>>id>>k){
        Board b;
        for(auto&t:b){int v;if(!(std::cin>>v)||v<0||v>=25)return 2;t=v;}
        if(!solvable(b))return 2;
        for(int first:{0,181})for(int j=0;j<3;j++){
            int arm=(j+count)%3;rank.bonus=arm==2?1600:0;
            if(argc==2 && arm!=1)continue;
            auto t=Clock::now();
            auto a=arm?run<true>(atlas,b,2048,first,0,181,Clock::time_point::max(),&rank):run<true>(atlas,b,2048,first,0,181);
            double sec=std::chrono::duration<double>(Clock::now()-t).count();
            if(a.moves.empty()||!replay(b,a.moves)||int(a.moves.size())<k)return 3;
            std::cout<<id<<','<<k<<','<<first<<','<<arm<<','<<a.moves.size()<<','<<a.expanded<<','<<std::setprecision(9)<<sec<<','<<a.moves<<std::endl;
        }
        ++count;
    }
}
