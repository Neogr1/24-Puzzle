#pragma once
#include "pdb.hpp"
#include <deque>
#include <random>
#include <unordered_map>
#include <sstream>
#include <chrono>

namespace p24 {
// Dense lexicographic rank for the walking-distance row-count abstraction.
// W=4 is an independent-sized regression (24,964 states); W=5 uses 65,650,495.
// Each state has W rows of counts by goal-row label, one row with a blank.
// Horizontal moves are free; one vertical move transfers one count to blank row.
template<int W> class WalkingTable {
    static_assert(W==4||W==5);
    static constexpr int radix=W+1;
    static constexpr int space=[](){int n=1;for(int i=0;i<W;++i)n*=radix;return n;}();
    static constexpr uint32_t BAD=UINT32_MAX;
    struct Row {int code;std::array<int,W> digits;};
    using Offsets=std::array<uint32_t,126>;
    std::array<int,W> powers{};
    std::array<std::vector<Row>,2> rows;
    std::array<std::vector<int16_t>,2> ids;
    std::array<std::array<std::array<int16_t,W>,126>,2> transfers{};
    std::vector<int32_t> memo,block;
    std::vector<Offsets> offsets;
    std::array<uint32_t,W> starts{};
    int total_code=0;
    uint32_t total=0;
    std::vector<uint8_t> distances;
    struct State {std::array<uint8_t,W> row{};int blank=0;};
    int index(int z,int r,int rem)const{return (z*W+r)*space+rem;}
    bool fits(const Row& a,int rem)const{
        for(int i=0;i<W;++i){if(a.digits[i]>rem%radix)return false;rem/=radix;}return true;
    }
    uint32_t count(int z,int r,int rem){
        int ix=index(z,r,rem);
        if(memo[ix]>=0)return uint32_t(memo[ix]);
        if(r==W-1)return memo[ix]=ids[z==r][rem]>=0?1:0;
        Offsets off;off.fill(BAD);uint32_t n=0;
        const auto& choices=rows[z==r];
        for(size_t i=0;i<choices.size();++i){
            auto& row=choices[i];
            if(!fits(row,rem))continue;
            uint32_t ways=count(z,r+1,rem-row.code);
            if(!ways)continue;
            off[i]=n;n+=ways;
        }
        if(n){block[ix]=int32_t(offsets.size());offsets.push_back(off);}
        memo[ix]=int32_t(n);return n;
    }
    uint32_t rank(const State& s)const{
        uint32_t n=starts[s.blank];int rem=total_code;
        for(int r=0;r<W-1;++r){
            int ix=block[index(s.blank,r,rem)];
            if(ix<0)throw std::logic_error("invalid walking rank prefix");
            auto delta=offsets[ix][s.row[r]];
            if(delta==BAD)throw std::logic_error("invalid walking rank row");
            n+=delta;rem-=rows[s.blank==r][s.row[r]].code;
        }
        if(ids[s.blank==W-1][rem]!=s.row[W-1]||n>=total)throw std::logic_error("invalid walking rank suffix");
        return n;
    }
    State goal_state()const{
        State s;s.blank=W-1;
        for(int r=0;r<W;++r)s.row[r]=uint8_t(ids[r==W-1][powers[r]*(r==W-1?W-1:W)]);
        return s;
    }
    uint32_t encode(const State& s)const{
        uint32_t k=uint32_t(s.blank)<<(7*(W-1));
        for(int r=0;r<W-1;++r)k|=uint32_t(s.row[r])<<(7*r);
        return k;
    }
    State decode(uint32_t k)const{
        State s;s.blank=int(k>>(7*(W-1)));int rem=total_code;
        for(int r=0;r<W-1;++r){s.row[r]=uint8_t((k>>(7*r))&127);rem-=rows[s.blank==r][s.row[r]].code;}
        int id=ids[s.blank==W-1][rem];if(id<0)throw std::logic_error("invalid walking state");
        s.row[W-1]=uint8_t(id);return s;
    }
public:
    WalkingTable(){
        int p=1;for(int i=0;i<W;++i){powers[i]=p;total_code+=(i==W-1?W-1:W)*p;p*=radix;}
        for(auto& a:ids)a.assign(space,-1);
        for(int code=0;code<space;++code){
            Row r{code,{}};int x=code,sum=0;
            for(auto& d:r.digits){d=x%radix;x/=radix;sum+=d;}
            if(sum==W||sum==W-1){int short_row=sum==W-1;ids[short_row][code]=int16_t(rows[short_row].size());rows[short_row].push_back(r);}
        }
        for(int short_row=0;short_row<2;++short_row)for(size_t i=0;i<rows[short_row].size();++i)
            for(int t=0;t<W;++t){
                auto& r=rows[short_row][i];
                transfers[short_row][i][t]=short_row?ids[0][r.code+powers[t]]:
                    r.digits[t]?ids[1][r.code-powers[t]]:-1;
            }
        memo.assign(W*W*space,-1);block.assign(W*W*space,-1);
        for(int z=0;z<W;++z){starts[z]=total;total+=count(z,0,total_code);}
        if(total!=(W==4?24964u:65650495u))throw std::logic_error("walking state count mismatch");
    }
    uint32_t size()const{return total;}
    size_t index_bytes()const{return offsets.size()*sizeof(Offsets)+block.size()*sizeof(int32_t)+memo.size()*sizeof(int32_t);}
    unsigned generate(){
        distances.assign(total,255);
        State root=goal_state();distances[rank(root)]=0;
        std::deque<uint32_t> queue;queue.push_back(encode(root));
        uint32_t seen=1;unsigned maxd=0;
        while(!queue.empty()){
            auto s=decode(queue.front());queue.pop_front();int d=distances[rank(s)];
            if(d>=253)throw std::runtime_error("walking distance overflow");
            for(int dir:{-1,1}){
                int neighbor_row=s.blank+dir;if(neighbor_row<0||neighbor_row>=W)continue;
                for(int t=0;t<W;++t){
                    int remove=transfers[0][s.row[neighbor_row]][t];if(remove<0)continue;
                    State child=s;child.row[neighbor_row]=uint8_t(remove);
                    child.row[s.blank]=uint8_t(transfers[1][s.row[s.blank]][t]);child.blank=neighbor_row;
                    uint32_t id=rank(child);
                    if(distances[id]!=255)continue;
                    distances[id]=uint8_t(d+1);maxd=std::max(maxd,unsigned(d+1));++seen;
                    queue.push_back(encode(child));
                }
            }
        }
        if(seen!=total)throw std::logic_error("walking BFS incomplete");
        return maxd;
    }
    void save(const fs::path& p)const{
        if(distances.size()!=total)throw std::logic_error("walking not generated");
        fs::create_directories(p.parent_path());
        auto tmp=p;tmp+=".tmp";
        std::ofstream out(tmp,std::ios::binary);out.write("P24WD1",6);
        out.put(char(W));out.write(reinterpret_cast<const char*>(distances.data()),distances.size());
        out.close();if(!out)throw std::runtime_error("walking write failed");
        fs::rename(tmp,p);
    }
    void load(const fs::path& p){
        std::ifstream in(p,std::ios::binary);char magic[6];
        if(!in.read(magic,6)||std::string(magic,6)!="P24WD1"||in.get()!=W)throw std::runtime_error("invalid walking archive");
        distances.resize(total);
        if(!in.read(reinterpret_cast<char*>(distances.data()),total)||in.peek()!=EOF||
           std::find(distances.begin(),distances.end(),255)!=distances.end()||distances[rank(goal_state())]!=0)
            throw std::runtime_error("invalid walking table");
    }
    int axis(const Board& b,bool transposed)const{
        static_assert(W==5,"Board is 5x5");
        if(distances.size()!=total)throw std::logic_error("walking table not loaded");
        std::array<int,W> codes{};State s;
        for(int p=0;p<N;++p){
            int r=transposed?p%5:p/5,t=b[p];
            if(t==BLANK)s.blank=r;
            else codes[r]+=powers[transposed?t%5:t/5];
        }
        for(int r=0;r<W;++r){int id=ids[r==s.blank][codes[r]];if(id<0)throw std::logic_error("bad walking board");s.row[r]=uint8_t(id);}
        return distances[rank(s)];
    }
};
struct DirectionalBounds {int md=0,lc=0,inversion=0;};
inline DirectionalBounds directional_bounds(const Board& b,bool transpose_axis){
    DirectionalBounds out;Board a=b;
    if(transpose_axis)for(int p=0;p<N;++p)a[transpose(p)]=transpose(b[p]);
    uint32_t seen=0;int inversions=0;
    for(int p=0;p<N;++p){
        int t=a[p];if(t==BLANK)continue;
        out.md+=std::abs(p/5-t/5);
        inversions+=std::popcount(seen&~((1u<<(t+1))-1));seen|=1u<<t;
    }
    out.inversion=(inversions+3)/4;
    // The total count of moves in this direction has the same parity as MD.
    out.inversion+=(out.inversion-out.md)&1;
    out.lc=out.md;
    for(int row=0;row<5;++row){
        int lis[5],len=0,n=0;
        for(int col=0;col<5;++col){
            int t=a[row*5+col];if(t==BLANK||t/5!=row)continue;
            auto it=std::lower_bound(lis,lis+len,t%5);if(it==lis+len)++len;*it=t%5;++n;
        }out.lc+=2*(n-len);
    }
    return out;
}
inline void walking_check_small(){
    WalkingTable<4> t;
    if(t.generate()!=35||t.size()!=24964)throw std::logic_error("4x4 walking regression");
    std::cout<<"PASS walking 4x4 exact abstraction: 24964 states, diameter 35\n";
}
inline void walking_validate(const WalkingTable<5>& w){
    // Enumerate exact concrete BFS states and all their outgoing edges.
    std::unordered_map<Key,int,Hash> seen;std::vector<Key> layer{pack(goal())};seen.emplace(layer[0],0);
    auto eval=[&](const Board& b){
        auto a=directional_bounds(b,false),c=directional_bounds(b,true);
        int v=w.axis(b,false),h=w.axis(b,true);
        if(a.lc+c.lc!=line_conflict(b)||v<a.md||h<c.md||
           ((v-a.md)&1)||((h-c.md)&1))throw std::logic_error("directional distance mismatch");
        return std::array<int,3>{v,h,std::max({v,a.lc,a.inversion})+std::max({h,c.lc,c.inversion})};
    };
    size_t edges=0;
    for(int d=0;d<=12;++d){
        std::vector<Key> next;
        for(auto k:layer){Board b=unpack(k);auto a=eval(b);
            if(a[2]>d)throw std::logic_error("directional inadmissible");
            int z=blank(b);
            for(int m=0;m<4;++m){int q=neighbor(z,m);if(q<0)continue;
                std::swap(b[z],b[q]);auto c=eval(b);
                if(std::abs(a[0]-c[0])>1||std::abs(a[1]-c[1])>1||std::abs(a[2]-c[2])>1||
                   (m<2?a[0]!=c[0]:a[1]!=c[1]))throw std::logic_error("walking edge mismatch");
                if(d<12){auto ck=pack(b);if(seen.emplace(ck,d+1).second)next.push_back(ck);}
                std::swap(b[z],b[q]);++edges;
            }
        }layer.swap(next);
    }
    std::mt19937 rng(20261207);Board b=goal();
    for(int i=0;i<100000;++i){int z=blank(b),m=rng()%4,q=neighbor(z,m);if(q<0)continue;
        auto a=eval(b);std::swap(b[z],b[q]);auto c=eval(b);
        if(std::abs(a[2]-c[2])>1||(m<2?a[0]!=c[0]:a[1]!=c[1]))throw std::logic_error("walking random edge mismatch");
    }
    std::cout<<"PASS walking validation states="<<seen.size()<<" edges="<<edges<<" random_attempts=100000\n";
}
inline void distance_audit(const Heuristic& h,const WalkingTable<5>* w,const std::string& corpus){
    std::ifstream in(corpus);if(!in)throw std::runtime_error("missing distance audit corpus");
    std::cout<<"case,known_optimal,md,inversion,lc,inv_lc,walking,walking_lc_inv,pdb,combined\n";
    std::string line;
    while(std::getline(in,line)){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream row(line);int id,opt;Board b{};
        if(!(row>>id>>opt))throw std::runtime_error("bad distance audit row");
        for(auto& t:b){int x;if(!(row>>x)||x<0||x>=N)throw std::runtime_error("bad distance audit board");t=uint8_t(x);}
        if(!solvable(b))throw std::runtime_error("bad distance audit parity");
        auto a=directional_bounds(b,false),c=directional_bounds(b,true);
        int md=a.md+c.md,inv=a.inversion+c.inversion,lc=a.lc+c.lc;
        int mix=std::max(a.lc,a.inversion)+std::max(c.lc,c.inversion);
        int wd=-1,wm=-1,base=h(b),combined=std::max(base,mix);
        if(w){int v=w->axis(b,false),hor=w->axis(b,true);wd=v+hor;
            wm=std::max({a.lc,a.inversion,v})+std::max({c.lc,c.inversion,hor});combined=std::max(combined,wm);}
        if(lc!=line_conflict(b)||md!=manhattan(b)||(opt>=0&&std::max(combined,inv)>opt))
            throw std::logic_error("distance audit bound mismatch");
        std::cout<<id<<','<<opt<<','<<md<<','<<inv<<','<<lc<<','<<mix<<','<<wd<<','<<wm<<','<<base<<','<<combined<<'\n';
    }
}
}
