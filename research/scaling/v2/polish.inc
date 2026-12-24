    void polish(const Board& b,Answer& ans,Clock::time_point end,int& passes)const{
        mt19937 rng(131);
        for(int step=0;step<500 && Clock::now()<end;step++){
            int len=ans.path.size();if(len<8)break;
            vector<Board> chain{b};
            vector<int> zs{blank(b)};
            for(char ch:ans.path){
                int z=zs.back(),q=adj[z][find(MOVE,MOVE+4,ch)-MOVE];
                Board t=chain.back();swap(t[z],t[q]);chain.push_back(t);zs.push_back(q);
            }
            int span=min(len,32+int(rng()%83)),best=-10000,lo=0;
            Board rel{};
            // Relabel a start slice by target positions at its other endpoint.
            for(int sample=0;sample<12;sample++){
                int i=rng()%(len-span+1);
                if(sample==0&&step%3==0)i=len-span;
                Board p=inv(chain[i+span]),r{};
                int md=0;
                for(int j=0;j<n;j++){
                    r[j]=p[chain[i][j]];
                    if(j!=zs[i])md+=dist[j][r[j]];
                }
                int slack=span-md+int(rng()%12);
                if(slack>best)best=slack,lo=i,rel=r;
            }
            if(rel==goal()){ans.path.erase(lo,span);continue;}
            int width=64<<(step%4);
            auto part=beam(rel,width,step%2?0:1000,0,span,step%3?0:1,end,true,zs[lo]);
            ++passes;ans.expanded+=part.expanded;
            if(!part.path.empty()){
                ans.path.replace(lo,span,part.path);
                if(!replay(b,ans.path))throw logic_error("window");
            }
        }
    }
