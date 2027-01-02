#pragma once
// Only changes which nodes survive a full layer. The caller performs the
// final nth_element by score and hash. No score is used as a lower bound.
struct Quota {
    const FastEdge& primary;
    const FastEdge& secondary;
    int divisor;
    int operator()(const Board& b,int z,int a,int c)const{return primary(b,z,a,c);}

    template<class Node,class History>
    void diversify(std::vector<Node>& next,const History&,int depth,int width)const{
        if(!divisor || depth<14 || depth>=52)return;
        auto boundary=next.begin()+width-width/divisor;
        std::nth_element(next.begin(),boundary,next.end(),[](const Node& a,const Node& b){
            return a.score!=b.score?a.score<b.score:a.hash<b.hash;
        });
        // Freeze the primary's core. Its scores need not share a scale
        // with the second table. Children are always scored from scratch.
        for(auto i=next.begin();i!=boundary;++i)i->score=std::numeric_limits<int>::min();
        for(auto i=boundary;i!=next.end();++i){
            const auto& v=i->groups.v;
            int a=0,c=0;
            for(int g=0;g<4;++g){a+=v[0][g];c+=v[1][g];}
            i->score=secondary(i->b,i->z,a,c);
        }
    }
};
