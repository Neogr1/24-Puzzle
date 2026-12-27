import sys
sys.path.insert(0,'../v16')
from gen import base,save
s=base.replace('mt19937 pick(183023);','''mt19937 pick(183023),sample(3321291);
        vector<string> bank;
        int radius=(mode%10)*2,policy=mode/10;
        auto stash=[&](const string& path){
            if(!mode||path.empty())return;
            if(find(bank.begin(),bank.end(),path)!=bank.end())return;
            bank.push_back(path);
            if(bank.size()>16)bank.erase(max_element(bank.begin(),bank.end(),[](auto& a,auto& b){return a.size()<b.size();}));
        };''')
s=s.replace('            int up=ans.path.empty()', '''            string mate;
            if(mode&&j>=4&&bank.size()>1){
                vector<int> ids;
                for(int i=0;i<int(bank.size());i++)if(bank[i]!=ans.path&&bank[i].size()<=champion.size()+radius)ids.push_back(i);
                if(!ids.empty()){
                    auto& other=bank[ids[sample()%ids.size()]];
                    if(policy==1&&j%4==0)ans.path=other;
                    if(policy==2&&j%3==1)mate=other;
                    if(policy==3&&j%4==0)mate=other;
                    if(policy==3&&j%4==2)ans.path=other;
                    if(policy==4&&stall>=5&&j%3==0)ans.path=other;
                    if(policy==5&&j%2==0)mate=other;
                }
            }
            int up=ans.path.empty()''')
s=s.replace('head=ans.path.substr(0,lhs);tail=ans.path.substr(up-rhs);','''head=ans.path.substr(0,lhs);tail=ans.path.substr(up-rhs);
                if(!mate.empty()&&int(mate.size())>=max(lhs,rhs)){
                    if(lhs&&(!rhs||j%2))head=mate.substr(0,lhs);
                    else tail=mate.substr(mate.size()-rhs);
                }''')
s=s.replace('ans.path=move(got.path);','ans.path=move(got.path);stash(ans.path);')
save(s,'pool')
