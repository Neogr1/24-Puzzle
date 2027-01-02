#pragma once
// Used inside the same namespace as run(). A checkpoint never outlives
// the two branches of one search. Both use the same initial upper bound.
struct ReverseFork {
    const FastEdge& rank;
    int cutoff;
    using Layer=std::vector<WorkNode<true>>;
    using History=std::vector<Link>;
    static constexpr int split=24;
    Layer saved;
    History links;
    int saved_side=0;

    int operator()(const Board& b,int z,int a,int c)const{return rank(b,z,a,c);}
    int limit(int depth,int width)const{return depth<cutoff?width:width/4;}
    void save(const Layer& layer,const History& history,int side,int depth){
        if(depth==split && saved.empty() && !resuming){
            saved=layer;
            links=history;
            saved_side=side;
        }
    }
    bool resuming=false;
    int resume(Layer& layer,History& history,int& side){
        if(!resuming)return 0;
        layer.swap(saved);
        history.swap(links);
        side=saved_side;
        return split;
    }
};

inline Answer fork_reverse(const Atlas& atlas,const Board& board,int width,int upper,
                           Clock::time_point end,const FastEdge& rank,int cutoff){
    ReverseFork fork{rank,cutoff,{},{}};
    auto a=run<true>(atlas,board,width,0,24,upper,end,&fork);
    if(fork.saved.empty()||Clock::now()>=end)return a;
    fork.resuming=true;
    auto b=run<true>(atlas,board,width,0,0,upper,end,&fork);
    a.expanded+=b.expanded;
    if(!b.moves.empty()&&(a.moves.empty()||b.moves.size()<a.moves.size()))
        a.moves=std::move(b.moves);
    return a;
}
