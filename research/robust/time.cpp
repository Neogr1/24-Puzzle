#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "../cross/second.hpp"

#include "../transfer/diverse.hpp"
#include "../taper/window.hpp"
#include "group.hpp"
#include "../diversity/blend.hpp"
#include <sys/wait.h>
#include <unistd.h>
#include <sched.h>
#include <iomanip>
struct Data{int i,upper;Board b;int type,f,p,w;std::string seq;};
int main(int argc,char**argv){
    if(argc!=3)return 2;
    int workers=std::stoi(argv[1]);
    std::vector<Data> all;
    Data d;
    while(std::cin>>d.i>>d.upper){
        for(auto&t:d.b){int v;if(!(std::cin>>v)||v<0||v>=25)return 2;t=v;}
        if(!solvable(d.b))return 2;
        if(!(std::cin>>d.type>>d.f>>d.p>>d.w>>d.seq)||!replay(d.b,d.seq)||int(d.seq.size())+2!=d.upper)return 2;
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
        out<<"case,repeat,local,expanded,seconds,path"<<std::endl;
        for(int k=j;k<int(all.size());k+=workers){
            const auto& x=all[k];
            if(x.type==8||x.type==15)continue; // Only lag-three groups changed.
            Window rank{{scores[x.type==11?0:1],1,x.type==3?900:3200},181,1};
            LocalWindow local{rank};
            for(int v=0;v<6;++v){
                long long n=-1;
                for(int u=0;u<2;++u){
                    bool fast=(u+v+k)%2;
                    auto start=Clock::now();
                    auto search=[&](auto* r){return run<true>(atlas,x.b,x.w,x.f,x.p,x.upper,Clock::time_point::max(),r);};
                    auto a=fast?search(&local):search(&rank);
                    double sec=std::chrono::duration<double>(Clock::now()-start).count();
                    if(a.moves!=x.seq||(n!=-1&&a.expanded!=n))_exit(4);
                    n=a.expanded;
                    out<<x.i<<','<<v<<','<<fast<<','<<n<<','<<std::setprecision(9)<<sec<<','<<a.moves<<std::endl;
                }
            }
        }
        _exit(0);
    }
    int rc=0;for(auto pid:kids){int s;if(waitpid(pid,&s,0)!=pid||!WIFEXITED(s)||WEXITSTATUS(s))rc=1;}
    return rc;
}
