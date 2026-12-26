from pathlib import Path
s=Path('../v11/v11.cpp').read_text().replace('struct Puzzle{','''struct Puzzle{
    int mode=0;uint64_t left=0,total=0;
''').replace('p.option=stoi(argv[3]);','p.option=5;p.mode=stoi(argv[3]);')
s=s.replace('        const uint64_t mask=', '''        int lastFlip=0;
        const uint64_t mask=''')
s=s.replace('            if(flip)side^=1;', '''            if(startZ>=0&&mode&&depth>0){
                const int stride=mode%10==1?4:mode%10==2?10:mode%10==3?20:40;
                if(depth%stride==0){
                    int gap=0,limit=min(24,int(order.size()));
                    for(int r=0;r<limit;r++){
                        const auto& a=cur[order[r]];
                        auto inspect=[&](const Board& b,int z,int prev){
                            int value=0;
                            for(int m=0;m<4;m++){
                                int q=adj[z][m];if(q<0||m==(prev^1))continue;
                                if(updates[z][m][b[q]].man<0)value++;
                            }
                            return value;
                        };
                        gap+=inspect(a.b,a.z,a.prev[side])-inspect(a.pos,a.b[a.z],a.prev[side^1]);
                    }
                    int policy=mode/10;
                    flip=policy==0?gap<0:policy==1?gap>0:policy==2?gap<-limit/2:policy==3?gap>limit/2:true;
                    if(flip)lastFlip=depth;
                }
            }
            if(flip)side^=1;''')
def save(s,name):
    Path(name+'.cpp').write_text(s)
    s=s.replace('Answer ans;passes=0;', 'total=left=uint64_t(seconds*1000000);Answer ans;passes=0;')
    s=s.replace('if((out.expanded&63)==0&&Clock::now()>=end)return out;', 'if(!left)return out;--left;')
    s=s.replace('Clock::now()<end','left>0').replace('Clock::now()>=end-chrono::milliseconds(int(seconds*(100)))','left<=total/10').replace('Clock::now()>=end','!left')
    Path('fixed'+name+'.cpp').write_text(s)
save(s,'switch')
