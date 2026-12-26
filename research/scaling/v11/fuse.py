from slim import *
def fuse(s):
    s=s.replace('vector<int> order{0};order.reserve(width);','int count=1;').replace('&&!order.empty()','&&count>0').replace('for(int at:order){','for(int at=0;at<count;at++){')
    s=s.replace('order.clear();','count=0;').replace('auto& a=next[order.size()];','auto& a=next[count++];').replace('order.push_back(int(order.size()));','')
    s=s.replace('    int blend=10;', '''    uint64_t shift[49][4][49]{};
    int blend=10;''').replace('u.man=dist[z][t]-dist[q][t];','u.man=dist[z][t]-dist[q][t];shift[z][m][t]=zob[z][t]^zob[q][t];')
    s=s.replace('a.hash^zob[z][z]^zob[q][q]^zob[z][h]^zob[q][t]^zob[z][t]^zob[q][h]', 'a.hash^zob[z][z]^zob[q][q]^shift[z][m][h]^shift[z][m][t]')
    s=s.replace('    struct Pick{int score,index;uint64_t hash;};','    struct Pick{int64_t key;int index;uint32_t low;};')
    s=s.replace('keys.push_back({score,int(keys.size()),hash1});','keys.push_back({int64_t(score)*4294967296LL+int64_t(hash1>>32),int(keys.size()),uint32_t(hash1)});')
    s=s.replace('return a.score!=b.score?a.score<b.score:a.hash<b.hash;', 'return a.key!=b.key?a.key<b.key:a.low<b.low;')
    return s
def mini(s):
    s=s.replace('struct Pick{int score,index;uint64_t hash;};', 'using Pick=uint64_t;')
    s=s.replace('keys.push_back({score,int(keys.size()),hash1});', '''keys.push_back((uint64_t(uint32_t(score)^0x80000000u)<<32)|((hash1>>32)&0xffff0000ULL)|uint64_t(keys.size()));''')
    s=s.replace('auto cmp=[](const Pick& a,const Pick& b){return a.score!=b.score?a.score<b.score:a.hash<b.hash;};','''auto cmp=[&](Pick a,Pick b){
                    return (a>>16)!=(b>>16)?a<b:moves[a&65535].hash<moves[b&65535].hash;
                };''')
    s=s.replace('moves[k.index]','moves[k&65535]').replace('if(b==target)return out;', 'if(b==target||width>16384)return out;')
    return s
def fused(s):
    return fuse(slim(defer(compact(s))))
if __name__=='__main__':
    Path('fuse.cpp').write_text(hwm(limit(fused(base),64)))
    Path('mini.cpp').write_text(hwm(limit(mini(slim(defer(compact(base)))),64)))
