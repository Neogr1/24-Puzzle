#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "edge.hpp"
#include <sys/wait.h>
#include <unistd.h>
#include <sched.h>
#include <iomanip>
struct Data{int i,upper;Board b;};
int main(int argc,char**argv){
    if(argc!=3)return 2;
    int workers=std::stoi(argv[1]);
    std::vector<Data> all;
    Data d;
    while(std::cin>>d.i>>d.upper){
        for(auto&t:d.b){int v;if(!(std::cin>>v)||v<0||v>=25)return 2;t=v;}
        if(!solvable(d.b))return 2;
        all.push_back(d);
    }
    cpu_set_t allowed; CPU_ZERO(&allowed);if(sched_getaffinity(0,sizeof(allowed),&allowed))return 2;
    std::vector<int> cpus;
    for(int i=0;i<CPU_SETSIZE;++i)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    if(workers<1||workers>int(cpus.size()))return 2;
    Pdb p("6666","db",true,true,false,0,true);
    Atlas atlas(p);
    EdgeRank hard,normal("research/neighbors/easy.txt");
    FastEdge scores[]={FastEdge(hard),FastEdge(mix_edge(hard,normal,1)),FastEdge(mix_edge(hard,normal,3))};
    std::vector<pid_t> kids;
    for(int j=0;j<workers;++j){
        auto pid=fork();if(pid<0)return 2;
        if(pid){kids.push_back(pid);continue;}
        cpu_set_t mask;CPU_ZERO(&mask);CPU_SET(cpus[j],&mask);
        if(sched_setaffinity(0,sizeof(mask),&mask))_exit(2);
        std::ofstream out(std::string(argv[2])+"_"+std::to_string(j)+".csv");
        out<<"case,upper,first,period,variant,width,expanded,seconds,path"<<std::endl;
        for(int k=j;k<int(all.size())*3;k+=workers){
            auto& x=all[k/3];
            auto test=[&](int first,int period,int type,int w=8192){
                const auto& r=scores[type];
                auto start=Clock::now();
                auto a=run<true>(atlas,x.b,w,first,period,x.upper,Clock::time_point::max(),&r);
                double elapsed=std::chrono::duration<double>(Clock::now()-start).count();
                if(!a.moves.empty()&&(!replay(x.b,a.moves)||int(a.moves.size())>=x.upper))_exit(3);
                out<<x.i<<','<<x.upper<<','<<first<<','<<period<<','<<type<<','<<w<<','<<a.expanded<<','<<std::setprecision(8)<<elapsed<<','<<a.moves<<std::endl;
                if(!out)_exit(2);
            };
            int type=k%3;
            for(int f:{0,181,8,-8,16,-16})test(f,0,type,16384);
            for(int t:{8,16,24,32})test(0,t,type,16384);
            for(int f:{0,181})test(f,0,type,32768);
        }
        _exit(0);
    }
    int rc=0;for(auto pid:kids){int s;if(waitpid(pid,&s,0)!=pid||!WIFEXITED(s)||WEXITSTATUS(s))rc=1;}
    return rc;
}
