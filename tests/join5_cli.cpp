// Research CLI. Run instrument_width.py then instrument_join.py before compiling.
#include "join5.hpp"
#include <iomanip>
#include <iostream>
#include <sstream>
int main(int argc,char** argv){
    using namespace p24;
    if(argc!=2){
        std::cerr<<"Usage: join5 PDB_ROOT < boards.txt\n"
                 <<"One row per board. Tiles are 0 to 23, blank is 24.\n";
        return 2;
    }
    try{
        Heuristic h;
        h.fast_lines=h.lazy_partitions=true;
        bool ready=false;
        std::string line;
        size_t id=0;
        std::cout<<"line,length,initial_length,lower,expanded,prefix_s,search_s,path\n";
        while(std::getline(std::cin,line)){
            ++id;
            if(line.empty()||line[0]=='#')continue;
            std::istringstream in(line);
            Board b{};
            for(auto& v:b){
                int x;
                if(!(in>>x)||x<0||x>=N)
                    throw std::invalid_argument("invalid tile on line "+std::to_string(id));
                v=static_cast<uint8_t>(x);
            }
            std::string extra;
            if(in>>extra||!valid(b)||!solvable(b))
                throw std::invalid_argument("invalid or unsolvable board on line "+std::to_string(id));
            if(!ready){
                h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);
                ready=true;
            }
            auto t=join5::solve5(b,h);
            std::cout<<id<<','<<t.path.size()<<','<<t.seed.size()<<','<<t.lower<<','
                     <<t.expanded<<','<<std::fixed<<std::setprecision(6)<<t.prefix<<','
                     <<t.elapsed<<','<<t.path<<std::endl;
        }
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
    return 0;
}
