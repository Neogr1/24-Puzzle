from common import *
s=instrument(v9)
i=s.index('            if(flip)side')
s=s[:i]+'''            int mode=option%10;
            if(depth>0&&startZ>=0&&mode&&depth%(option/10==1?4:option/10==2?12:1)==0){
                int diff=0;
                for(int k=0;k<min((int)order.size(),6);k++){
                    auto& a=cur[order[k]];
                    auto merit=[&](const Board& board,int z,int way){
                        int down=0,count=0,same=0;
                        for(int m=0;m<4;m++){
                            int q=adj[z][m];if(q<0||m==(a.prev[way]^1))continue;
                            count++;int t=board[q];
                            down+=dist[z][t]<dist[q][t];same+=q==t;
                        }
                        if(mode==1)return down;
                        if(mode==2)return -down;
                        if(mode==3)return -count;
                        if(mode==4)return count;
                        if(mode==5)return -same;
                        if(mode==6)return same;
                        if(mode==7)return 2*down-same;
                        if(mode==8)return down?0:1;
                        return down?1:0;
                    };
                    diff+=merit(a.pos,a.b[a.z],side^1)-merit(a.b,a.z,side);
                }
                flip=diff>0;
            }
''' + s[i:]
s=s.replace('a.b=inv(a.b);a.z=z;a.score=initScore(a,rank);','swap(a.b,a.pos);swap(a.c,a.d);a.z=z;')
Path('dual.cpp').write_text(s)
