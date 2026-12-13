#pragma once
#include "puzzle.hpp"
#include <array>
#include <fstream>
#include <unordered_map>
#include <sstream>
namespace p24::ppsr {
struct Rule{uint8_t z,len,outlen;uint32_t code,out;};
inline std::string decode(uint32_t code,unsigned len){
    std::string p;for(unsigned i=0;i<len;++i)p+=LABEL[(code>>(2*i))&3];return p;
}
inline Board permutation(int z,uint32_t code,unsigned len){
    Board b=goal();for(unsigned i=0;i<len;++i){
        int q=neighbor(z,(code>>(2*i))&3);if(q<0)throw std::logic_error("illegal rule");std::swap(b[z],b[q]);z=q;
    }return b;
}
inline void verify(const Rule& r){
    if(r.z>=N||r.len<2||r.len>14||r.outlen>=r.len||((r.len-r.outlen)&1)||r.code>>(2*r.len)||r.out>>(2*r.outlen)||
        permutation(r.z,r.code,r.len)!=permutation(r.z,r.out,r.outlen))throw std::logic_error("invalid PPSR rule");
}
struct Stats{uint64_t applied=0,gain=0,probes=0;};
class Dictionary{
    struct Node{std::array<uint32_t,4> edge{};int outlen=-1;uint32_t out=0;};
    std::array<std::vector<Node>,N> trie;
    size_t count_=0;
public:
    explicit Dictionary(const std::string& file){
        for(auto& t:trie)t.emplace_back();
        std::ifstream f(file);if(!f)throw std::runtime_error("PPSR rule file");
        unsigned z,len,outlen;uint32_t code,out;
        while(f>>z>>len>>code>>outlen>>out){
            if(z>=N||len>14||outlen>=len)throw std::logic_error("rule fields");
            Rule r{uint8_t(z),uint8_t(len),uint8_t(outlen),code,out};verify(r);
            auto& t=trie[z];uint32_t at=0;
            for(unsigned i=0;i<len;++i){unsigned m=(code>>(2*i))&3;
                if(!t[at].edge[m]){t[at].edge[m]=uint32_t(t.size());t.emplace_back();}
                at=t[at].edge[m];
            }
            if(t[at].outlen>=0)throw std::logic_error("duplicate rule");
            t[at].outlen=int(outlen);t[at].out=out;++count_;
        }
        if(!f.eof()||!count_)throw std::logic_error("rule parse");
    }
    size_t size()const{return count_;}
    // Strictly decreasing, leftmost/longest rule application.
    std::string rewrite(const Board& b,std::string p,unsigned maxlen,Stats& st)const{
        if(maxlen<2||maxlen>14||!replay(b,p))throw std::logic_error("PPSR input");
        for(;;){
            int z=blank(b);bool changed=false;
            for(size_t i=0;i<p.size();++i){
                unsigned bestlen=0;std::string replacement;
                auto m0=std::find(LABEL,LABEL+4,p[i])-LABEL;
                if(i+1<p.size()&&p[i+1]==LABEL[m0^1])bestlen=2;
                const auto& t=trie[z];uint32_t at=0;
                for(unsigned j=0;j<maxlen&&i+j<p.size();++j){
                    unsigned m=unsigned(std::find(LABEL,LABEL+4,p[i+j])-LABEL);
                    ++st.probes;at=t[at].edge[m];if(!at)break;
                    if(t[at].outlen>=0&&j+1>=bestlen){
                        bestlen=j+1;replacement=decode(t[at].out,unsigned(t[at].outlen));
                    }
                }
                if(bestlen){
                    st.gain+=bestlen-replacement.size();++st.applied;
                    p.replace(i,bestlen,replacement);changed=true;break;
                }
                z=neighbor(z,int(m0));if(z<0)throw std::logic_error("PPSR walk");
            }
            if(!changed)break;
        }
        if(!replay(b,p))throw std::logic_error("PPSR result");
        return p;
    }
};
}
