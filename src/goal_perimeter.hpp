#pragma once
#include "puzzle.hpp"
#include <unordered_map>
#include <chrono>
namespace p24 {
// Exact reverse BFS from the goal. Each record stores its shortest distance
// and a legal move towards the preceding BFS layer. Built once per process.
class GoalPerimeter {
    struct Entry{uint8_t distance,move;};
    std::unordered_map<Key,Entry,Hash> table;
    unsigned radius_;
public:
    explicit GoalPerimeter(unsigned radius):radius_(radius){
        if(radius>16)throw std::invalid_argument("perimeter radius");
        table.reserve(radius<=12?65536:1048576);
        std::vector<Key> frontier{pack(goal())};
        table.emplace(frontier.front(),Entry{0,255});
        for(unsigned depth=1;depth<=radius;++depth){
            std::vector<Key> next;
            for(auto k:frontier){auto b=unpack(k);int z=blank(b);
                for(int m=0;m<4;++m){int q=neighbor(z,m);if(q<0)continue;
                    auto c=moved_key(k,z,q,b[q]);
                    if(table.emplace(c,Entry{uint8_t(depth),uint8_t(m^1)}).second)next.push_back(c);
                }
            }
            frontier.swap(next);
        }
    }
    size_t size()const{return table.size();}
    unsigned radius()const{return radius_;}
    int distance(Key k)const{auto i=table.find(k);return i==table.end()?-1:i->second.distance;}
    std::string suffix(Key k)const{
        std::string p;auto b=unpack(k);int z=blank(b),d=distance(k);
        if(d<0)throw std::logic_error("missing perimeter key");
        while(d){
            auto e=table.at(k);int m=e.move,q=neighbor(z,m);
            if(q<0||e.distance!=d)throw std::logic_error("perimeter step");
            k=moved_key(k,z,q,b[q]);std::swap(b[z],b[q]);z=q;p+=LABEL[m];--d;
            if(distance(k)!=d)throw std::logic_error("perimeter distance");
        }
        if(b!=goal())throw std::logic_error("perimeter goal");return p;
    }
};
}
