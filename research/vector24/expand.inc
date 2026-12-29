        // Keep issue and commit in identical order. A layer is never sorted before draining.
        Job queue[64];
        int head=0,tail=0;
        auto commit=[&](const Job& j){
            int v0=j.req[0].get(),v1=j.req[1].get();
            int a=j.req[0].partial+v0,b=j.req[1].partial+v1;
            if(depth+1+std::max(a,b)>=upper)return;
            const Node& n=*j.n;
            auto q=j.q,z=n.z;
            Board board=n.b;
            std::swap(board[z],board[q]);
            auto hash=Hash{}(packed(board))^(q*0x9e3779b97f4a7c15ULL);
            int i=hash&(size-1);
            while(slot[i]!=-1){
                auto& prev=next[slot[i]];
                if(prev.z==q&&prev.b==board)return;
                i=(i+1)&(size-1);
            }
            slot[i]=next.size();
            Node& r=next.emplace_back(n);
            r.b=board;r.hash=hash;r.z=q;r.prev[side]=j.m;
            r.groups.id[0][j.req[0].g]=j.req[0].id;
            r.groups.id[1][j.req[1].g]=j.req[1].id;
            r.groups.v[0][j.req[0].g]=v0;
            r.groups.v[1][j.req[1].g]=v1;
            r.groups.m+=md(j.tile,z)-md(j.tile,q);
            r.score=(*ranker)(r.b,q,a,b);
        };
        for(auto& n:layer){
            if((ans.expanded&255)==0&&Clock::now()>=deadline)return ans;
            if(flip)n.flip();
            int z=n.z;
            if(!depth||flip)Eval(atlas,n.b,z).save(n.groups);
            auto sum=[&](int j){
                const auto& x=n.groups.v[j];
                return x[0]+x[1]+x[2]+x[3];
            };
            int a=sum(0),b=sum(1);
            if(depth+std::max(a,b)>=upper)continue;
            ++ans.expanded;
            auto l=atlas.layouts[n.b[z]];
            for(int m=0;m<4;m++){
                int q=neighbor(z,m);
                if(q<0||m==(n.prev[side]^1))continue;
                int tile=n.b[q];
                if(n.groups.m==1&&tile==z){
                    Board test=n.b;std::swap(test[z],test[q]);
                    if(test==target){
                        ans.moves=path(history,{n.trace,uint8_t(side),uint8_t(m)});
                        if(!replay(start,ans.moves)||int(ans.moves.size())!=depth+1)throw std::logic_error("bad witness");
                        return ans;
                    }
                }
                Job& j=queue[tail++&63];
                j.n=&n;j.m=m;j.q=q;j.tile=tile;
                j.req[0].issue(l[0],n.groups,0,tile,q,z,a);
                j.req[1].issue(l[1],n.groups,1,tile,q,z,b);
                if(tail-head>=lag)commit(queue[head++&63]);
            }
        }
        while(head<tail)commit(queue[head++&63]);
