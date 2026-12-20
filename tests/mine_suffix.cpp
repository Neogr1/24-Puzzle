#define main paired_budget_main
#include "paired_budget.cpp"
#undef main

// Offline upper-bound mining. Never use these paths as inputs to a timed comparison.
int main(int argc,char** argv){
    if(argc!=4)return 2;
    auto cases=read_cases(argv[2]);
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);
    h.fast_lines=h.lazy_partitions=true;
    int id,lower;
    std::string path;
    while(std::cin>>id>>lower>>path){
        auto c=cases.at(id-1);
        if(id!=c.id||!replay(c.b,path))return 3;
        Board b=c.b,start{};
        int best=-1000,cut=0;
        for(int i=1;i+90<=int(path.size());++i){
            reverse_corner::step(b,reverse_corner::move_id(path[i-1]));
            if(i<8||reverse_corner::corner(blank(b)))continue;
            int n=int(path.size())-i,slack=n-h(b);
            if(slack<2)continue;
            int score=5*slack-std::abs(n-74);
            if(score>best){best=score;cut=i;start=b;}
        }
        std::string result=path;
        if(cut){
            auto r=solve(start,h,warm_config(std::stod(argv[3]),path.substr(cut)));
            if(!r.found||!replay(start,r.path))return 4;
            result=path.substr(0,cut)+r.path;
        }
        if(!replay(c.b,result)||result.size()>path.size()||int(result.size())<lower)return 5;
        std::cout<<id<<','<<lower<<','<<path.size()<<','<<cut<<','<<result.size()<<','<<result<<std::endl;
    }
}
