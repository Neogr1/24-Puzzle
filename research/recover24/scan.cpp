#define WITH_ATLAS
#define WITH_LOCAL_RANK
#define WITH_CHALLENGERS
#define WITH_NEIGHBORS
#define P24_DUEL_LIBRARY
#include "../phase/duel.cpp"
#include "../robust/early.hpp"
struct Row{int i,upper;Board b;std::string path;};
struct Pair {Board x,y;uint8_t z,q;int a,b;};
struct Tracker{
    const FastEdge& base;
    const moving::Atlas& tables;
    const Row& row;
    std::ofstream* dump;
    mutable moving::State ref;
    mutable int lo=0,hi,loss=0,gap=0,cut=0,refCost=0,pgap=0;
    int operator()(const Board& b,int z,int a,int c)const{return base(b,z,a,c);}
    template<class Node>void observe(const std::vector<Node>& layer,int depth,bool flip,int side)const{
        if(loss||layer.empty())return;
        if(flip)ref.flip();
        int m=int(std::find(LABEL,LABEL+4,side?row.path[--hi]:row.path[lo++])-LABEL)^side;
        int q=neighbor(ref.z,m);if(q<0)throw std::logic_error("trace");
        std::swap(ref.b[ref.z],ref.b[q]);ref.z=q;
        bool alive=false;auto last=&layer.front();
        for(const auto& n:layer){
            if(n.b==ref.b&&n.z==ref.z)alive=true;
            if(n.score>last->score)last=&n;
        }
        if(!alive||dump){
            moving::Eval v(tables,ref.b,ref.z),u(tables,last->b,last->z,last->groups);
            auto pdb=[&](auto& e){return base.high*e.bound()+base.low*std::min(e.sum[0],e.sum[1]);};
            refCost=base(ref.b,ref.z,v.sum[0],v.sum[1]);cut=last->score;
            gap=refCost-cut;pgap=pdb(v)-pdb(u);
            if(!alive)loss=depth+1;
            if(dump&&depth>=6&&(loss||depth%2==0)){
                for(int k=0;k<2;k++){
                    const auto& n=k?layer[(depth*371+row.i)%layer.size()]:*last;
                    if(n.b==ref.b&&n.z==ref.z)continue;
                    Pair p{ref.b,n.b,ref.z,n.z,refCost,n.score};
                    dump->write((char*)&p,sizeof p);
                }
            }
        }
    }
};
int main(){
    auto start=Clock::now();
    Heuristic h;h.pdbs.emplace_back("6666","db",true,true,false,0,true);h.fast_lines=h.lazy_partitions=true;
    prepare(h);moving::check_reverse(*atlas);malloc_trim(0);
    std::cerr<<"ready "<<-seconds_left(start)<<std::endl;
    std::string file,name;int arms,w,ns,workers;
    while(std::cin>>file>>name>>arms>>w>>ns>>workers){
        std::ifstream in(file+".in");std::vector<Row> rows;Row r;
        while(in>>r.i>>r.upper){
            for(auto& v:r.b){int t;in>>t;v=t;}
            in>>r.path;
            if(!solvable(r.b)||!replay(r.b,r.path)||r.upper!=int(r.path.size())+2)throw std::logic_error("input");
            rows.push_back(r);
        }
        if(rows.empty()||ns>10||workers<1||workers>9)return 1;
        std::vector<FastEdge> rankers;
        for(int i=0;i<arms;i++){
            auto e=mix_edge(hard_edge,easy_edge,1);
            if(i){std::string path=name+std::to_string(i)+".txt";e=EdgeRank(path.c_str());}
            rankers.emplace_back(e);
        }
        auto t=Clock::now();std::vector<int> children;
        for(int j=0;j<workers;j++){
            auto pid=fork();if(pid<0)return 1;if(pid){children.push_back(pid);continue;}
            cpu_set_t mask;CPU_ZERO(&mask);CPU_SET(j,&mask);
            if(sched_setaffinity(0,sizeof(mask),&mask))_exit(2);
            auto key=name+"_"+std::to_string(j);std::ofstream out(key+".csv"),dump;
            if(!arms)dump.open(key+".bin",std::ios::binary);
            out<<"id,schedule,arm,lost,gap,pdbgap,expanded,seconds,path\n";
            for(int k=j;k<int(rows.size())*ns;k+=workers){
                const auto& x=rows[k%rows.size()];int s=k/rows.size();
                int f[]={181,0,0,0,0,-5,5,0,0,12},p[]={0,0,24,16,32,0,0,4,8,24};
                for(int u=0;u<std::max(arms,1);u++){
                    int a=arms?(k+u)%arms:0;
                    Tracker watch{arms?rankers[a]:edge_models[1],*atlas,x,arms?nullptr:&dump,{x.b,uint8_t(blank(x.b))},0,int(x.path.size())};
                    auto tick=Clock::now();
                    auto ans=moving::run<true>(*atlas,x.b,w,f[s],p[s],x.upper,Clock::time_point::max(),&watch);
                    out<<x.i<<','<<s<<','<<a<<','<<watch.loss<<','<<watch.gap<<','<<watch.pgap<<','<<ans.expanded<<','<<-seconds_left(tick)<<','<<ans.moves<<std::endl;
                }
            }
            out.close();if(!arms)dump.close();_exit(0);
        }
        for(int pid:children){int s;if(waitpid(pid,&s,0)!=pid||s)return 3;}
        std::cerr<<"done "<<name<<" "<<-seconds_left(t)<<std::endl;
    }
}
