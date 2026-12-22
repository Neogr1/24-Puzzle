#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "../diversity/blend.hpp"
#include <iomanip>
#include "edge.hpp"
int main(int argc,char**argv){
    EdgeRank edge;
    if(argc==2&&std::string(argv[1])=="check"){
        unsigned char meta[3];Board b;
        while(std::cin.read((char*)meta,3)){
            if(!std::cin.read((char*)b.data(),25)||!valid(b)||meta[0]>=25)return 2;
            int v=edge(b,meta[0],meta[1],meta[2]);
            std::cout.write((char*)&v,sizeof(v));
        }
        return 0;
    }
    Pdb p("6666","db",true,true,false,0,true);
    Atlas atlas(p); LocalRank v1,hard("research/diversity/delta.txt");
    auto both=blend(v1,hard,2);
    const LocalRank* scores[]={&v1,&hard,&both};
    int id,k,count=0;
    std::cout<<"case,opt,first,variant,length,expanded,seconds,path\n";
    while(std::cin>>id>>k){
        Board b;
        for(auto&t:b){int v;if(!(std::cin>>v)||v<0||v>=25)return 2;t=v;}
        if(!solvable(b))return 2;
        for(int first:{0,181}){
            for(int j=0;j<4;j++){
                int arm=(j+count)%4;
                auto t=Clock::now();
                auto end=Clock::time_point::max();
                auto a=arm==3?run<true>(atlas,b,2048,first,0,181,end,&edge):run<true>(atlas,b,2048,first,0,181,end,scores[arm]);
                double sec=std::chrono::duration<double>(Clock::now()-t).count();
                if(a.moves.empty()||!replay(b,a.moves)||int(a.moves.size())<k)return 3;
                std::cout<<id<<','<<k<<','<<first<<','<<arm<<','<<a.moves.size()<<','<<a.expanded<<','<<std::setprecision(9)<<sec<<','<<a.moves<<std::endl;
            }
            ++count;
        }
    }
}
