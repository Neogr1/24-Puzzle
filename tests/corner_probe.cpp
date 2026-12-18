#include "search.hpp"
#include "reverse_corner.hpp"
#include "root_bounded_dfs.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <sys/wait.h>
#include <unistd.h>
#include <sched.h>
using namespace p24;
struct Entry {Board start; int id,ref; std::string path;};
struct Prefix {std::string moves;reverse_corner::Problem problem;int gap;};
void generate(const Board& b,const Heuristic& h,const std::string& moves,int target,int maxlen,std::vector<Prefix>& out){
    if(reverse_corner::corner(blank(b))){
        auto p=reverse_corner::normalize(b);
        int rem=target-int(moves.size());
        if(h(p.board)<=rem)out.push_back({moves,p,rem-h(p.board)});
        return;
    }
    if(int(moves.size())>=maxlen)return;
    for(int m=0;m<4;m++){
        if(neighbor(blank(b),m)<0||(!moves.empty()&&moves.back()==LABEL[m^1]))continue;
        Board c=b;reverse_corner::step(c,m);
        generate(c,h,moves+LABEL[m],target,maxlen,out);
    }
}
void run(Entry c,const Heuristic& h,int budget){
    auto start=Clock::now(),end=start+std::chrono::seconds(budget);
    std::vector<Prefix> items;
    int z=blank(c.start),dist=std::min({md(z,0),md(z,4),md(z,20),md(z,24)});
    int target=int(c.path.size())-2;
    generate(c.start,h,"",target,dist,items);
    std::stable_sort(items.begin(),items.end(),[](auto& a,auto& b){return a.gap<b.gap;});
    std::ofstream f("results/corner_"+std::to_string(c.id)+".csv");
    f.exceptions(std::ios::badbit|std::ios::failbit);
    f<<"case,ref,target,count,index,prefix,gap,status,elapsed,expanded,path\n";
    for(size_t i=0;i<items.size();++i){
        auto& x=items[i];auto& p=x.problem;
        auto now=Clock::now();if(now>=end)break;
        auto limit=now+(end-now)/long(items.size()-i);
        RootBoundedDFS d(p.board,h,1u<<23);
        auto status=d.run(target-int(x.moves.size()),limit);
        using S=RootBoundedDFS::Status;
        std::string path;
        if(status==S::found){
            path=x.moves+reverse_corner::from_reverse(d.path(),p.rotation);
            if(int(path.size())<c.ref||int(path.size())>target||!replay(c.start,path))throw std::logic_error("bad witness");
        }
        f<<c.id<<','<<c.ref<<','<<target<<','<<items.size()<<','<<i<<','<<x.moves<<','<<x.gap<<','<<(status==S::found?"found":status==S::deadline?"timeout":"exhausted")<<','<<std::fixed<<std::setprecision(6)<<std::chrono::duration<double>(Clock::now()-start).count()<<','<<d.expanded()<<','<<path<<std::endl;
        if(status==S::found)break;
    }
}
int main(int argc,char **argv){
    if(argc<5)return 1;
    std::ifstream in(argv[2]);std::string line;
    std::vector<Entry> cases;
    while(std::getline(in,line)){
        std::istringstream s(line);Entry c{};s>>c.id>>c.ref;
        for(auto& v:c.start){int t;if(!(s>>t)||t<0||t>24)return 1;v=t;}
        if(!(s>>c.path)||!solvable(c.start)||!replay(c.start,c.path))return 1;
        cases.push_back(c);
    }
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    cpu_set_t allowed;CPU_ZERO(&allowed);if(sched_getaffinity(0,sizeof(allowed),&allowed))return 1;
    std::vector<int> cores;for(int k=0;k<CPU_SETSIZE;++k)if(CPU_ISSET(k,&allowed))cores.push_back(k);
    if(argc-4>int(cores.size()))return 1;
    for(int i=4;i<argc;i++){
        auto it=std::find_if(cases.begin(),cases.end(),[&](const Entry& e){return e.id==std::stoi(argv[i]);});
        if(it==cases.end())return 1;
        auto pid=fork();if(pid<0)return 1;
        if(pid==0){cpu_set_t a;CPU_ZERO(&a);CPU_SET(cores.at(i-4),&a);if(sched_setaffinity(0,sizeof(a),&a))_exit(2);
            run(*it,h,std::stoi(argv[3]));_exit(0);}
    }
    int bad=0;for(int i=4;i<argc;i++){int s=0;if(wait(&s)<0||s)bad=1;}return bad;
}
