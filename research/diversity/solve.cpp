// Single-model runner. Each line is "seconds tile0 ... tile24" with 0 as the
// hole and tiles 1..24. The solver does not receive a reference solution.
#define WITH_ATLAS
#define WITH_LOCAL_RANK
#define WITH_CHALLENGERS
#define WITH_NEIGHBORS
#define P24_DUEL_LIBRARY
#include "../phase/duel.cpp"
#include "../transfer/progressive.hpp"
#include "../taper/reserve.hpp"
#include "../route/route.hpp"
#include "../route/split.hpp"
#include "../robust/robust.hpp"
#include "../robust/early.hpp"

int main(){
    try{
        std::string line;
        Heuristic h;
        bool ready=false;
        int index=0,rc=0;
        std::cout<<"case,mode,opt,beam,corner,relative,rev,length,lower,beam_s,rev_s,tail_s,seconds,beam_e,rev_e,tail_e,passes,rss_kib,path"<<std::endl;
        while(std::getline(std::cin,line)){
            if(line.find_first_not_of(" \r\t")==std::string::npos)continue;
            Input c{++index,-1,{}};
            std::string arg,extra;
            std::istringstream in(line);
            in>>arg;
            int m=arg=="5"?19:arg=="10"?20:arg=="30"?12:
                  arg=="5-hard"?17:arg=="5-equal"?18:arg=="5-base"?9:
                  arg=="5-cycle"?16:arg=="5-blend"?15:arg=="5-alt"?14:
                  arg=="5-restart"?21:arg=="5-cross"?22:arg=="5-cross-alt"?23:arg=="5-shift"?24:arg=="5-compact"?25:arg=="10-diverse"?27:
                  arg=="5-reserve"?29:arg=="5-route"?30:arg=="5-split"?31:arg=="5-robust"?32:arg=="5-early"?33:0;
            bool valid=m!=0;
            for(auto& t:c.b){
                int v;
                if(!(in>>v)||v<0||v>=25){valid=false;break;}
                t=v==0?BLANK:v-1;
            }
            if(!valid||(in>>extra)||!solvable(c.b)){
                std::cerr<<"Invalid or unsolvable input at row "<<index<<'\n';rc=2;continue;
            }
            if(c.b==goal()){
                std::cout<<index<<','<<m<<",-1,0,-1,0,0,0,0,0,0,0,0,0,0,0,0,0,"<<std::endl;
                continue;
            }
            if(!ready){
                auto start=Clock::now();
                h.pdbs.emplace_back("6666","db",true,true,false,0,true);
                h.fast_lines=h.lazy_partitions=true;
                prepare(h); moving::check_reverse(*atlas);
                malloc_trim(0);
                std::cerr<<"load="<<-seconds_left(start)<<"s\n";ready=true;
            }
            if(m==12)std::cout<<trial(c,h,12)<<std::endl;
            else if(m==20)std::cout<<ten(c,h)<<std::endl;
            else if(m==27){
                std::ostringstream snapshots;
                progressive(c,h,snapshots);
                const auto rows=snapshots.str();
                const auto split=rows.find('\n');
                if(split==std::string::npos||split+1>=rows.size())throw std::logic_error("missing checkpoint");
                std::cout<<rows.substr(split+1)<<std::flush;
            }
            else if(m==29)std::cout<<reserve_search(c,h,m)<<std::endl;
            else if(m==30)std::cout<<route_search(c,h,m)<<std::endl;
            else if(m==31)std::cout<<split_search(c,h,m)<<std::endl;
            else if(m==32)std::cout<<robust_search(c,h,m)<<std::endl;
            else if(m==33)std::cout<<early_search(c,h,m)<<std::endl;
            else if(m>=21)std::cout<<cross_search(c,h,m)<<std::endl;
            else if(m>=17)std::cout<<multi_pass<true>(c,h,&edge_models[m-17],m)<<std::endl;
            else{
                auto score=m==9?&ranker:m==15?&combined:&challenger;
                std::cout<<multi_pass<true>(c,h,score,m,m==16?&combined:nullptr)<<std::endl;
            }
        }
        return std::cout?rc:3;
    }catch(const std::exception& e){
        std::cerr<<e.what()<<'\n';return 3;
    }
}
