#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "second.hpp"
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
    LocalRank h("research/diversity/delta.txt"),base,both=blend(base,h,2);
    Second second;
    Second extended[]={second,soften(second,FastEdge(normal),1),soften(second,FastEdge(normal),3)};
    struct Test{int f,p,t,w;};
    std::vector<Test> jobs;
    auto add=[&](int f,int p,int t,int w){jobs.push_back({f,p,t,w});};
    #ifdef P24_NARROW
    for(int w:{512,1024,1536})for(int t:{0,1,2,3,4,8}){
        for(int k:{8,12,16,20,24,32})add(0,k,t,w);
        for(int f:{-2,-4,-6,2,4,6})add(f,0,t,w);
    }
    if(jobs.size()!=216)return 3;
    #else
    for(int w:{2048,4096,8192}){
        add(0,0,4,w);add(0,16,3,w);add(0,32,3,w);add(0,0,1,w);add(0,24,0,w);add(0,32,0,w);
        for(int p:{8,12,16,20,24,32})add(0,p,1,w);
        add(181,0,1,w);
        for(int f:{8,-8,16,-16})add(f,0,2,w);
        add(0,16,2,w);add(0,32,2,w);
    }
    for(int f:{0,181,8,-8})add(f,0,6,4096);
    for(int p:{16,24,32})add(0,p,6,4096);
    for(int t:{7,8}){
        for(int f:{0,181,8,-8,16,-16})add(f,0,t,4096);
        for(int p:{8,12,16,20,24,32})add(0,p,t,4096);
    }
    add(0,0,4,16384);add(0,16,3,16384);add(0,32,3,16384);
    add(0,24,0,16384);add(0,32,1,16384);add(0,16,1,16384);
    add(8,0,2,8192);add(-8,0,2,16384);add(181,0,2,32768);add(0,0,2,32768);
    for(int w:{9216,11264,13312}){
        add(0,0,4,w);add(0,32,3,w);add(0,24,0,w);add(-8,0,2,w);add(0,20,1,w/2);add(0,16,3,w);
    }
    if(jobs.size()!=116)return 3;
    // Independent follow-up on shorter, shifted intervals, after freezing all timed modes.
    for(int t:{1,2,8}){
        for(int f:{1,-1,3,-3,5,-5,10,-10,12,-12,20,-20})add(f,0,t,3072);
        for(int f:{1,4,8,12})for(int p:{12,24})add(f,p,t,3072);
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
                auto a=type<3?go(&scores[type]):type<6?go(type==3?&both:&h):go(&extended[type-6]);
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
