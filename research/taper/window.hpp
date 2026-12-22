#pragma once
struct Window: Diverse {
    int cutoff,ratio;
    int limit(int depth,int w)const{
        return depth<cutoff?w:std::max(64,w/ratio);
    }
};
