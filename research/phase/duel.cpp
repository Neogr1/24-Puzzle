#include "search.hpp"
#include "layer_beam.hpp"
#include "reverse_corner.hpp"
#include <sys/wait.h>
#include <cerrno>
#include <sys/resource.h>
#include <sched.h>
#include <unistd.h>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <iostream>
#include <malloc.h>
#include <numeric>
using namespace p24;
using Time=Clock::time_point;
double seconds_left(Time end){return std::chrono::duration<double>(end-Clock::now()).count();}
struct Input {int id,known;Board b;};
struct Trace{
    double seed_s=0,rev_s=0,tail_s=0,elapsed=0;
    int seed=-1,rev=-1,cut=-1;
    uint64_t beam_e=0,rev_e=0,tail_e=0;
    int passes=0,relative=-1;
};
#ifdef WITH_ATLAS
#include "stage.hpp"
#include "quick.hpp"
#ifdef WITH_LOCAL_RANK
#include "../rank/quick_rank.hpp"
#include "../rank/long_rank.hpp"
#ifdef WITH_NEIGHBORS
#include "../neighbors/edge.hpp"
static const EdgeRank hard_edge, easy_edge("research/neighbors/easy.txt");
static const FastEdge edge_models[]={FastEdge(hard_edge), FastEdge(mix_edge(hard_edge,easy_edge,1)),
                                     FastEdge(mix_edge(hard_edge,easy_edge,3))};
