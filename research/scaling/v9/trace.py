exec(open('adapt.py').read().split("s=s.replace('            if(int(keys")[0])
s=s.replace("int startZ=-1){","int startZ=-1,string guide={}){")
s=s.replace('auto& cur=live;', '''// Reference energy for every remaining distance, in the actual search direction.
        int ref[1024]{};
        int mode=option%10;
        if(!guide.empty()&&guide.size()<1024){
            Node t=root;
            if(!first){int h=t.b[t.z];t.b=inv(t.b);t.z=h;t.score=initScore(t,0);}
            for(int j=0;j<=int(guide.size());j++){
                int l=guide.size()-j;ref[l]=t.score-zero;if(!l)break;
                char ch=guide[first?j:l-1];int m=(find(MOVE,MOVE+4,ch)-MOVE)^(!first);
                Node u=t;int q=adj[t.z][m];if(q<0)throw logic_error("guide");
                swap(u.b[t.z],u.b[q]);u.z=q;u.score=delta(t,u,0,m);t=u;
            }
            if(t.b!=target)throw logic_error("guide goal");
        }
        auto& cur=live;''')
s=s.replace('if(c.score-zero>bound+max(tol,16000-left*800))continue;', '''int gate=bound+max(tol,16000-left*800);
                        if(left>=12&&left<int(guide.size())){
                            int cap=ref[left],window=mode%3==1?15000:mode%3==2?30000:5000;
                            if(mode<=3)gate=min(gate,cap+window);
                            else if(mode<=6)gate=(gate+cap+window)/2;
                            else gate=cap+window;
                        }
                        if(c.score-zero>gate)continue;''')
s=s.replace('auto got=beam(rel,width,first,0,budget,variant,end,true,z);','''auto got=beam(rel,width,first,0,budget,variant,end,true,z,
                repair&&(option<10||round%3!=1)?ans.path.substr(lhs,up):string());''')
Path('trace.cpp').write_text(s)
