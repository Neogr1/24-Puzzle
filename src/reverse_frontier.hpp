#pragma once
#include "puzzle.hpp"
#include "grouped_open.hpp"
#include <chrono>
#include <unordered_map>

namespace p24 {
// Target-specific reverse heuristic. Relabeling to target coordinates is
// valid for Manhattan/LIS, but not for a fixed-blank PDB.
class ReverseFrontier {
    static constexpr uint32_t NONE=UINT32_MAX;
    struct Record {Key key;uint32_t parent,g;uint8_t move,z;};
    std::vector<Record> records;
    std::unordered_map<Key,uint32_t,Hash> index;
    std::array<int,N> target_pos{};
    std::array<std::array<uint8_t,N>,N> distances{};
    unsigned max_g=0;
    uint64_t expansions=0;
    double seconds=0;
    int heuristic(const Board& b)const{
        int h=0;
        for(int p=0;p<N;++p)if(b[p]!=BLANK)h+=distances[b[p]][p];
        for(int axis=0;axis<2;++axis)for(int l=0;l<5;++l){
            int lis[5],len=0,n=0;
            for(int j=0;j<5;++j){
                int tile=b[axis?5*j+l:5*l+j];if(tile==BLANK)continue;
                int target=target_pos[tile];
                if((axis?target%5:target/5)!=l)continue;
                int t=axis?target/5:target%5;
                auto it=std::lower_bound(lis,lis+len,t);
                if(it==lis+len)++len;*it=t;++n;
            }
            h+=2*(n-len);
        }
        return h;
    }
public:
    using Clock=std::chrono::steady_clock;
    ReverseFrontier(const Board& target,size_t cap,Clock::time_point deadline,double w=2.2){
        auto begin=Clock::now();
        for(int p=0;p<N;++p)target_pos[target[p]]=p;
        for(int t=0;t<N;++t)for(int p=0;p<N;++p)distances[t][p]=md(target_pos[t],p);
        GroupedOpen open;open.reweight(w);
        records.reserve(std::min<size_t>(cap,100000));index.reserve(std::min<size_t>(cap,100000));
        auto add=[&](Key key,uint32_t parent,uint32_t g,uint8_t m,uint8_t z,int h){
            auto id=uint32_t(records.size());records.push_back({key,parent,g,m,z});
            index[key]=id;open.push(id,g,uint16_t(h));max_g=std::max(max_g,g);
        };
        const Key target_key=pack(target);
        add(pack(goal()),NONE,0,255,BLANK,heuristic(goal()));
        uint64_t iterations=0;
        while(!open.empty()&&records.size()+4<=cap){
            if((iterations++&255)==0&&Clock::now()>=deadline)break;
            uint32_t id=open.top();open.pop();auto r=records[id];
            if(index.at(r.key)!=id)continue;
            if(r.key==target_key)break;
            ++expansions;
            Board b=unpack(r.key);
            for(int m=0;m<4;++m){
                if(r.move!=255&&m==(r.move^1))continue;
                int p=neighbor(r.z,m);if(p<0)continue;
                int tile=b[p];Key k=moved_key(r.key,r.z,p,tile);uint32_t g=r.g+1;
                auto it=index.find(k);
                if(it!=index.end()&&records[it->second].g<=g)continue;
                std::swap(b[r.z],b[p]);int h=heuristic(b);std::swap(b[r.z],b[p]);
                add(k,id,g,uint8_t(m),uint8_t(p),h);
            }
        }
        seconds=std::chrono::duration<double>(Clock::now()-begin).count();
    }
    size_t size()const{return records.size();}
    uint64_t expanded()const{return expansions;}
    double elapsed()const{return seconds;}
    unsigned depth_bound()const{return max_g;}
    // g is a feasible suffix length, not an exact distance or a lower bound.
    int distance(Key k)const{
        auto it=index.find(k);return it==index.end()?-1:int(records[it->second].g);
    }
    std::string suffix(Key k)const{
        auto it=index.find(k);if(it==index.end())throw std::logic_error("missing reverse meeting");
        std::string result;
        for(auto id=it->second;records[id].parent!=NONE;id=records[id].parent)
            result+=LABEL[records[id].move^1];
        if(result.size()!=records[it->second].g||!replay(unpack(k),result))
            throw std::logic_error("invalid reverse suffix");
        return result;
    }
};
}
