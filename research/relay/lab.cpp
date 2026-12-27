#define WITH_ATLAS
#define WITH_LOCAL_RANK
#define WITH_CHALLENGERS
#define WITH_NEIGHBORS
#define P24_DUEL_LIBRARY
#include "../phase/duel.cpp"
#include "../robust/early.hpp"
struct Trial {
    int method,first,period,width,slack,cut,tail;
};
struct Lens {
    Trial t;
    mutable int depth=0;
    int operator()(const Board& b,int z,int a,int c)const{
        int s=learned_pass(b,z,a,c);
        int p=learned_pass.high*std::max(a,c)+learned_pass.low*std::min(a,c);
        switch(t.method){
        case 2:return 2*s-p;
        case 3:return 2*s+p;
        case 4:return s-p;
        case 5:return depth<24?s:edge_models[1](b,z,a,c);
        case 6:return depth<24?edge_models[1](b,z,a,c):s;
        case 7:return 2*s-(depth<32?p:0);
        case 8:return s+edge_models[1](b,z,a,c);
        case 9:return 2*s-edge_models[1](b,z,a,c);
        case 10:return s+350*abs(a-c);
        case 11:{
            int n=0;
            for(int k=0;k<4;k++){
                int q=neighbor(z,k);
                if(q>=0&&md(q,b[q])>md(z,b[q]))n++;
            }
            return s-750*n;
        }
        default:return s;
        }
    }
    int limit(int d,int w)const{return d<t.cut?w:t.tail;}
    template<class Node,class History>
    void diversify(std::vector<Node>& v,const History& h,int d,int w)const{
        if(t.method==12||t.method==13){
            // Re-rank a quota under a different metric. Keep the rest by learned score.
            int k=limit(d,w)/3;
            for(auto& n:v){
                int a=0,c=0;for(int i=0;i<4;i++){a+=n.groups.v[0][i];c+=n.groups.v[1][i];}
                n.score=t.method==12?edge_models[1](n.b,n.z,a,c):
                  2*n.score-learned_pass.high*std::max(a,c)-learned_pass.low*std::min(a,c);
            }
            std::nth_element(v.begin(),v.begin()+k,v.end(),[](auto& x,auto& y){
                return x.score!=y.score?x.score<y.score:x.hash<y.hash;
            });
            for(int j=0;j<int(v.size());j++){
                auto& n=v[j];if(j<k){n.score=INT_MIN;continue;}
                int a=0,c=0;for(int i=0;i<4;i++){a+=n.groups.v[0][i];c+=n.groups.v[1][i];}
                n.score=learned_pass(n.b,n.z,a,c);
            }
        }else if(t.method==14||t.method==15){
            moving::LocalWindow win{{{learned_pass,1,t.method==14?1800:5000},200,1}};
            win.diversify(v,h,d,w);
        }else if(t.method==16&&d>=12){
            // Penalize overrepresented sets of solved positions, regardless of move history.
            std::vector<int> cnt(16384);
            auto group=[](const auto& n){
                uint32_t mask=0;for(int i=0;i<25;++i)if(n.b[i]==i&&i!=n.z)mask|=1u<<i;
                return (mask*2654435761u)>>18;
            };
            for(auto& n:v)++cnt[group(n)];
            for(auto& n:v)n.score+=600*(31-__builtin_clz(cnt[group(n)]));
        }
    }
    template<class N>void observe(const N&,int d,bool,int)const{depth=d+1;}
};
moving::Answer attempt(const Board& b,Trial t,int upper,Clock::time_point end){
    auto search=[&](const auto* score){
        return moving::run<true>(*atlas,b,t.width,t.first,t.period,upper+t.slack,end,score);
    };
    Lens l{t};
    if(t.method==0)return search(&edge_models[1]);
    if(t.method==1&&t.cut>=181)return search(&learned_pass);
    return search(&l);
}
struct Row{int id,upper; Board b;};
void screen(const Row& x,const std::vector<Trial>& trials,std::ostream& out,int offset){
    for(int j=0;j<int(trials.size());++j){
        int a=(j+offset)%trials.size();
        auto t0=Clock::now();
        auto ans=attempt(x.b,trials[a],x.upper,Clock::time_point::max());
        out<<x.id<<','<<a<<','<<ans.expanded<<','<<-seconds_left(t0)<<','<<ans.moves<<std::endl;
    }
}
int main(){
    auto start=Clock::now();
    Heuristic h;h.pdbs.emplace_back("6666","db",true,true,false,0,true);h.fast_lines=h.lazy_partitions=true;
    prepare(h);moving::check_reverse(*atlas);malloc_trim(0);
    std::cerr<<"ready "<<-seconds_left(start)<<std::endl;
    std::string file,name,conf;
    while(std::cin>>file>>name>>conf){
        std::vector<Trial> trials;Trial t;
        std::ifstream config(conf+".cfg");
        while(config>>t.method>>t.first>>t.period>>t.width>>t.slack>>t.cut>>t.tail)trials.push_back(t);
        std::ifstream in(file+".in");std::vector<Row> rows;Row r;std::string line;
        while(std::getline(in,line)){
            std::istringstream s(line);if(!(s>>r.id>>r.upper))return 1;
            for(auto& v:r.b){int a;if(!(s>>a))return 2;v=a;}
            if(!solvable(r.b))return 3;
            rows.push_back(r);
        }
        if(rows.empty()||trials.empty())return 4;
        auto tick=Clock::now();std::vector<int> children;
        for(int j=0;j<8;j++){
            auto pid=fork();if(pid<0)return 1;if(pid){children.push_back(pid);continue;}
            cpu_set_t mask;CPU_ZERO(&mask);CPU_SET(j,&mask);
            if(sched_setaffinity(0,sizeof(mask),&mask))_exit(2);
            std::ofstream out(name+"_"+std::to_string(j)+".csv");
            out<<"id,arm,expanded,seconds,path\n";
            for(int k=j;k<int(rows.size());k+=8)screen(rows[k],trials,out,k);
            out.close();_exit(0);
        }
        for(int pid:children){int s;if(waitpid(pid,&s,0)!=pid||s)return 3;}
        std::cerr<<"done "<<name<<" "<<-seconds_left(tick)<<std::endl;
    }
}
