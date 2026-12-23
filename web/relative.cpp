// Model 33 adapter for the web server's resident protocol. Input uses blank 24.
#define WITH_ATLAS
#define WITH_LOCAL_RANK
#define WITH_CHALLENGERS
#define WITH_NEIGHBORS
#define P24_DUEL_LIBRARY
#include "../research/phase/duel.cpp"
#include "../research/robust/early.hpp"
#include "compact_generate.hpp"

static void generate_patch(const std::string& root,int z){
    std::vector<int> g{12,17,18,19,22,23,24};
    if(z==24||std::erase(g,z)!=1)throw std::invalid_argument("invalid patch");
    progress_group="patch "+std::to_string(z);
    ZeroAware extra;
    auto d=generate_compact(g,&extra,{},false,nullptr,z);
    auto file=root+"/patch"+std::to_string(z)+".bin";
    progress("preparing","base_write");
    write_pdb(file,d);
    progress("preparing","zero_write");
    extra.write(file+".zero.gz",d.size(),g);
    if(ZeroAware::read(file+".zero.gz",d.size(),g).records!=extra.records)
        throw std::runtime_error("invalid patch archive");
}

int main(int argc,char** argv){
    try{
        progress_enabled=true;
        if(argc==5&&std::string(argv[1])=="patch"){
            generate_patch(argv[2],std::stoi(argv[3]));
            return 0;
        }
        if(argc!=2||std::string(argv[1])!="resident")return 2;
        Heuristic h;
        std::cout<<"P24_READY"<<std::endl;
        for(std::string line;std::getline(std::cin,line);){
            std::istringstream in(line);
            int n;
            std::string root,flag,extra;
            if(!(in>>n>>std::quoted(root)>>std::quoted(flag))||n!=2||flag!="--progress")
                throw std::invalid_argument("expected DB root and progress flag");
            Input c{0,-1,{}};
            for(auto& t:c.b){
                int x;if(!(in>>x)||x<0||x>=25)throw std::invalid_argument("invalid tile");
                t=x;
            }
            if(in>>extra||!solvable(c.b))throw std::invalid_argument("invalid board");
            if(!atlas){
                moving::patch_root=root;
                h.pdbs.emplace_back("6666",root,true,true,false,0,true);
                h.fast_lines=h.lazy_partitions=true;
                prepare(h);moving::check_reverse(*atlas);malloc_trim(0);
            }else{
                if(root!=moving::patch_root)throw std::invalid_argument("changed DB root");
                progress("loading","cache_hit");
            }
            progress_group.clear();
            progress("searching","starting");
            Result r;Trace t;
            if(c.b==goal()){r.found=true;r.lower=0;}
            else early_search(c,h,33,&r,&t);
            if(!r.found||!replay(c.b,r.path))throw std::logic_error("invalid result");
            progress("finalizing","replay",{{"incumbent",int(r.path.size())},{"expanded",static_cast<long long>(t.beam_e)},{"lower",r.lower}});
            std::cout<<"found=1 optimal="<<(int(r.path.size())==r.lower)<<" lower="<<r.lower
                     <<" length="<<r.path.size()<<" expanded="<<t.beam_e<<" peak_nodes=0 seconds="
                     <<std::setprecision(9)<<t.elapsed<<"\n"<<r.path<<"\nP24_END\t0"<<std::endl;
        }
    }catch(const std::exception& e){std::cerr<<e.what()<<"\nP24_END\t1"<<std::endl;return 1;}
}
