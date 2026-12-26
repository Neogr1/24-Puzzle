from pathlib import Path
s=Path('../v11/v11.cpp').read_text()
def fixed(s):
    return s.replace('struct Puzzle{','struct Puzzle{uint64_t left=0,total=0;').replace('Answer ans;passes=0;', 'total=left=uint64_t(seconds*1000000);Answer ans;passes=0;').replace('if((out.expanded&63)==0&&Clock::now()>=end)return out;', 'if(!left)return out;--left;').replace('Clock::now()<end','left>0').replace('Clock::now()>=end-chrono::milliseconds(int(seconds*(100)))','left<=total/10').replace('Clock::now()>=end','!left')
Path('fixedbase.cpp').write_text(fixed(s))
a=s.index('                    if(zero){')
b=s.index('                    moves[keys.size()]',a)
gate=s[a:b].replace('int gate=','gate=').replace('if(score-zero>gate)continue;', 'gate+=zero;')
s=s[:a]+'                    if(score>gate)continue;\n'+s[b:]
s=s.replace('            if(flip)side^=1;', '            if(flip)side^=1;\n            int gate=2147483647;\n'+gate)
s=s.replace('vector<int> order{0};order.reserve(width);','int count=1;').replace('&&!order.empty()','&&count>0').replace('for(int at:order){','for(int at=0;at<count;at++){')
s=s.replace('order.clear();','count=0;').replace('auto& a=next[order.size()];','auto& a=next[count++];').replace('                order.push_back(int(order.size()));\n','')
s=s.replace('struct Node{','struct alignas(64) Node{')
s=s.replace('int score,index;uint64_t hash;', 'int64_t key;int index;uint32_t low;').replace('keys.push_back({score,int(keys.size()),hash1});','keys.push_back({int64_t(score)*4294967296LL+int64_t(hash1>>32),int(keys.size()),uint32_t(hash1)});').replace('return a.score!=b.score?a.score<b.score:a.hash<b.hash;', 'return a.key!=b.key?a.key<b.key:a.low<b.low;')
s=s.replace('    int blend=10;', '''    uint64_t shift[49][4][49]{};
    int blend=10;''').replace('u.man=dist[z][t]-dist[q][t];','u.man=dist[z][t]-dist[q][t];shift[z][m][t]=zob[z][t]^zob[q][t];')
s=s.replace('a.hash^zob[z][z]^zob[q][q]^zob[z][h]^zob[q][t]^zob[z][t]^zob[q][h]', 'a.hash^zob[z][z]^zob[q][q]^shift[z][m][h]^shift[z][m][t]')
Path('fixedcore.cpp').write_text(fixed(s))
Path('core.cpp').write_text(s)
s=s.replace('int md=0;};','int md=0;array<uint8_t,50> fwd{},rev{};};')
s=s.replace('        auto& cur=live;', '''        root.fwd[49]=root.rev[49]=25;
        for(int i=0;i<n;i++){
            root.fwd[i]=i==root.z?25:unit[i][root.b[i]];
            root.rev[i]=i==root.b[root.z]?25:unit[i][root.pos[i]];
        }
        auto& cur=live;''')
s=s.replace('swap(a.c,a.d);','swap(a.c,a.d);swap(a.fwd,a.rev);')
s=s.replace('c.pos[t]=z;', 'c.fwd[z]=unit[z][t];c.fwd[q]=25;c.rev[t]=unit[t][z];c.pos[t]=z;')
s=s.replace('safe[i][m]=max(0,j)','safe[i][m]=j<0?49:j')
s=s.replace('around(const Board& b','around(const array<uint8_t,50>& b').replace('inversePairs(const Board& b','inversePairs(const array<uint8_t,50>& b')
s=s.replace('col=unit[j][b[j]]','col=b[j]').replace('col=(adj[i][m]<0||j==z)?25:col;','').replace('around(a.b,','around(a.fwd,').replace('inversePairs(a.pos,','inversePairs(a.rev,')
s=s.replace('(adj[i][m]<0||j==z)?25:col','j==z?25:col')
s=s.replace('            \n','\n')
Path('cache.cpp').write_text(s)
Path('fixedcache.cpp').write_text(fixed(s))
