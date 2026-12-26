from pathlib import Path
s=Path('../v7/v7.cpp').read_text().replace('int plan=option;', 'int plan=13;')
s=s.replace('mt19937 rng(73812);','''mt19937 rng(73812),sample(412);
        vector<string> archive;''')
s=s.replace('int up=ans.path.empty()', 'int up=ans.path.empty()')
s=s.replace('string head,tail;', 'string head,tail;int mode=option%10;')
s=s.replace('head=ans.path.substr(0,lhs);tail=ans.path.substr(up-rhs);','''int best=INT32_MAX;
                int tries=mode==1?1:mode==2?3:mode==3?12:mode==4?6:mode==5?6:mode==6?4:mode==7?3:mode==8?1:1;
                auto normal=active;
                for(int it=0;it<tries;it++){
                    const string& route=(mode==4||mode==5||mode==8||it==0&&mode!=1)?ans.path:archive[sample()%archive.size()];
                    int k=(it&&mode>=4)?8+sample()%max(1,up*65/100):cut;
                    k=min(k,max(0,up-20));int take=j%2?k:0;
                    string x=route.substr(0,take),y=route.substr(route.size()-(k-take));
                    Board start=advance(b,x,false),goalPos=inv(advance(goal(),y,true)),tmp{};
                    int hole=blank(start),md=0;
                    for(int l=0;l<n;l++){
                        tmp[l]=goalPos[start[l]];if(l!=hole)md+=dist[l][tmp[l]];
                    }
                    Node a{tmp,uint8_t(hole)};
                    int score=initScore(a,variant)/100;
                    if(mode==5||mode==7)score=md*80;
                    score+=k*80;
                    if(mode==6)score+=sample()%300;
                    if(score<best){head=x;tail=y;lhs=take;rhs=k-take;best=score;}
                }''')
s=s.replace('if(!replay(b,got.path))throw logic_error("crossover");','''if(!replay(b,got.path))throw logic_error("crossover");
                archive.push_back(got.path);''')
s=s.replace('if(plan==6||plan==11)width', '''if(option>=10)neutral=true;
                if(plan==6||plan==11)width''')
s=s.replace('if(repair&&plan==7&&j%5==0)repair=false;', '''if((option%10==8||option%10==9)&&j%5==0)repair=false;''')
s=s.replace('p.option>17','p.option>19')
Path('pop.cpp').write_text(s)
