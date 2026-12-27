#define WITH_ATLAS
#define WITH_LOCAL_RANK
#define WITH_CHALLENGERS
#define WITH_NEIGHBORS
#define P24_DUEL_LIBRARY
#include "../phase/duel.cpp"
#include "../robust/early.hpp"
int main(){
    auto start=Clock::now();
    Heuristic h;h.pdbs.emplace_back("6666","db",true,true,false,0,true);h.fast_lines=h.lazy_partitions=true;
    prepare(h);moving::check_reverse(*atlas);malloc_trim(0);
    std::cerr<<"ready "<<-seconds_left(start)<<std::endl;
    int mode,workers;std::string file,name;
    while(std::cin>>file>>name>>mode>>workers){
        std::ifstream in(file+".in");std::vector<Input> rows;
        Input r;std::string line;
        while(getline(in,line)){
            std::istringstream s(line);
            if(!(s>>r.id>>r.known))return 1;
            for(auto& v:r.b){int t;if(!(s>>t))return 2;v=t;}
            if(!solvable(r.b))return 3;
            rows.push_back(r);
        }
        if(rows.empty()||workers<1||workers>9)return 1;
        auto t=Clock::now();std::vector<int> children;
        for(int j=0;j<workers;j++){
            auto pid=fork();if(pid<0)return 1;if(pid){children.push_back(pid);continue;}
            cpu_set_t mask;CPU_ZERO(&mask);CPU_SET(j,&mask);
            if(sched_setaffinity(0,sizeof(mask),&mask))_exit(2);
            std::ofstream out(name+"_"+std::to_string(j)+".csv");
            out<<"id,mode,known,seed,corner,four,rev,length,lower,beam_s,rev_s,tail_s,seconds,expanded,rev_e,tail_e,passes,rss_kib,path\n";
            for(int k=j;k<int(rows.size());k+=workers){
                auto x=rows[k];int upper=x.known;x.known=-1;
                if(mode==0){
                    auto tick=Clock::now();
                    auto a=moving::run<true>(*atlas,x.b,8192,0,24,upper,Clock::time_point::max(),&edge_models[1]);
                    struct rusage u{};getrusage(RUSAGE_SELF,&u);
                    out<<x.id<<",0,-1,0,0,0,0,"<<a.moves.size()<<",0,0,0,0,"<<-seconds_left(tick)<<","<<a.expanded<<",0,0,1,"<<u.ru_maxrss<<","<<a.moves<<std::endl;
                }else out<<early_search(x,h,33)<<std::endl;
            }
            out.close();_exit(0);
        }
        for(int pid:children){int s;if(waitpid(pid,&s,0)!=pid||s)return 3;}
        std::cerr<<"done "<<name<<" "<<-seconds_left(t)<<std::endl;
    }
}
