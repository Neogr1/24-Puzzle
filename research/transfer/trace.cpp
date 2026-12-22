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
// Record the first layer losing a particular shortest path's relative state.
struct Watch: Diverse {
    mutable State target;
    std::string seq;
    mutable int lo,hi,lost=0;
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
        out<<"case,variant,first,period,width,penalty,lost,expanded,path"<<std::endl;
        for(int k=j;k<int(all.size());k+=workers){
            const auto& x=all[k];
            int type=x.type,model=type==11?0:type==15?2:1;
            for(int penalty:{0,type==3?900:3200}){
                Watch rank{{scores[model],type==8?3:type==15?2:1,penalty},{x.b,uint8_t(blank(x.b))},x.seq,0,int(x.seq.size())};
                auto a=run<true>(atlas,x.b,x.w,x.f,x.p,x.upper,Clock::time_point::max(),&rank);
                if(penalty&&a.moves!=x.seq)_exit(4);
                out<<x.i<<','<<type<<','<<x.f<<','<<x.p<<','<<x.w<<','<<penalty<<','<<rank.lost<<','<<a.expanded<<','<<a.moves<<std::endl;
            }
        }
        _exit(0);
    }
    int rc=0;for(auto pid:kids){int s;if(waitpid(pid,&s,0)!=pid||!WIFEXITED(s)||WEXITSTATUS(s))rc=1;}
    return rc;
}
