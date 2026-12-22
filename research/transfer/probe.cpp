#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "../cross/second.hpp"
#include "bidirectional.hpp"
#include "diverse.hpp"
#include "../diversity/blend.hpp"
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
    constexpr int mix[][2]={{4,0},{0,0},{2,0},{8,0},{16,0},{0,4},{2,2},{4,4},{4,2},{2,4},{1,1},{8,8}};
    struct Test{int f,p,t,w;};
    std::vector<Test> jobs;
    #ifdef PROBE_SCALE
    for(int w:{512,1024,2048,3072,4096,5120,6144,7168,8192,10240,12288,14336,16384}){
        for(Test a:std::vector<Test>{{4,0,11,w},{181,0,4,w},{-3,0,8,w},{-8,0,8,w},{0,24,4,w},{0,0,15,w},{-3,0,10,w},{-5,0,3,w},{-6,0,9,w}})jobs.push_back(a);
    }
    #elif defined(PROBE_RESIDUAL)
    // Remaining two development misses. Try different mixtures, widths, and turn depths.
    for(int w:{12288,24576,40960})for(int type:{3,4,8,11,12,13,14,15}){
        for(int p:{12,20,24,32})jobs.push_back({0,p,type,w});
        for(int f:{181,0,-1,-3,-5,-8,4,12})jobs.push_back({f,0,type,w});
    }
    #elif defined(PROBE_WIDE)
    for(int w:{8192,16384})for(int type:{0,3,4,8,9,10}){
        if(type==10&&w>8192)continue;
        for(int p:{16,24,28,32})jobs.push_back({0,p,type,w});
        for(int f:{-3,-5,-6,-8,5,181})jobs.push_back({f,0,type,w});
    }
    #elif defined(PROBE_DIVERSITY)
    for(int type=0;type<=8;type++){
        for(int p:{0,12,20,24,32})jobs.push_back({0,p,type,3072});
        for(int f:{181,-5,5})jobs.push_back({f,0,type,3072});
    }
    #else
    for(int t=0;t<12;t++)for(int m:{0,1}){
        for(int p:{0,16,28})jobs.push_back({0,p,2*t+m,2048});
        for(int f:{181,-6,6})jobs.push_back({f,0,2*t+m,2048});
    }
    #endif
    std::vector<pid_t> kids;
    for(int j=0;j<workers;++j){
        auto pid=fork();if(pid<0)return 2;
        if(pid){kids.push_back(pid);continue;}
        cpu_set_t mask;CPU_ZERO(&mask);CPU_SET(cpus[j],&mask);
        if(sched_setaffinity(0,sizeof(mask),&mask))_exit(2);
        std::ofstream out(std::string(argv[2])+"_"+std::to_string(j)+".csv");
        out<<"case,upper,first,period,variant,width,expanded,seconds,path"<<std::endl;
        for(int k=j;k<int(all.size()*jobs.size());k+=workers){
                auto& x=all[k%all.size()];
                auto [first,period,type,w]=jobs[k/all.size()];
                auto start=Clock::now();
                auto go=[&](const auto* rank){return run<true>(atlas,x.b,w,first,period,x.upper,Clock::time_point::max(),rank);};
                #ifdef PROBE_SCALE
                auto a=[&](){
                    if(type==9||type==10){
                        TwoEnds rank{atlas,scores[type==9],type==9?0:4,type==9?0:4};
                        return go(&rank);
                    }
                    int model=type==11?0:type==15?2:1;
                    Diverse rank{scores[model],type==8?3:type==15?2:1,type==3?900:3200};
                    return go(&rank);
                }();
                #elif defined(PROBE_RESIDUAL)
                int model=type<11?1:type<=12?0:2;
                int g=(type==8||type==12||type==14)?3:type==15?2:1;
                int strength=type==3?900:3200;
                Diverse rank{scores[model],g,strength};
                auto a=go(&rank);
                #elif defined(PROBE_WIDE)
                auto a=[&](){
                    if(type>=9){
                        TwoEnds rank{atlas,scores[type==9],type==9?0:4,type==9?0:4};
                        return go(&rank);
                    }
                    Diverse rank{scores[1],type?(type-1)/2:0,type?(type%2?900:3200):0};
                    return go(&rank);
                }();
                #else
                #ifdef PROBE_DIVERSITY
                Diverse rank{scores[1],type?(type-1)/2:0,type?(type%2?900:3200):0};
                #else
                TwoEnds rank{atlas,scores[type%2],mix[type/2][0],mix[type/2][1]};
                #endif
                auto a=go(&rank);
                #endif
                double elapsed=std::chrono::duration<double>(Clock::now()-start).count();
                if(!a.moves.empty()&&(!replay(x.b,a.moves)||int(a.moves.size())>=x.upper))_exit(3);
                out<<x.i<<','<<x.upper<<','<<first<<','<<period<<','<<type<<','<<w<<','<<a.expanded<<','<<std::setprecision(8)<<elapsed<<','<<a.moves<<std::endl;
                if(!out)_exit(2);
        }
        _exit(0);
    }
    int rc=0;for(auto pid:kids){int s;if(waitpid(pid,&s,0)!=pid||!WIFEXITED(s)||WEXITSTATUS(s))rc=1;}
    return rc;
}
