#pragma once
// Each group retains at least one unpenalized representative. Group size only
// affects the beam, never the distance bound or the incumbent.
struct Diverse {
    const FastEdge& base;
    int grouping,strength;
    int operator()(const Board& b,int z,int a,int c)const{
        return base(b,z,a,c);
    }
    template<class Node,class History>
    void diversify(std::vector<Node>& next,const History& hist,int depth,int width)const{
        if(!strength||depth<9)return;
        size_t n=next.size();
        std::vector<unsigned> group(n);
        // Same blank cell, a recent ancestor, or same four misplaced corners.
        unsigned count=grouping==0?25:grouping==3?65536:width;
        std::vector<unsigned> order(n),freq(count);
        for(unsigned i=0;i<n;i++){
            const auto& e=next[i];
            order[i]=i;
            if(grouping==0)group[i]=e.z;
            else if(grouping==3){
                unsigned h=0;
                for(int p:{0,4,20,24})h=h*31u+e.b[p];
                group[i]=(h*2654435761u)>>16;
            }else{
                unsigned j=e.trace;
                int lag=grouping==1?3:8;
                for(int u=1;u<lag;u++)j=hist[j].parent;
                group[i]=j%width; // contiguous indices in a single layer of size <= width
            }
        }
        std::sort(order.begin(),order.end(),[&](unsigned i,unsigned j){
            return next[i].score!=next[j].score?next[i].score<next[j].score:next[i].hash<next[j].hash;
        });
        for(auto i:order){
            unsigned f=++freq[group[i]];
            next[i].score+=strength*(31-__builtin_clz(f));
        }
    }
};
