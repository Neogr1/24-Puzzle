from gen import *
s=base.replace('    Answer solve(', '#include "features.h"\n#include "rank.h"\n    Answer solve(')
s=s.replace('        mt19937 pick(183023);','        mt19937 pool(79916);mt19937 pick(183023);')
s=s.replace('            auto got=beam(rel,','''            if(mode&&repair&&up>=20){
                int policy=mode%10, trials=mode/10%10;
                bool both=mode/100%10;
                if(mode/1000==1&&j%2==0)trials=1;
                if(mode/1000==2&&j%3==0)trials=1;
                if(mode/1000==3&&j<24)trials=1;
                if(mode/1000==4&&j>=24)trials=1;
                if(mode/1000==5&&j%3!=0)trials=1;
                if(trials>1){
                    int L=ans.path.size(),extra=budget-up;
                    double best=-1e30;
                    for(int r=0;r<trials;r++){
                        int x=lhs,y=rhs;
                        if(r){
                            int cut=min(L-20,8+int(pool()%max(1,L*60/100)));
                            if(cut<0)continue;
                            int spare=L-cut-30;
                            int other=spare<=0||(!both&&round%3==0)?0:min(spare,int(pool()%80));
                            x=j%2?cut:other;y=j%2?other:cut;
                        }
                        int span=L-x-y;
                        if(span<20)continue;
                        string h=ans.path.substr(0,x),t=ans.path.substr(L-y);
                        Board st=advance(b,h,false),tar=inv(advance(goal(),t,true)),p{};
                        int hole=blank(st);
                        for(int i=0;i<n;i++)p[i]=tar[st[i]];
                        auto feat=features(p,hole,span,L,width,extra,first==0,model,x,y,j,ans.path);
                        double key=quality(feat,policy);
                        if(key>best){
                            best=key;
                            rel=p;z=hole;head=h;tail=t;budget=span+extra;
                        }
                    }
                }
            }
            auto got=beam(rel,''')
save(s,'rank')
