// Paired 4.9s restarts on the same logical CPU, alternating execution order.
#define WITH_ATLAS
#define WITH_LOCAL_RANK
#define WITH_CHALLENGERS
#define WITH_NEIGHBORS
#define P24_DUEL_LIBRARY
#include "../phase/duel.cpp"
#include "../robust/early.hpp"
int main(int argc,char** argv){
    const bool split=argc>1&&std::string(argv[argc-1])=="--split";
    const bool relay=argc>1&&std::string(argv[argc-1])=="--relay";
    const bool full=argc>1&&std::string(argv[argc-1])=="--fork";
    const bool rescue=argc>1&&std::string(argv[argc-1])=="--rescue";
    const bool quota=argc>1&&std::string(argv[argc-1])=="--quota";
    const bool only40=argc>1&&std::string(argv[argc-1])=="--only40";
    const bool single=only40||(argc>1&&std::string(argv[argc-1])=="--only38");
    const bool wide=argc>1&&std::string(argv[argc-1])=="--wide";
    if(wide||split||relay||full||rescue||quota||single)--argc;
    const int candidate_arm=(wide||only40)?40:quota?39:(rescue||single)?38:full?37:relay?36:split?35:34;
    const bool solve=argc==2&&std::string(argv[1])=="--solve";
    if(!solve&&argc!=4)return 2;
    int workers=solve?1:std::stoi(argv[1]);

    std::vector<Input> data;
    std::string line;
    while(std::getline(std::cin,line)){
        std::istringstream in(line);
        Input c{};
        c.id=int(data.size());c.known=-1;
        for(auto&t:c.b){int p;if(!(in>>p)||p<0||p>=25)return 2;t=p;}
        std::string extra;
        if(in>>extra||!solvable(c.b)||(!solve&&c.b==goal()))return 2;
        data.push_back(c);
    }
    if(workers<1||data.empty())return 2;
    cpu_set_t allowed;CPU_ZERO(&allowed);if(sched_getaffinity(0,sizeof(allowed),&allowed))return 2;
    std::vector<int> cpus;
    for(int i=0;i<CPU_SETSIZE;i++)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    if(workers>int(cpus.size()))return 2;
    auto start=Clock::now();
    Heuristic h;h.pdbs.emplace_back("6666","db",true,true,false,0,true);h.fast_lines=h.lazy_partitions=true;
    prepare(h);moving::check_reverse(*atlas);malloc_trim(0);
    std::cerr<<"load="<<-seconds_left(start)<<"s\n";
    const FastEdge candidate{EdgeRank(solve?"research/trajectory/trace.txt":argv[2])};
    if(solve){
        std::cout<<"row,length,lower,expanded,seconds,path"<<std::endl;
        for(const auto& item:data){
            Result result;
            Trace stats;
            if(item.b==goal()){
                result.lower=0;
            }else{
                early_search(item,h,candidate_arm,&result,&stats,&candidate);
            }
            if(!replay(item.b,result.path))throw std::logic_error("invalid solution");
            std::cout<<item.id<<','<<result.path.size()<<','<<result.lower<<','<<stats.beam_e
                     <<','<<stats.elapsed<<','<<result.path<<std::endl;
        }
        return 0;
    }
    std::vector<pid_t> children;
    for(int j=0;j<workers;++j){
        auto pid=fork();if(pid<0)throw std::runtime_error("fork");
        if(pid){children.push_back(pid);continue;}
        cpu_set_t mask;CPU_ZERO(&mask);CPU_SET(cpus[j],&mask);
        if(sched_setaffinity(0,sizeof(mask),&mask))_exit(2);
        std::ofstream out(std::string(argv[3])+"_"+std::to_string(j)+".csv");
        out<<"case,mode,opt,beam,corner,relative,rev,length,lower,beam_s,rev_s,tail_s,seconds,beam_e,rev_e,tail_e,passes,rss_kib,path"<<std::endl;
        for(int i=j;i<int(data.size());i+=workers){
            const int count=single?1:quota?4:split?3:2;
            for(int turn=0;turn<count;++turn){
                // Rotate the starting arm on each worker, and across workers.
                constexpr int arms[]={33,37,38,39};
                int index=(i/workers+j+turn)%count;
                int arm=single?candidate_arm:quota?arms[index]:split?33+index:index?candidate_arm:wide?38:33;
                out<<early_search(data[i],h,arm,nullptr,nullptr,arm==33?nullptr:&candidate)<<std::endl;
            }
            if(!out)_exit(3);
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
