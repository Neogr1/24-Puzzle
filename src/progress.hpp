#pragma once
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <string>
#include <utility>

namespace p24 {
// Opt-in, line-oriented stderr telemetry. stdout remains the solver protocol.
inline bool progress_enabled=false;
inline std::string progress_group;
inline void progress(const char* phase,const char* step,
                     std::initializer_list<std::pair<const char*,long long>> metrics={}){
    if(!progress_enabled)return;
    std::cerr<<"P24_PROGRESS\t"<<phase<<'\t'<<step<<'\t'<<progress_group;
    for(const auto& [name,value]:metrics)std::cerr<<'\t'<<name<<'='<<value;
    std::cerr<<'\n';
}
inline void search_progress(uint64_t expanded,int lower,int incumbent,size_t peak){
    progress("searching","expand",{{"expanded",static_cast<long long>(expanded)},
        {"lower",lower},{"incumbent",incumbent},{"peak_nodes",static_cast<long long>(peak)}});
}
}
