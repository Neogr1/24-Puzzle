from gen import *
s=base.replace('struct Puzzle{','struct Puzzle{string old;int direction=0;')
s=s.replace('            auto got=beam(rel,','''            old.clear();
            if(repair&&mode&&j>=4){
                old=ans.path.substr(lhs,up);
                if(mode/10==1||(mode/10==2&&j%3==1))first=first?0:1000;
                direction=first==0;
                if(direction){
                    reverse(old.begin(),old.end());
                    for(char& c:old)c=MOVE[(find(MOVE,MOVE+4,c)-MOVE)^1];
                }
            }
            auto got=beam(rel,''')
s=s.replace('        auto target=goal();','''        auto target=goal();
        Board ref=b;int rz=startZ;
        int variant=startZ<0?0:mode%10;
        if(direction&&variant){ref=inv(ref);rz=b[rz];}
        uint64_t reference=0;''')
s=s.replace('            if(flip)side^=1;', '''            if(flip)side^=1;
            if(variant&&depth<int(old.size())){
                auto m=find(MOVE,MOVE+4,old[depth])-MOVE;
                int q=adj[rz][m];if(q<0)throw logic_error("reference");
                swap(ref[rz],ref[q]);rz=q;
                reference=hash(ref,rz);
            }''')
s=s.replace('                    int slot=hash1', '''                    bool same=variant&&depth<int(old.size())&&hash1==reference;
                    if(same&&(variant==1||(variant==2&&depth<3)||(variant==3&&depth>=8)||(variant==4&&depth>=24)||(variant==5&&depth>=48)))continue;
                    int slot=hash1''')
s=s.replace('int64_t(score)*4294967296LL','int64_t(score+(same&&variant>=6?(variant==6?7000:variant==7?20000:-9000):0))*4294967296LL')
s=s.replace('        ans.path=champion;step[4]', '        old.clear();ans.path=champion;step[4]')
save(s,'branch')
