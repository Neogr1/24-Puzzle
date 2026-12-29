namespace moving {
using SavedNode=WorkNode<true>;
struct Fork {
    Board origin{};
    int upper=0,width=0;
    std::vector<Link> trace;
    std::array<std::vector<SavedNode>,3> layers;
    int end[3]{};
    std::vector<uint8_t> visited;
    void reset(Board b,int lim,int w,bool mark){
        origin=b;upper=lim;width=w;
        for(auto& l:layers)l.clear();
        trace.clear();visited.clear();
        if(mark)visited.resize(1<<22);
    }
    size_t index(uint64_t key,int depth)const{
        return (key^(uint64_t(depth)*0x9e3779b97f4a7c15ULL))>>42;
    }
};
}
static moving::Fork cache;
