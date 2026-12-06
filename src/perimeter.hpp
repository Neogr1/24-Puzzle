#pragma once
#include "puzzle.hpp"
#include <unordered_map>

namespace p24 {
// A shallow exact reverse BFS. Each entry stores the move toward the goal.
// Construction is included in the search budget.
class Perimeter {
    struct Entry {uint8_t distance,move;};
    std::unordered_map<Key,Entry,Hash> entries;
    int covered=0;
public:
    explicit Perimeter(int depth){
        if(depth<0||depth>12)throw std::invalid_argument("perimeter depth must be 0..12");
        covered=depth;
        Key root=pack(goal());entries.emplace(root,Entry{0,255});
        std::vector<Key> layer{root};
        for(int d=1;d<=depth;++d){
            std::vector<Key> next;
            for(Key key:layer){
                Board b=unpack(key);int z=blank(b);
                for(int m=0;m<4;++m){
                    int p=neighbor(z,m);if(p<0)continue;
                    std::swap(b[z],b[p]);Key child=pack(b);
                    if(entries.emplace(child,Entry{uint8_t(d),uint8_t(m^1)}).second)next.push_back(child);
                    std::swap(b[z],b[p]);
                }
            }
            layer.swap(next);
        }
    }
    int depth()const{return covered;}
    size_t size()const{return entries.size();}
    int distance(Key key)const{
        auto it=entries.find(key);return it==entries.end()?-1:int(it->second.distance);
    }
    std::string suffix(Key key)const{
        auto it=entries.find(key);if(it==entries.end())throw std::logic_error("missing perimeter state");
        std::string path;Board b=unpack(key);int z=blank(b),remaining=it->second.distance;
        while(remaining){
            int m=it->second.move,p=neighbor(z,m);if(p<0)throw std::logic_error("bad perimeter move");
            path+=LABEL[m];std::swap(b[z],b[p]);z=p;
            it=entries.find(pack(b));
            if(it==entries.end()||it->second.distance!=--remaining)throw std::logic_error("bad perimeter chain");
        }
        if(b!=goal())throw std::logic_error("bad perimeter endpoint");
        return path;
    }
};
}
