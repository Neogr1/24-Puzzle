import sys
sys.path.insert(0,'../v16')
from gen import base,save
s=base.replace('struct Puzzle{','struct Puzzle{int bonus[10000]{};')
s=s.replace('int arg=106;', '''if(p.mode){
        ifstream in("w8.txt");
        for(int& v:p.bonus)if(!(in>>v))throw logic_error("weights");
    }
    int arg=106;''')
s=s.replace('        int side=0; auto& visited', '''        int side=0; auto& visited''')
s=s.replace('                nth_element(keys.begin(),keys.begin()+width,keys.end(),cmp);keys.resize(width);','''                auto begin=keys.begin(),mid=begin+width;
                nth_element(begin,mid,keys.end(),cmp);
                int policy=mode/10,mag=mode%10;
                bool rerank=mag&&depth>=8&&(
                    (policy==1&&depth==12)||(policy==2&&depth<=23&&depth%6==2)||
                    (policy==3&&depth%12==8)||(policy==4&&depth<=23&&depth%3==2)||
                    (policy==5&&depth==16&&startZ>=0));
                if(rerank){
                    auto lo=mid-width/2,hi=mid+min(width/2,int(keys.size())-width);
                    nth_element(begin,lo,mid,cmp);
                    if(hi!=keys.end())nth_element(mid,hi,keys.end(),cmp);
                    for(auto it=lo;it!=hi;it++){
                        const auto& e=moves[it->index];
                        Node temp;materialize(temp,cur[e.parent],e,side);
                        int value=0;
                        for(int j=0;j<36;j++)value+=bonus[temp.c[j]]+bonus[temp.d[j]];
                        it->key+=int64_t(value*10*mag/4)*4294967296LL;
                    }
                    nth_element(lo,mid,hi,cmp);
                }
                keys.resize(width);''')
assert 'bool rerank' in s
save(s,'margin')
