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
        int margin=8;
        if(i>=margin&&i+margin<=int(path.size())&&reverse_corner::corner(blank(c))){
            auto rp=reverse_corner::normalize(c);
            for(bool pre:{false,true}){
                auto b=pre?prefix_start(start,c,rp.rotation):rp.board;
                auto w=pre?rot(path.substr(0,i),rp.rotation):reverse_corner::to_reverse(path.substr(i),rp.rotation);
                if(!replay(b,w))throw std::logic_error("bad segment");
                int len=int(w.size()),slack=len-h(b);
                if(len>=90&&slack>=2)pool.push_back({slack,len,i,pre,rp.rotation,b,w});
            }
        }
        reverse_corner::step(c,reverse_corner::move_id(path[i]));
    }
    std::stable_sort(pool.begin(),pool.end(),[](const auto& a,const auto& b){
        return 5*a.slack-abs(a.len-74)>5*b.slack-abs(b.len-74);
    });
    return pool;
}
std::set<std::string> archive_paths;
Outcome record_rev8(const Board& b,const Heuristic& h,Time end,Trace& trace){
    Outcome out;out.lower=h(b);BeamStats st;
    if(b==goal()){out.found=true;out.lower=0;trace.observe(trace.elapsed(),0);return out;}
    auto beam_end=std::min(end,trace.start+std::chrono::seconds(5));
    {
        LayerBeam beam(b,h,st,6),diverse(b,h,st,7);
        const std::array<size_t,4> widths{512,2048,8192,32768};
        for(unsigned i=0;Clock::now()<beam_end&&(!out.found||int(out.path.size())>out.lower);++i){
            size_t width=i<4?widths[i]:65536;
            (i%2?diverse:beam).pass(width,0x24c0ffeeULL+uint64_t(i)*0x9e3779b97f4a7c15ULL,beam_end,out.path,out.found,out.lower);
            if(out.found){trace.observe(trace.elapsed(),out.path.size());archive_paths.insert(out.path);}
        }
    }
    out.expanded=st.expanded;out.peak=st.peak_records;
    int inv=reverse_corner::lower(b,h);
    if(out.found&&int(out.path.size())>out.lower&&left(end)>.2){
        auto cp=reverse_corner::first(b,out.path);
        if(cp.found){
            auto rp=reverse_corner::normalize(cp.board);
            auto witness=reverse_corner::to_reverse(out.path.substr(cp.cut),rp.rotation);
            auto o=warm_config(std::min(8.,left(end)),witness);
            auto stamp=trace.elapsed();auto r=solve(rp.board,h,o);
            if(!r.found||r.path.size()>witness.size())throw std::logic_error("lost reverse incumbent");
            auto candidate=out.path.substr(0,cp.cut)+reverse_corner::from_reverse(r.path,rp.rotation);
            if(!replay(b,candidate))throw std::logic_error("bad reverse witness");
            for(auto [t,len]:r.incumbent.events)trace.observe(stamp+t,len+cp.cut);
            trace.observe(trace.elapsed(),candidate.size());out.path=std::move(candidate);archive_paths.insert(out.path);
            if(cp.cut==0)out.lower=std::max(out.lower,r.lower);
            out.expanded+=r.expanded;out.peak=std::max(out.peak,r.peak_nodes);
        }
    }
    if(!out.found||int(out.path.size())>out.lower)merge_forward(out,b,h,end,trace);
    out.lower=std::max(out.lower,inv);
    if(out.found&&out.lower>int(out.path.size()))throw std::logic_error("invalid Rev8 bound");
    return out;
}
void finish(const Case& c,const Heuristic& h,int cpu,int mode,Trace tr,Outcome a){
    pin_to(cpu);
    const char* names[]={"cap30","first30","first10","suffix10"};
    double initial=tr.split;int initial_lower=a.lower;
    auto original=a.path;
    std::ostringstream log;
    {
        tr.end=tr.start+std::chrono::milliseconds(119700);
        std::set<std::string> done;
        while(a.lower<int(a.path.size())&&left(tr.end)>.25){
            struct Pick{Segment s;std::string path;bool alt;int score;};
            std::vector<Pick> pool;
            auto key=[](const Segment& s){return std::string(s.b.begin(),s.b.end())+s.seed;};
            auto add=[&](const std::string& path,bool alt){
                int excess=int(path.size())-int(a.path.size());
                if(excess>6)return;
                for(auto& s:collect(c.b,h,path)){
                    if(done.count(key(s))||s.slack-excess<2)continue;
                    int score=5*(s.slack-excess)-abs(s.len-74);
                    pool.push_back({s,path,alt,score});
                }
            };
            add(a.path,false);
            if(mode==1||mode==2){
                auto main_count=pool.size();
                for(auto& path:archive_paths)if(path!=a.path)add(path,true);
                if(done.empty() && pool.size()>main_count)
                    pool.erase(pool.begin(),pool.begin()+main_count);
                else if(main_count)pool.resize(main_count);
            }
            // Forward suffixes retain the canonical goal, so any blank position is valid.
            bool direct=false;
            if(mode==3&&done.empty()){
                Board b=c.b;
                for(int cut=1;cut+90<=int(a.path.size());++cut){
                    reverse_corner::step(b,reverse_corner::move_id(a.path[cut-1]));
                    if(cut<8||reverse_corner::corner(blank(b)))continue;
                    int len=int(a.path.size())-cut,slack=len-h(b);
                    if(slack<2)continue;
                    if(!direct){pool.clear();direct=true;}
                    pool.push_back({{slack,len,cut,false,0,b,a.path.substr(cut)},a.path,false,5*slack-abs(len-74)});
                }
            }
            if(pool.empty()){
                merge_forward(a,c.b,h,tr.end,tr);log<<"F:"<<a.path.size()<<";";break;
            }
            auto& pick=*std::max_element(pool.begin(),pool.end(),[](const Pick& x,const Pick& y){return x.score<y.score;});
            auto& s=pick.s;
            done.insert(key(s));
            double cap=(direct||(mode==2&&pick.alt))?10.:30.;
            auto o=warm_config(std::min(cap,left(tr.end)),s.seed);
            double stamp=tr.elapsed();
            auto r=solve(s.b,h,o);
            if(!r.found||!replay(s.b,r.path)||r.path.size()>s.seed.size())throw std::logic_error("bad repair");
            auto part=direct?r.path:s.prefix?rot(r.path,(4-s.k)%4):reverse_corner::from_reverse(r.path,s.k);
            auto candidate=s.prefix?part+pick.path.substr(s.cut):pick.path.substr(0,s.cut)+part;
            if(!replay(c.b,candidate))throw std::logic_error("bad join");
            double first=-1;
            for(auto [t,len]:r.incumbent.events)if(len<s.len && first<0)first=t;
            log<<std::setprecision(9)<<(direct?"D":s.prefix?"P":"S")<<s.cut<<':'<<s.len<<':'<<s.slack<<':'<<r.path.size()<<':'<<tr.elapsed()-stamp<<':'<<first<<':'<<stamp<<':'<<pick.alt<<':'<<pick.path<<':'<<part<<';';
            for(auto [t,len]:r.incumbent.events)tr.observe(stamp+t,len+int(pick.path.size())-s.len);
            if(candidate.size()<a.path.size())a.path=candidate;
            tr.observe(tr.elapsed(),a.path.size());
            // A fixed checkpoint cannot establish a global lower bound.
        }
    }
    double elapsed=tr.elapsed();
    if(!replay(c.b,a.path)||a.lower>int(a.path.size()))throw std::logic_error("final");
    std::ofstream f("results/row-"+std::to_string(c.id)+names[mode]+".csv");
    f.exceptions(std::ios::badbit|std::ios::failbit);
    f<<c.id<<','<<names[mode]<<','<<cpu<<','<<std::fixed<<std::setprecision(6)<<initial<<','<<elapsed<<','<<initial_lower<<','<<a.lower<<','<<original<<','<<a.path<<','<<log.str()<<',';
    for(auto [t,n]:tr.events)f<<t<<':'<<n<<';';
    f<<'\n';f.close();
}
int main(int argc,char**argv){try{
    bool repeat=argc==5&&std::string(argv[4])=="repeat";
    if(argc!=4&&!repeat)return 1;
    int lanes=repeat?2:4,shards=repeat?32:15;
    int shard=std::stoi(argv[3]);
    cpu_set_t allowed;CPU_ZERO(&allowed);
    if(sched_getaffinity(0,sizeof(allowed),&allowed))return 2;
    std::vector<int> cpus;for(int i=0;i<CPU_SETSIZE;++i)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    if(int(cpus.size())<lanes)return 3;
    const int pilot[]={84,270,280,397,428,540,588,614,705,730,753,843,908,940,978,1031,1036,1071,1090,1239,1257,1416,1466,1535,1648,1738,1789,1817,1844,1959};
    const int confirmation[]={1857,1597,1483,1976,201,1619,377,306,410,541,1973,846,1486,97,951,117,903,1787,1756,258,1438,1509,1733,1561,104,855,1757,1667,571,780,1241,509,1430,1962,77,173,938,1037,1252,779,1578,928,750,4,1402,1124,1915,852,1933,1323,725,487,1155,424,1343,1770,1072,1653,1694,835,183,1950,735,1906};
    const int* ids=repeat?confirmation:pilot;
    auto all=read_cases(argv[2]);
    if(shard<0||shard>=shards)return 4;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    for(int j=shard;j<2*shards;j+=shards){
        auto c=all.at(ids[j]-1);
        if(c.id!=ids[j]||c.id>2048)throw std::logic_error("corpus");
        pin_to(cpus[(shard+j/shards)%lanes]);
        Trace tr;tr.min_time=1e9;
        tr.end=tr.start+std::chrono::milliseconds(29700);
        archive_paths.clear();auto a=record_rev8(c.b,h,tr.end,tr);
        if(!a.found||!replay(c.b,a.path))throw std::logic_error("initial path");
        archive_paths.erase(a.path);
        std::ofstream af("results/archive-"+std::to_string(c.id)+".txt");
        for(auto& p:archive_paths){if(!replay(c.b,p))return 8;af<<p<<'\n';}af.close();
        tr.split=tr.elapsed();
        for(int m=0;m<lanes;++m){
            auto pid=fork();if(pid<0)return 5;
            if(!pid){finish(c,h,cpus[(m+shard+j/shards)%lanes],repeat?3*m:m,tr,a);_exit(0);}
        }
        for(int k=0;k<lanes;k++){int w;if(wait(&w)<0||w)return 6;}
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 7;}}
