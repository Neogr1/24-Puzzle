// Fixed five-second runs. One CPU per input and four balanced orderings.
#define WITH_ATLAS
#define WITH_LOCAL_RANK
#define WITH_CHALLENGERS
#define WITH_NEIGHBORS
#define P24_DUEL_LIBRARY
#include "../phase/duel.cpp"
#include "run.hpp"
int main(int argc,char** argv){
    if(argc!=6)return 2;
    int mode=std::stoi(argv[1]),workers=std::stoi(argv[2]),begin=std::stoi(argv[3]),end=std::stoi(argv[4]);
    if(mode!=-4 && mode!=-3 && mode!=-2 && mode!=-1 && mode!=0 && mode!=19 && (mode<21 || mode>25))return 2;
    std::vector<Input> data;
    Input c;
    while(std::cin>>c.id>>c.known){
        for(auto&t:c.b){int p;if(!(std::cin>>p)||p<0||p>=25)return 2;t=p;}
        if(!solvable(c.b)||c.b==goal())return 2;
        data.push_back(c);
    }
    if(workers<1||begin<0||end>int(data.size())||end<=begin)return 2;
    cpu_set_t allowed;CPU_ZERO(&allowed);if(sched_getaffinity(0,sizeof(allowed),&allowed))return 2;
    std::vector<int> cpus;
    for(int i=0;i<CPU_SETSIZE;i++)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    if(workers>int(cpus.size()))return 2;
    auto start=Clock::now();
    Heuristic h;h.pdbs.emplace_back("6666","db",true,true,false,0,true);h.fast_lines=h.lazy_partitions=true;
    prepare(h);moving::check_reverse(*atlas);malloc_trim(0);
    std::cerr<<"load="<<-seconds_left(start)<<"s\n";
    std::vector<pid_t> children;
    for(int j=0;j<workers;++j){
        auto pid=fork();if(pid<0)throw std::runtime_error("fork");
        if(pid){children.push_back(pid);continue;}
        cpu_set_t mask;CPU_ZERO(&mask);CPU_SET(cpus[j],&mask);
        if(sched_setaffinity(0,sizeof(mask),&mask))_exit(2);
        std::ofstream out(std::string(argv[5])+"_"+std::to_string(j)+".csv");
        out<<"case,mode,opt,beam,corner,relative,rev,length,lower,beam_s,rev_s,tail_s,seconds,beam_e,rev_e,tail_e,passes,rss_kib,path"<<std::endl;
        const int order[4][4]={{19,21,23,22},{21,22,19,23},{22,23,21,19},{23,19,22,21}};
        for(int i=begin+j;i<end;i+=workers){
            // Fixed benchmark layout from compact.py. Only new uniform inputs
            // get a second timing for the control. No case number enters search.
            if(mode==-4){
                bool paired=(i>=546 && i<677)||(i>=1223 && i<1354);
                bool baseline_first=(i+i/4)%2;
                if(paired&&baseline_first)out<<cross_search(data[i],h,23)<<std::endl;
                out<<cross_search(data[i],h,25)<<std::endl;
                if(paired&&!baseline_first)out<<cross_search(data[i],h,23)<<std::endl;
                if(!out)_exit(3);
                continue;
            }
            if(mode==-3 || mode==-2 || mode>=24){
                int low=(mode==-3||mode==25)?24:23;
                int first=low+((i+i/4)%2);
                for(int arm:{first,2*low+1-first}){
                    if(mode>=24&&arm!=mode)continue;
                    out<<cross_search(data[i],h,arm)<<std::endl;
                    if(!out)_exit(3);
                }
                continue;
            }
            // Stagger the Latin square from one four-board block to the next.
            for(int arm:order[(i+i/4)%4]){
                if(mode==-1 ? arm==21 : (mode && mode!=arm))continue;
                if(arm==19)out<<multi_pass<true>(data[i],h,&edge_models[2],19)<<std::endl;
                else out<<cross_search(data[i],h,arm)<<std::endl;
                if(!out)_exit(3);
            }
        }
        _exit(0);
    }
    int rc=0;
    for(pid_t child:children){
        int status=0;pid_t done;
        do{done=waitpid(child,&status,0);}while(done<0 && errno==EINTR);
        if(done!=child||!WIFEXITED(status)||WEXITSTATUS(status))rc=1;
    }
    return rc;
}
