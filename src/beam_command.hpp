#pragma once
#include "search.hpp"
#include "resident_pdb.hpp"
#include "layer_beam.hpp"
#include <iomanip>
#include <iostream>
#include <cmath>
using namespace p24;
inline int beam_command(int argc,char** argv,std::istream& input=std::cin,p24::ResidentPdb* cache=nullptr){try{
    std::string root="db",mode="ranktie";double seconds=5;
    for(int i=1;i<argc;++i){std::string a=argv[i];auto val=[&](){if(++i>=argc)throw std::invalid_argument("missing value");return std::string(argv[i]);};
        if(a=="--root")root=val();else if(a=="--mode")mode=val();else if(a=="--seconds")seconds=std::stod(val());else if(a=="--progress")progress_enabled=true;else throw std::invalid_argument("unknown beam flag");}
    if(!std::isfinite(seconds)||seconds<.1||seconds>120||(mode!="beam"&&mode!="ranktie"&&mode!="rankglobal"&&mode!="rankv2"&&mode!="cutoff4"&&mode!="mix3"))throw std::invalid_argument("invalid beam options");
    Board b{};for(auto& t:b){int n;if(!(input>>n)||n<0||n>=N)throw std::invalid_argument("invalid board");t=uint8_t(n);}if(!solvable(b))throw std::invalid_argument("unsolvable");
    Heuristic h;progress_group.clear();
    PdbLease lease(h,cache,root,"6666",true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    auto start=Clock::now(),deadline=start+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(seconds));
    int lower=h(b);BeamStats st;std::string path;bool found=false;
    progress_group.clear();progress("searching","expand",{{"budget_ms",static_cast<long long>(seconds*1000)},{"expanded",0},{"lower",lower},{"incumbent",-1}});
    LayerBeam beam(b,h,st,mode=="ranktie"?1:mode=="rankglobal"?2:mode=="rankv2"?3:(mode=="cutoff4"||mode=="mix3")?6:0);
    LayerBeam diverse(b,h,st,7);
    const std::array<size_t,4> widths{512,2048,8192,32768};
    for(unsigned i=0;Clock::now()<deadline&&(!found||int(path.size())>lower);++i){
        (mode=="mix3"&&i%2==1?diverse:beam).pass(widths[std::min<size_t>(i,3)],0x24c0ffeeULL+uint64_t(i)*0x9e3779b97f4a7c15ULL,deadline,path,found,lower);
        search_progress(st.expanded,lower,found?int(path.size()):-1,st.peak_records);
    }
    double elapsed=std::chrono::duration<double>(Clock::now()-start).count();
    if(found&&(!replay(b,path)||int(path.size())<lower))throw std::logic_error("invalid beam path");
    progress("finalizing","verify_result",{{"expanded",static_cast<long long>(st.expanded)},{"lower",lower},{"incumbent",found?static_cast<long long>(path.size()):-1},{"search_ms",static_cast<long long>(elapsed*1000)},{"peak_nodes",static_cast<long long>(st.peak_records)}});
    std::cout<<"found="<<found<<" optimal="<<(found&&int(path.size())==lower)<<" lower="<<lower<<" length="<<(found?int(path.size()):-1)<<" expanded="<<st.expanded<<" seconds="<<std::setprecision(9)<<elapsed<<" peak_nodes="<<st.peak_records<<'\n';if(found)std::cout<<path<<'\n';
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
