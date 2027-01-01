        for(auto& n:layer){
            if(ans.expanded>=meter.left||((ans.expanded&255)==0&&Clock::now()>=deadline))return ans;
            if(flip)n.flip();
            const int z=n.z;
            if(!depth||flip)Eval(atlas,n.b,z).save(n.groups);
            auto sum=[&](int side){
                const auto& a=n.groups.v[side];
                return a[0]+a[1]+a[2]+a[3];
            };
            const int s0=sum(0),s1=sum(1);
            if(depth+std::max(s0,s1)>=upper)continue;
            ++ans.expanded;
            const auto* l=atlas.layouts[n.b[z]];
            for(int m=0;m<4;m++){
                int q=neighbor(z,m);
                if(q<0||m==(n.prev[side]^1))continue;
                int t=n.b[q];
                if(n.groups.m==1&&t==z){
                    Board temp=n.b;
                    std::swap(temp[z],temp[q]);
                    if(temp==target){
                        ans.moves=path(history,{n.trace,uint8_t(side),uint8_t(m)});
                        if(!replay(start,ans.moves)||int(ans.moves.size())!=depth+1)throw std::logic_error("replay");
                        return ans;
                    }
                }
                // Evaluate the bound before packing, hashing or copying a rejected board.
                int g0=l[0].group[t],g1=l[1].group[t];
                auto id=[&](int j,int g){
                    auto& map=l[j].map[g];
                    return n.groups.id[j][g]+(uint32_t(map[z]-map[q])<<l[j].shift[t]);
                };
                auto i0=id(0,g0);
                int v0=meter.get(l[0].table[g0],i0,l[0].map[g0][q]);
                int a=s0+v0-n.groups.v[0][g0];
                if(depth+1+a>=upper)continue;
                auto i1=id(1,g1);
                int v1=meter.get(l[1].table[g1],i1,l[1].map[g1][q]);
                int b=s1+v1-n.groups.v[1][g1];
                if(depth+1+b>=upper)continue;
                Board board=n.b;
                std::swap(board[z],board[q]);
                const uint64_t hash=Hash{}(packed(board))^(q*0x9e3779b97f4a7c15ULL);
                int i=hash&(size-1);
                while(slot[i]!=-1&&(q!=next[slot[i]].z||board!=next[slot[i]].b))i=(i+1)&(size-1);
                if(slot[i]!=-1)continue;
                slot[i]=next.size();
                auto& r=next.emplace_back(n);
                r.b=board;r.hash=hash;r.z=q;r.prev[side]=m;
                r.groups.id[0][g0]=i0;r.groups.v[0][g0]=v0;
                r.groups.id[1][g1]=i1;r.groups.v[1][g1]=v1;
                r.groups.m+=md(t,z)-md(t,q);
                // The numeric rank is consumed only by overfull layers.
                r.score=(a<<16)|b;
                if(meter.strategy&8)r.score=(*ranker)(r.b,r.z,a,b);
            }
        }
        int keep=width;
        if constexpr(requires{ranker->limit(depth,width);})keep=ranker->limit(depth,width);
        if(int(next.size())>keep){
            if(!(meter.strategy&8))for(auto& r:next)r.score=(*ranker)(r.b,r.z,r.score>>16,r.score&65535);
            meter.ranked+=next.size();
            if constexpr(requires{ranker->diversify(next,history,depth,width);})
                ranker->diversify(next,history,depth,width);
            if(meter.strategy&4){
                picks.clear();
                for(unsigned k=0;k<next.size();k++)picks.push_back({next[k].score,k,next[k].hash});
                std::nth_element(picks.begin(),picks.begin()+keep,picks.end(),[](const Pick& a,const Pick& b){
                    return a.score!=b.score?a.score<b.score:a.hash<b.hash;
                });
                layer.clear();
                for(int k=0;k<keep;++k)layer.push_back(next[picks[k].index]);
                next.swap(layer);
            }else{
                std::nth_element(next.begin(),next.begin()+keep,next.end(),[](const Node& a,const Node& b){
                    return a.score!=b.score?a.score<b.score:a.hash<b.hash;
                });
                next.resize(keep);
            }
        }else if(meter.strategy&8)meter.ranked+=next.size();
        else meter.delayed+=next.size();
