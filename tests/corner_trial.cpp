#define main paired_budget_main
#include "paired_budget.cpp"
#undef main
#include <set>
// When the intermediate blank is in a corner, rotate it into the
// canonical corner, then rename tiles so the checkpoint is the goal.
Board prefix_start(const Board& start,const Board& checkpoint,unsigned k){
    Board map{},b{};
    for(int p=0;p<25;++p)map[checkpoint[p]]=reverse_corner::rotate(p,k);
    for(int p=0;p<25;++p)b[reverse_corner::rotate(p,k)]=map[start[p]];
    if(!solvable(b))throw std::logic_error("prefix parity");
    return b;
}
std::string rot(std::string s,unsigned k){
    for(char& c:s)c=LABEL[reverse_corner::move_rotate(reverse_corner::move_id(c),k)];
    return s;
}
struct Segment{int slack,len,cut;bool prefix;unsigned k;Board b;std::string seed;};
std::vector<Segment> collect(const Board& start,const Heuristic& h,const std::string& path){
    std::vector<Segment> pool;
    Board c=start;
    for(int i=0;i<int(path.size());i++){
        if(i>=8&&i+8<=int(path.size())&&reverse_corner::corner(blank(c))){
            auto rp=reverse_corner::normalize(c);
            for(bool pre:{false,true}){
                auto b=pre?prefix_start(start,c,rp.rotation):rp.board;
                auto w=pre?rot(path.substr(0,i),rp.rotation):reverse_corner::to_reverse(path.substr(i),rp.rotation);
                if(!replay(b,w))throw std::logic_error("bad segment");
                int len=int(w.size()),slack=len-h(b);
                if(len>=28&&slack>=2)pool.push_back({slack,len,i,pre,rp.rotation,b,w});
            }
        }
        reverse_corner::step(c,reverse_corner::move_id(path[i]));
    }
    std::stable_sort(pool.begin(),pool.end(),[](const auto& a,const auto& b){
        return 5*a.slack-abs(a.len-74)>5*b.slack-abs(b.len-74);
    });
    return pool;
}
void run_case(const Case& c,const Heuristic& h,int cpu,bool hard,bool control){
    pin_to(cpu);
    Trace tr;tr.min_time=1e9;
    tr.end=tr.start+std::chrono::milliseconds(control?119700:29700);
    auto a=rev8(c.b,h,tr.end,tr);
    if(!a.found||!replay(c.b,a.path))throw std::logic_error("missing path");
    double initial=tr.elapsed();int initial_lower=a.lower;
    auto original=a.path;
    std::ostringstream log;
    if(hard&&!control){
        tr.end=tr.start+std::chrono::milliseconds(119700);
        std::set<std::string> done;
        while(a.lower<int(a.path.size())&&left(tr.end)>.25){
            auto pool=collect(c.b,h,a.path);
            auto it=std::find_if(pool.begin(),pool.end(),[&](const Segment& s){
                return !done.count(std::string(s.b.begin(),s.b.end())+s.seed);
            });
            if(it==pool.end()){
                // Remaining time is available for a global seeded search.
                merge_forward(a,c.b,h,tr.end,tr);log<<"F:"<<a.path.size()<<";";break;
            }
            auto& s=*it;
            done.insert(std::string(s.b.begin(),s.b.end())+s.seed);
            auto o=warm_config(std::min(30.,left(tr.end)),s.seed);
            double stamp=tr.elapsed();
            auto r=solve(s.b,h,o);
            if(!r.found||!replay(s.b,r.path)||r.path.size()>s.seed.size())throw std::logic_error("bad repair");
            auto part=s.prefix?rot(r.path,(4-s.k)%4):reverse_corner::from_reverse(r.path,s.k);
            auto candidate=s.prefix?part+a.path.substr(s.cut):a.path.substr(0,s.cut)+part;
            if(!replay(c.b,candidate))throw std::logic_error("bad join");
            log<<(s.prefix?"P":"S")<<s.cut<<':'<<s.len<<':'<<s.slack<<':'<<r.path.size()<<':'<<tr.elapsed()-stamp<<';';
            for(auto [t,len]:r.incumbent.events)tr.observe(stamp+t,len+int(a.path.size())-s.len);
            if(candidate.size()<a.path.size())a.path=candidate;
            tr.observe(tr.elapsed(),a.path.size());
            // A fixed checkpoint cannot establish a global lower bound.
        }
    }
    double elapsed=tr.elapsed();
    if(!replay(c.b,a.path)||a.lower>int(a.path.size()))throw std::logic_error("final");
    std::ofstream f("results/row-"+std::to_string(c.id)+(control?"-control":"-trial")+".csv");
    f.exceptions(std::ios::badbit|std::ios::failbit);
    f<<c.id<<','<<(control?"control":hard?"repair":"plain")<<','<<cpu<<','<<std::fixed<<std::setprecision(6)<<initial<<','<<elapsed<<','<<initial_lower<<','<<a.lower<<','<<original<<','<<a.path<<','<<log.str()<<',';
    for(auto [t,n]:tr.events)f<<t<<':'<<n<<';';
    f<<'\n';f.close();
}
int main(int argc,char**argv){try{
    if(argc!=5)return 1;
    int shard=std::stoi(argv[4]);
    cpu_set_t allowed;CPU_ZERO(&allowed);
    if(sched_getaffinity(0,sizeof(allowed),&allowed))return 2;
    std::vector<int> cpus;for(int i=0;i<CPU_SETSIZE;++i)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    if(cpus.size()<4)return 3;
    auto quick=read_cases(argv[2]),hard=read_cases(argv[3]);
    std::set<int> ids;for(auto& c:hard)ids.insert(c.id);
    std::vector<Case> easy;
    for(auto& c:quick)if(!ids.count(c.id))easy.push_back(c);
    if(easy.size()!=468||hard.size()!=117)return 4;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    for(bool difficult:{true,false}){
        auto& list=difficult?hard:easy;
        int mult=difficult?2:1;
        for(int i=shard;i<int(list.size());i+=16*(4/mult)){
            int started=0;
            for(int j=0;j<4;j++){
                int idx=i+16*(j/mult);if(idx>=int(list.size()))break;
                auto pid=fork();if(pid<0)return 5;
                if(!pid){run_case(list[idx],h,cpus[(j+shard+i/16)%4],difficult,difficult&&(j%2));_exit(0);}
                ++started;
            }
            for(int k=0;k<started;k++){int w;if(wait(&w)<0||w)return 6;}
        }
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 7;}}
