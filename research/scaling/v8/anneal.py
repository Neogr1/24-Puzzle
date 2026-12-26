from pathlib import Path
s=Path('../v7/v7.cpp').read_text()
s=s.replace('int plan=option;', 'int plan=13;')
s=s.replace('mt19937 rng(73812);','''mt19937 rng(73812),jump(218);
        string champion;
        int stall=0;
        vector<string> shelf;
        int walk=option%10;''')
s=s.replace('j<100;j++','j<240;j++').replace('option==16?120:option==17?520:340','option>=10?100:340')
s=s.replace('int up=ans.path.empty()?1000:int(ans.path.size());','''if(!champion.empty()&&(stall>=((walk==3||walk==4)?18:9))){
                ans.path=champion;
                if(walk==5&&!shelf.empty())ans.path=shelf[jump()%shelf.size()];
                stall=0;
            }
            int up=ans.path.empty()?1000:int(ans.path.size());''')
s=s.replace('auto got=beam(rel,width,first,0,up+neutral,variant,end,true,z);','''int budget=up+neutral;
            if(repair&&walk&&walk!=8&&j%((walk==2||walk==4)?2:4)==0){
                int extra=(walk==6?4:walk==7?6:2);
                budget=min(up+extra+1,int(champion.size())+extra+1-lhs-rhs);
            }
            auto got=beam(rel,width,first,0,budget,variant,end,true,z);''')
s=s.replace('if(!got.path.empty())ans.path=move(got.path);','''stall++;
            if(!got.path.empty()){
                ans.path=move(got.path);
                if(champion.empty()||champion.size()>ans.path.size()){
                    champion=ans.path;stall=0;shelf.clear();
                }
                if(champion.size()==ans.path.size()){
                    if(walk==5)shelf.push_back(ans.path);
                    if(jump()%2)champion=ans.path;
                }
            }''')
s=s.replace('if(!ans.path.empty()&&int(ans.path.size())>lb)polish','ans.path=champion;\n        if(!ans.path.empty()&&int(ans.path.size())>lb)polish')
s=s.replace('p.option>17','p.option>18')
Path('anneal.cpp').write_text(s)
