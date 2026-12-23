#pragma once
// Loaded inside namespace moving after Window. Rank only within groups.
// Scores of different groups do not affect each other's penalty.
struct LocalWindow: Window {
    template<class Node,class History>
    void diversify(std::vector<Node>& next,const History& hist,int depth,int width)const{
        if(!strength||depth<9)return;
        if(grouping!=1)return Diverse::diversify(next,hist,depth,width);
        unsigned n=next.size();
        std::vector<unsigned> offsets(width+1),group(n),order(n);
        for(unsigned i=0;i<n;++i){
            unsigned j=hist[hist[next[i].trace].parent].parent;
            ++offsets[(group[i]=j%width)+1];
        }
        for(int j=1;j<=width;++j)offsets[j]+=offsets[j-1];
        for(unsigned i=0;i<n;++i)order[offsets[group[i]]++]=i;
        unsigned start=0;
        for(int j=0;j<width;++j){
            unsigned stop=offsets[j];
            if(stop>start+1){
                std::sort(order.begin()+start,order.begin()+stop,[&](unsigned a,unsigned b){
                    return next[a].score!=next[b].score?next[a].score<next[b].score:next[a].hash<next[b].hash;
                });
                for(unsigned k=start+1;k<stop;++k)
                    next[order[k]].score+=strength*(31-__builtin_clz(k-start+1));
            }
            start=stop;
        }
    }
};
