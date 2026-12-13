#pragma once
#include "ppsr.hpp"
namespace p24::ppsr {
inline int symbol(char c){auto m=std::find(LABEL,LABEL+4,c)-LABEL;if(m>=4)throw std::logic_error("symbol");return int(m);}
inline Board word_perm(int z,const std::string& s){
    auto b=goal();for(char c:s){int q=neighbor(z,symbol(c));if(q<0)throw std::logic_error("word illegal");std::swap(b[z],b[q]);z=q;}return b;
}
struct LongStats{uint64_t strict=0,equal=0,gain=0,probes=0;};
class LongTrie{
    struct Node{std::array<uint32_t,4> next{};int output=-1;};
    std::array<std::vector<Node>,N> roots;
    std::vector<std::string> outputs;
    size_t count=0;
public:
    LongTrie(){for(auto& t:roots)t.emplace_back();}
    void add(int z,const std::string& a,const std::string& b){
        if(z<0||z>=N||a.empty()||a.size()>30||std::pair(b.size(),b)>=std::pair(a.size(),a)||word_perm(z,a)!=word_perm(z,b))throw std::logic_error("long rule");
        auto& t=roots[z];uint32_t at=0;
        for(char c:a){int m=symbol(c);if(!t[at].next[m]){t[at].next[m]=uint32_t(t.size());t.emplace_back();}at=t[at].next[m];}
        int id=t[at].output;
        if(id<0){t[at].output=int(outputs.size());outputs.push_back(b);++count;}
        else if(std::pair(b.size(),b)<std::pair(outputs[id].size(),outputs[id]))outputs[id]=b;
    }
    void strict_file(const std::string& path){
        std::ifstream f(path);if(!f)throw std::runtime_error("strict file");
        unsigned z,n,k;uint32_t a,b;while(f>>z>>n>>a>>k>>b)add(int(z),decode(a,n),decode(b,k));
        if(!f.eof())throw std::logic_error("strict parse");
    }
    void word_file(const std::string& path){
        std::ifstream f(path);if(!f)throw std::runtime_error("word file");
        int z;std::string a,b;while(f>>z>>a>>b)add(z,a,b=="-"?"":b);
        if(!f.eof())throw std::logic_error("word parse");
    }
    size_t size()const{return count;}
    std::string rewrite(const Board& b,std::string p,unsigned maxlen,bool allow_equal,LongStats& st)const{
        if(!replay(b,p))throw std::logic_error("input path");
        // Globally strictly decreasing (length, lexicographic word).
        // Prefer any shortening to a neutral rewrite; cap neutral steps.
        for(unsigned iteration=0;iteration<4096;++iteration){
            size_t at=0,n=0;std::string out;bool strict=false;int z=blank(b);
            for(size_t i=0;i<p.size();++i){
                auto consider=[&](size_t k,const std::string& r){
                    bool shorter=k>r.size();
                    if(!shorter&&(!allow_equal||st.equal>=256))return;
                    if(!n||(shorter&&!strict)||(shorter==strict&&k-r.size()>n-out.size())){
                        at=i;n=k;out=r;strict=shorter;
                    }
                };
                int m=symbol(p[i]);if(i+1<p.size()&&symbol(p[i+1])==(m^1))consider(2,"");
                uint32_t pos=0;const auto& t=roots[z];
                for(unsigned j=0;j<maxlen&&i+j<p.size();++j){
                    ++st.probes;pos=t[pos].next[symbol(p[i+j])];if(!pos)break;
                    if(t[pos].output>=0)consider(j+1,outputs[t[pos].output]);
                }
                z=neighbor(z,m);if(z<0)throw std::logic_error("scan");
            }
            if(!n)break;
            if(strict){++st.strict;st.gain+=n-out.size();}else{++st.equal;if(!(out<p.substr(at,n)))throw std::logic_error("nondecreasing");}
            p.replace(at,n,out);
        }
        if(!replay(b,p))throw std::logic_error("rewrite replay");
        return p;
    }
};
}
