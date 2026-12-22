#pragma once
// Re-evaluate from the other endpoint. Scores change ranking only.
struct TwoEnds {
    const Atlas& atlas;
    const FastEdge& base;
    int forward,backward;
    int operator()(const Board& b,int z,int a,int c)const{
        int s=base(b,z,a,c),p=base.high*std::max(a,c)+base.low*std::min(a,c);
        int t=0;
        if(backward){
            Eval other(atlas,inverse(b),b[z]);
            t=base.high*other.bound()+base.low*std::min(other.sum[0],other.sum[1]);
        }
        return 4*(s-p)+forward*p+backward*t;
    }
};