#include "../neighbors/ten.hpp"
#endif
#ifdef WITH_CHALLENGERS
#include "../diversity/extension.hpp"
#endif
#endif
#endif
Options config(double seconds,const std::string& witness){
    Options o;o.seconds=seconds;o.nodes=32000000;
    o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;
    o.packed_index=2;o.packed_reclaim_percent=20;o.post_weight=1.4;o.post_weight_until=std::min(2.,o.seconds*.4);o.branch_stats=true;
    o.initial_path=witness;return o;
}
std::string trial(const Input& c,const Heuristic& h,int mode){
    Trace t;
    auto start=Clock::now(),deadline=start+std::chrono::seconds(5),finish=start+std::chrono::milliseconds(29750);
    Result r;r.lower=h(c.b);
#ifdef WITH_LOCAL_RANK
    if(mode==10||mode==11||mode==12){
        r.lower=std::max(r.lower,reverse_corner::lower(c.b,h));
        ranked_start(c.b,start,t,r);
#ifdef WITH_CHALLENGERS
        if(mode==12)extend_ranked(c.b,start,t,r);
#endif
    }else
#endif
    {
        BeamStats st;
        LayerBeam core(c.b,h,st,6),diverse(c.b,h,st,7);
        const size_t widths[]={512,2048,8192,32768,65536};
        for(unsigned i=0;Clock::now()<deadline&&(!r.found||int(r.path.size())>r.lower);i++){
            (i%2?diverse:core).pass(widths[std::min(4u,i)],0x24c0ffeeULL+uint64_t(i)*0x9e3779b97f4a7c15ULL,deadline,r.path,r.found,r.lower);
        }
        t.beam_e=st.expanded;t.seed=r.found?int(r.path.size()):-1;t.seed_s=-seconds_left(start);
    }
    int inverse_lower=reverse_corner::lower(c.b,h);
    auto rev_start=Clock::now();
    if(mode<10&&r.found&&int(r.path.size())>r.lower){
        auto cp=reverse_corner::first(c.b,r.path);
        t.cut=cp.found?int(cp.cut):-1;
        if(!mode&&cp.found){
            auto rp=reverse_corner::normalize(cp.board);
            auto next=solve(rp.board,h,config(8.,reverse_corner::to_reverse(r.path.substr(cp.cut),rp.rotation)));
            if(!next.found)throw std::logic_error("lost suffix");
            auto candidate=r.path.substr(0,cp.cut)+reverse_corner::from_reverse(next.path,rp.rotation);
            if(!replay(c.b,candidate)||candidate.size()>r.path.size())throw std::logic_error("reverse");
            r.path=std::move(candidate);t.rev_e=next.expanded;
            if(!cp.cut)r.lower=std::max(r.lower,next.lower);
        }
#ifdef WITH_ATLAS
        if(mode==7){
            // Full board first, then allow a short fixed prefix when useful.
            auto end=rev_start+std::chrono::seconds(8);
            for(int first:{0,8}){
                if(seconds_left(end)<.1||int(r.path.size())<=r.lower)break;
                auto ans=moving::run<true>(*atlas,c.b,32768,first,0,int(r.path.size()),end);
                t.rev_e+=ans.expanded;t.passes++;
                if(!ans.moves.empty())r.path=std::move(ans.moves);
            }
            t.relative=int(r.path.size());
            auto current=reverse_corner::first(c.b,r.path);
            if(seconds_left(end)>.2&&int(r.path.size())>r.lower){
                if(current.found && current.cut<=8){
                    const auto rp=reverse_corner::normalize(current.board);
                    auto seed=reverse_corner::to_reverse(r.path.substr(current.cut),rp.rotation);
                    auto next=solve(rp.board,h,config(seconds_left(end),seed));
                    auto cand=r.path.substr(0,current.cut)+reverse_corner::from_reverse(next.path,rp.rotation);
                    if(!next.found||cand.size()>r.path.size()||!replay(c.b,cand))throw std::logic_error("combined corner");
                    r.path=std::move(cand);t.rev_e+=next.expanded;
                    if(!current.cut)r.lower=std::max(r.lower,next.lower);
                }else moving::reverse_best(c.b,r,t,end);
            }
        }else if(mode)stage(c.b,h,mode,rev_start+std::chrono::seconds(8),r,t);
#endif
    }
    t.rev_s=-seconds_left(rev_start);t.rev=r.found?int(r.path.size()):-1;
    auto tail_start=Clock::now();
    if((!r.found||int(r.path.size())>r.lower)&&seconds_left(finish)>.1){
        auto next=solve(c.b,h,config(seconds_left(finish),r.path));
        if(r.found&&(!next.found||next.path.size()>r.path.size()))throw std::logic_error("lost seed");
        t.tail_e=next.expanded;r=std::move(next);
    }
    t.tail_s=-seconds_left(tail_start);
    r.lower=std::max(r.lower,inverse_lower);
    if(!r.found||!replay(c.b,r.path)||int(r.path.size())<r.lower||
       (c.known>=0&&(r.lower>c.known||int(r.path.size())<c.known)))throw std::logic_error("bad final");
    t.elapsed=-seconds_left(start);
    struct rusage u{};getrusage(RUSAGE_SELF,&u);
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(6)<<c.id<<','<<mode<<','<<c.known<<','<<t.seed<<','<<t.cut<<','<<t.relative<<','<<t.rev<<','<<r.path.size()<<','<<r.lower<<','<<t.seed_s<<','<<t.rev_s<<','<<t.tail_s<<','<<t.elapsed<<','<<t.beam_e<<','<<t.rev_e<<','<<t.tail_e<<','<<t.passes<<','<<u.ru_maxrss<<','<<r.path;
    return out.str();
}
#ifndef P24_DUEL_LIBRARY
int main(int argc,char**argv){
    if(argc!=6)return 2;
    int mode=std::stoi(argv[1]),workers=std::stoi(argv[2]),begin=std::stoi(argv[3]),end=std::stoi(argv[4]);
#if defined(WITH_LOCAL_RANK) && !defined(WITH_ATLAS)
#error WITH_LOCAL_RANK also requires WITH_ATLAS
#endif
#ifdef WITH_NEIGHBORS
    if(mode!=15&&mode!=16)return 2;
#elif defined(WITH_CHALLENGERS)
    if(mode<0||mode>14)return 2;
#else
    if(mode<0||mode>11)return 2;
#endif
#ifndef WITH_LOCAL_RANK
    if(mode>=8||mode==4)return 2;
#endif
#ifndef WITH_ATLAS
    if(mode)return 2;
#endif
    std::vector<Input> data;
    Input c;
    while(std::cin>>c.id>>c.known){
        for(auto&t:c.b){int p;if(!(std::cin>>p)||p<0||p>=25)return 2;t=p;}
        if(!solvable(c.b))return 2;
        data.push_back(c);
    }
    if(workers<1||begin<0||end>int(data.size())||end<=begin)return 2;
    cpu_set_t allowed;CPU_ZERO(&allowed);if(sched_getaffinity(0,sizeof(allowed),&allowed))return 2;
    std::vector<int> cpus;
    for(int i=0;i<CPU_SETSIZE;i++)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    if(workers>int(cpus.size()))return 2;
    auto start=Clock::now();
    Heuristic h;h.pdbs.emplace_back("6666","db",true,true,false,0,true);h.fast_lines=h.lazy_partitions=true;
#ifdef WITH_ATLAS
    if(mode){prepare(h);moving::check_reverse(*atlas);}
#endif
    malloc_trim(0);
    std::cerr<<"load="<<-seconds_left(start)<<"s\n";
    std::vector<pid_t> children;
    for(int j=0;j<workers;++j){
        auto pid=fork();if(pid<0)throw std::runtime_error("fork");
        if(pid){children.push_back(pid);continue;}
        cpu_set_t mask;CPU_ZERO(&mask);CPU_SET(cpus[j],&mask);
        if(sched_setaffinity(0,sizeof(mask),&mask))_exit(2);
        std::ofstream out(std::string(argv[5])+"_"+std::to_string(j)+".csv");
        out<<"case,mode,opt,beam,corner,relative,rev,length,lower,beam_s,rev_s,tail_s,seconds,beam_e,rev_e,tail_e,passes,rss_kib,path"<<std::endl;
#ifdef WITH_ATLAS
#ifdef WITH_LOCAL_RANK
#ifdef WITH_NEIGHBORS
        if(mode==16){
            for(int i=begin+j;i<end;i+=workers){
                out<<ten(data[i],h)<<std::endl;
                if(!out)_exit(3);
            }
            _exit(0);
        }
        if(mode==15){
            const int order[4][4]={{9,17,19,18},{17,18,9,19},{18,19,17,9},{19,9,18,17}};
            for(int i=begin+j;i<end;i+=workers){
                for(int arm:order[i%4]){
                    if(arm==9)out<<multi_pass<true>(data[i],h)<<std::endl;
                    else out<<multi_pass<true>(data[i],h,&edge_models[arm-17],arm)<<std::endl;
                }
                if(!out)_exit(3);
            }
            _exit(0);
        }
#endif
#ifdef WITH_CHALLENGERS
        if(mode==13||mode==14){
            // Each arm occupies every position, with balanced ordered
            // predecessor pairs across each group of four inputs.
            const int order[4][4]={{9,14,16,15},{14,15,9,16},{15,16,14,9},{16,9,15,14}};
            for(int i=begin+j;i<end;i+=workers){
                if(mode==13){
                    for(int step=0;step<2;step++)
                        out<<trial(data[i],h,11+((i+step)&1))<<std::endl;
                }else{
                    for(int arm:order[i%4]){
                        auto score=arm==9?&ranker:arm==15?&combined:&challenger;
                        out<<multi_pass<true>(data[i],h,score,arm,arm==16?&combined:nullptr)<<std::endl;
                    }
                }
                if(!out)_exit(3);
            }
            _exit(0);
        }
#endif
        if(mode==4||mode==9){
            for(int i=begin+j;i<end;i+=workers){
                out<<(mode==4?quick(data[i],h,false):multi_pass<true>(data[i],h))<<std::endl;
                if(!out)_exit(3);
            }
            _exit(0);
        }
        if(mode==8){
            // All six orderings rotate across inputs. Each arm starts from scratch.
            const int orders[6][3]={{0,8,9},{9,8,0},{8,9,0},{0,9,8},{9,0,8},{8,0,9}};
            for(int i=begin+j;i<end;i+=workers){
                for(int arm:orders[i%6]){
                    out<<(arm==0?quick(data[i],h,false):arm==8?multi_pass<false>(data[i],h):multi_pass<true>(data[i],h))<<std::endl;
                    if(!out)_exit(3);
                }
            }
            _exit(0);
        }
#endif
        if(mode==7||mode==10){
            // One process, pinned CPU and order alternation within each pair.
            for(int i=begin+j;i<end;i+=workers){
                for(int step=0;step<2;++step){
                    int arm=((i+step)&1)?mode:0;
                    out<<trial(data[i],h,arm)<<std::endl;
                    if(!out)_exit(3);
                }
            }
            _exit(0);
        }
        if(mode==6){
            for(int i=begin+j;i<end;i+=workers){
                out<<quick<true>(data[i],h,true)<<std::endl;
                if(!out)_exit(3);
            }
            _exit(0);
        }
        if(mode==5){
            std::ofstream alt(std::string(argv[5])+"new_"+std::to_string(j)+".csv");
            alt<<"case,mode,opt,beam,corner,relative,rev,length,lower,beam_s,rev_s,tail_s,seconds,beam_e,rev_e,tail_e,passes,rss_kib,path"<<std::endl;
            for(int i=begin+j;i<end;i+=workers){
                for(int step=0;step<2;step++){
                    bool use_new=(i+step)%2;
                    auto& dst=use_new?alt:out;
                    dst<<quick(data[i],h,use_new)<<std::endl;
                    if(!dst)_exit(3);
                }
            }
            _exit(0);
        }
#endif
        for(int i=begin+j;i<end;i+=workers){
            out<<trial(data[i],h,mode)<<std::endl;
            if(!out)_exit(3);
        }
        _exit(0);
    }
    // A shell process substitution may be another child that only exits
    // after this process closes stderr. Reap only the workers we created.
    int rc=0;
    for(pid_t child:children){
        int status=0;
        pid_t done;
        do{done=waitpid(child,&status,0);}while(done<0 && errno==EINTR);
        if(done!=child||!WIFEXITED(status)||WEXITSTATUS(status))rc=1;
    }
    return rc;
}
#endif
