#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "../cross/second.hpp"
#include "../transfer/bidirectional.hpp"
#include "../transfer/diverse.hpp"
#include "../diversity/blend.hpp"
#include <sys/wait.h>
#include <unistd.h>
#include <sched.h>
#include <iomanip>
// Record the first layer losing a particular shortest path's relative state.
struct Watch: Diverse {
    mutable State target;
    std::string seq;
    mutable int lo,hi,lost=0;
    int profile;
    int limit(int depth,int)const{
        if(profile==1)return depth<36?16384:2048;
        if(profile==2)return depth<24?3072:depth<60?16384:2048;
        return 8192;
    }
    template<class Node>
    void observe(const std::vector<Node>& v,int depth,bool flip,int side)const{
        if(lost)return;
        if(flip)target.flip();
        char c=side?seq[--hi]:seq[lo++];
        int m=int(std::find(LABEL,LABEL+4,c)-LABEL)^side;
        int q=neighbor(target.z,m);
        if(q<0||m>=4)throw std::logic_error("trace");
        std::swap(target.b[target.z],target.b[q]);target.z=q;
        for(const auto& a:v)if(a.z==target.z&&a.b==target.b)return;
        lost=depth+1;
    }
};
#include "margin.hpp"
struct Data{int i,upper;Board b;int type,f,p,w;std::string seq;};
int main(int argc,char**argv){
    if(argc!=3&&argc!=4)return 2;
    std::string mode=argc==4?argv[3]:"original";
    bool offsets=mode=="offsets", margins=mode=="margins";
    if(!offsets&&!margins&&mode!="original")return 2;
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
        out<<"case,schedule,profile,lost,expanded,path";
        if(margins)out<<",gap,pdb,tile,block,edge,access";
        out<<std::endl;
        int fs[]={181,0,0,0,0,-5,5,0,0,12};
        int ps[]={0,0,24,16,32,0,0,4,8,24};
        if(offsets){
            // Start forward, then alternate from an offset with a short period.
            int start[]={2,4,6,8,10,12,3,5,7,9};
            int period[]={8,8,8,8,8,8,4,6,10,12};
            std::copy_n(start,10,fs);
            std::copy_n(period,10,ps);
        }
        constexpr int weights[]={0,40,100};
        int passes=offsets?10:margins?10*int(std::size(weights)):40;
        for(int k=j;k<int(all.size())*passes;k+=workers){
            const auto& x=all[k%all.size()];
            int v=k/all.size(),p=offsets?4:v/10,s=v%10;
            if(margins){
                Watch watch{{scores[1],1,0},{x.b,uint8_t(blank(x.b))},x.seq,0,int(x.seq.size()),0,0};
                Margin rank{watch,atlas,weights[p]};
                auto a=run<true>(atlas,x.b,16384,fs[s],ps[s],x.upper,Clock::time_point::max(),&rank);
                out<<x.i<<','<<s<<','<<rank.weight<<','<<rank.lost<<','<<a.expanded<<','<<a.moves
                   <<','<<rank.gap<<','<<rank.pdb<<','<<rank.tile<<','<<rank.block<<','<<rank.edge
                   <<','<<rank.access<<std::endl;
                continue;
            }
            Watch rank{{scores[1],1,p==3?3200:0},{x.b,uint8_t(blank(x.b))},x.seq,0,int(x.seq.size()),0,p};
            auto a=run<true>(atlas,x.b,16384,fs[s],ps[s],x.upper,Clock::time_point::max(),&rank);
            out<<x.i<<','<<s<<','<<p<<','<<rank.lost<<','<<a.expanded<<','<<a.moves<<std::endl;
        }
        _exit(0);
    }
    int rc=0;for(auto pid:kids){int s;if(waitpid(pid,&s,0)!=pid||!WIFEXITED(s)||WEXITSTATUS(s))rc=1;}
    return rc;
}
