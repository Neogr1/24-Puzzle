from pathlib import Path
s=Path('../v6/solver.cpp').read_text().replace('idx==4?"a"', 'idx==4?"../v6/a"')
s=s.replace('int w,n;','int w,n,option=0;')
s=s.replace('Answer solve(const Board& b,int arm', '''Board advance(Board a,const string& path,bool backward)const{
        int z=blank(a);
        for(int i=0;i<int(path.size());i++){
            char ch=path[backward?path.size()-1-i:i];
            int m=(find(MOVE,MOVE+4,ch)-MOVE)^int(backward);
            int q=adj[z][m];if(q<0)throw logic_error("stem");
            swap(a[z],a[q]);z=q;
        }
        return a;
    }
    Answer solve(const Board& b,int arm''')
s=s.replace('Answer ans;passes=0;', '''Answer ans;passes=0;
        mt19937 rng(73812);
        vector<string> pool;''')
s=s.replace('auto got=beam(b,width,first,0,up,variant,end,true);','''int scheme=option%10;
            int elite=option/10;
            bool repair=scheme&&j>=4&&up<1000&&(j%4!=0||scheme==4);
            int lhs=0,rhs=0;
            string head,tail;
            int z=-1;
            Board rel=b;
            if(repair){
                int cut=8+rng()%max(1,up*(scheme==1?30:scheme==2?50:scheme==3?70:60)/100);
                cut=min(cut,max(0,up-20));
                if(scheme==5||scheme==6||scheme==7||scheme==8){
                    lhs=rng()%(cut+1);rhs=cut-lhs;
                }else if(j%2)lhs=cut;else rhs=cut;
                head=ans.path.substr(0,lhs);tail=ans.path.substr(up-rhs);
                if((scheme==6||scheme==7)&&!pool.empty()){
                    const auto& alt=pool[rng()%pool.size()];
                    if(j%2)head=alt.substr(0,lhs);else tail=alt.substr(alt.size()-rhs);
                }
                Board a=advance(b,head,false),p=inv(advance(goal(),tail,true));
                z=blank(a);for(int i=0;i<n;i++)rel[i]=p[a[i]];
                up-=lhs+rhs;
                if(scheme==7||scheme==8){first=j%2?1000:0;}
                else if(scheme==9)first=lhs?1000:0;
                else first=lhs?0:1000;
                if(elite==1)first=(j%2?1:-1)*(1+rng()%max(1,up/2));
                if(elite==2)width=128+j*15;
                if(elite==3)active=&ensemble[3];
                if(elite==4)width=384+j*70;
            }
            auto got=beam(rel,width,first,0,up,variant,end,true,z);
            if(!got.path.empty()){
                got.path=head+got.path+tail;
                if(!replay(b,got.path))throw logic_error("crossover");
                pool.push_back(got.path);
            }''')
s=s.replace('int arg=stoi(argv[3]);','p.option=stoi(argv[3]);int arg=106;')
Path('splice.cpp').write_text(s)
