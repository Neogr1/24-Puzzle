from kernels import *
def defer(s):
    a=s.index('    __attribute__((always_inline)) inline int delta(')
    b=s.index('    struct Answer',a)
    delta=s[a:b]
    delta=delta.replace('Node& c,int rank,int m','int q,int m').replace('int z=a.z,q=c.z,t=a.b[q]', 'int z=a.z,t=a.b[q]').replace('        c.pos[t]=z;c.pos[h]=q;','')
    delta=delta.replace('c.c[p]=now;','').replace('c.d[p]=now;','')
    s=s[:a]+delta+'''    struct Move{uint64_t hash;int parent,md,score;uint8_t m,q;};
    vector<Move> moves;
    inline void materialize(Node& c,const Node& a,const Move& e,int side)const{
        int z=a.z,q=e.q,t=a.b[q],h=a.b[z];
        c=a;c.md=e.md;swap(c.b[z],c.b[q]);c.z=q;c.prev[side]=e.m;
        c.pos[t]=z;c.pos[h]=q;c.hash=e.hash;c.score=e.score;
        const auto& u=updates[z][e.m][t];
        #pragma GCC unroll 6
        for(int k=0;k<6;k++)c.c[u.forward[k]]+=u.diff[k];
        if(u.changed){
            #pragma GCC unroll 4
            for(int k=0;k<4;k++)c.d[u.inverse[k]]+=u.back[k];
        }
    }
'''+s[b:]
    s=s.replace('cur.resize(width*4);','if(int(cur.size())<width)cur.resize(width);').replace('if(int(next.size())<width*4)next.resize(width*4);','if(int(next.size())<width)next.resize(width);if(int(moves.size())<width*4)moves.resize(width*4);')
    a=s.index('                    while(slots[slot]!=-1&&next[')
    b=s.index('                    // Learned rejection',a)
    s=s[:a]+'''                    if(!md){
                        Board test=a.b;swap(test[z],test[q]);
                        if(test==target){
                            out.path=path(hist,{a.trace,uint8_t(m),uint8_t(side)});
                            if((startZ<0&&!replay(b,out.path))||int(out.path.size())!=depth+1)throw logic_error("replay");
                            return out;
                        }
                    }
                    while(slots[slot]!=-1){
                        const auto& x=moves[slots[slot]];
                        if(x.hash==hash1&&x.q==q){
                            Board test=a.b;swap(test[z],test[q]);
                            const auto& parent=cur[x.parent];Board other=parent.b;
                            swap(other[parent.z],other[q]);
                            if(test==other)break;
                        }
                        slot=(slot+1)&(size-1);
                    }
                    if(slots[slot]!=-1)continue;
                    int score=delta(a,q,m);
#ifdef VERIFY
                    Node c;materialize(c,a,{hash1,at,md,score,uint8_t(m),uint8_t(q)},side);
                    int mdCheck=0;for(int i=0;i<n;i++)if(i!=c.z)mdCheck+=dist[i][c.b[i]];
                    Node copy=c;if(c.md!=mdCheck||c.score!=initScore(copy,rank)||c.hash!=hash(c.b,c.z)||copy.c!=c.c||copy.d!=c.d)throw logic_error("delta");
#endif
'''+s[b:]
    s=s.replace('if(c.score-zero>gate)','if(score-zero>gate)').replace('slots[slot]=int(keys.size());keys.push_back({c.score,int(keys.size()),c.hash});','''moves[keys.size()]={hash1,at,md,score,uint8_t(m),uint8_t(q)};
                    slots[slot]=int(keys.size());keys.push_back({score,int(keys.size()),hash1});''')
    s=s.replace('order.clear();cur.swap(next);','order.clear();').replace('order.push_back(k.index);auto& a=cur[k.index];','''const auto& e=moves[k.index];
                auto& a=next[order.size()];materialize(a,cur[e.parent],e,side);
                order.push_back(int(order.size()));''')
    s=s.replace('a.trace=hist.size()-1;\n            }','a.trace=hist.size()-1;\n            }\n            cur.swap(next);')
    return s
if __name__=='__main__':Path('late.cpp').write_text(limit(defer(compact(base))))
