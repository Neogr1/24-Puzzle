#define WITH_ATLAS
#define WITH_LOCAL_RANK
#define WITH_CHALLENGERS
#define WITH_NEIGHBORS
#define P24_DUEL_LIBRARY
#include "../phase/duel.cpp"
#include "../robust/early.hpp"
#include <omp.h>
int main(int argc,char** argv){
    const bool retry=argc==2 && std::string(argv[1])=="--retry";
    if(argc!=1 && !retry)return 2;
    std::vector<Input> boards;
    for(std::string line;std::getline(std::cin,line);){
        Input c{int(boards.size()),-1,{}};
        std::istringstream in(line);
        for(auto& t:c.b){int v;if(!(in>>v)||v<0||v>=25)return 2;t=v;}
        std::string extra;
        if(in>>extra||!solvable(c.b)||c.b==goal())return 2;
        boards.push_back(c);
    }
    if(boards.empty())return 2;
    Heuristic h;
    h.pdbs.emplace_back("6666","db",true,true,false,0,true);
    h.fast_lines=h.lazy_partitions=true;
    prepare(h);
    const FastEdge trace{EdgeRank("research/trajectory/trace.txt")};
    std::cout<<"row,arm,pass,model,first,period,width,cutoff,ratio,upper,expanded,improvement"<<std::endl;
    #pragma omp parallel for schedule(dynamic)
    for(int j=0;j<int(boards.size())*2;++j){
        int arm=retry ? 38+j%2 : (j%2?37:33);
        const Input& c=boards[j/2];
        std::vector<PassRecord> log;
        early_search(c,h,arm,nullptr,nullptr,arm==33?nullptr:&trace,&log);
        std::ostringstream out;
        int index=0;
        for(const auto& r:log){
            auto p=r.pass;
            out<<c.id<<','<<arm<<','<<++index<<','<<p.m<<','<<p.f<<','<<p.p<<','<<p.w
               <<','<<r.cutoff<<','<<r.ratio<<','<<r.upper<<','<<r.expanded<<','<<r.improvement<<'\n';
        }
        #pragma omp critical
        std::cout<<out.str()<<std::flush;
    }
}
