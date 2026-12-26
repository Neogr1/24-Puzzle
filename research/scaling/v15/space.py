from generate import save
from pathlib import Path
s=Path('../v11/v11.cpp').read_text().replace('struct Puzzle{','''struct Puzzle{
    int mode=0;uint64_t left=0,total=0;
    using U=uint64_t;
    static constexpr U all=(1ULL<<49)-1,row=all/127;
    static U ns(U x){return (((x&~row)>>1)|((x&~(row<<6))<<1)|(x>>7)|(x<<7))&all;}
    static int space(U x,int type){
        U y=ns(x);
        if(type==0)return popcount(x|y);
        if(type==1)return popcount(x&~y);
        if(type==2)return popcount(y&~x);
        if(type==3)return popcount(y);
        U u=x>>7,d=(x<<7)&all,l=(x&~row)>>1,r=(x&~(row<<6))<<1;
        U two=(u&d)|(l&r)|((l|r)&(u|d));
        if(type==4)return popcount(x&~two);
        if(type==5)return popcount(x&~y)*2+popcount(x&~two)+popcount(x|y);
        if(type==6)return popcount(x|y)+popcount(ns(y)|y|x);
        return popcount((x&u))+popcount(x&l);
    }
''').replace('p.option=stoi(argv[3]);','p.option=5;p.mode=stoi(argv[3]);')
s=s.replace('struct Node{','struct Node{uint64_t vacant=0;').replace('struct Node{uint64_t vacant=0;', 'struct Node{').replace('int md=0;};','int md=0;uint64_t vacant=0;};')
s=s.replace('root.score=initScore', '''for(int i=0;i<n;i++)if(i!=b[i]||i==root.z)root.vacant|=1ULL<<i;
        root.score=initScore''')
s=s.replace('c.pos[t]=z;', 'c.vacant=(a.vacant|(1ULL<<q))&~(uint64_t(t==z)<<z);c.pos[t]=z;')
s=s.replace('keys.push_back({score,','''int extra=0;
                    if(mode){
                        U x=(a.vacant|(1ULL<<q))&~(U(t==z)<<z);
                        static const int scales[]={0,1000,3000,6000,-1000,-3000,-6000,500,1500};
                        extra=scales[mode%10]*space(x,mode/10);
                    }
                    keys.push_back({score+extra,''')
save(s,'space')
