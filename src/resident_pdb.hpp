#pragma once
#include "pdb.hpp"
#include <tuple>
#include <sstream>
namespace p24 {
// Only immutable loaded PDB data survives requests. Search state is never cached.
struct ResidentPdb {
    using Key=std::tuple<std::string,std::string,bool,bool,bool,int,bool,std::string>;
    Key key{};
    std::vector<Pdb> tables;
    bool loaded=false;
};
class PdbLease {
    Heuristic& h;
    ResidentPdb* cache;
    bool ready=false;
public:
    PdbLease(Heuristic& target,ResidentPdb* c,const std::string& root,const std::string& names,
             bool packed,bool zero,bool direct,int rank_mode,bool component,const std::string& base=""):h(target),cache(c){
        const ResidentPdb::Key key{root,names,packed,zero,direct,rank_mode,component,base};
        if(cache&&cache->loaded&&cache->key==key){
            h.pdbs.swap(cache->tables);
            ready=true;progress_group.clear();progress("loading","cache_hit");return;
        }
        if(cache){cache->loaded=false;std::vector<Pdb>().swap(cache->tables);cache->key=key;progress_group.clear();progress("loading","cache_miss");}
        std::stringstream ss(names);std::string p;
        while(std::getline(ss,p,','))if(!p.empty()&&p!="none")h.pdbs.emplace_back(p,root,packed,zero,direct,rank_mode,component);
        if(!base.empty())h.pdbs.emplace_back(base,root,packed,false,false,rank_mode);
        ready=true;
    }
    PdbLease(const PdbLease&)=delete;
    PdbLease& operator=(const PdbLease&)=delete;
    ~PdbLease(){if(cache&&ready){cache->tables.swap(h.pdbs);cache->loaded=true;}}
};
}
