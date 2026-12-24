from pathlib import Path
s=Path('splice.cpp').read_text()
s=s.replace('int w,n,option=0;', '''int w,n,option=0;
    struct Pick{int score,index;uint64_t hash;};
    vector<Node> live,queue;
    vector<Link> history;
    vector<Pick> keys;
    vector<uint64_t> memo=vector<uint64_t>(1<<17,0);
    vector<int> slotsTmp;
    uint64_t generation=0;''')
s=s.replace('int startZ=-1) const{','int startZ=-1){')
s=s.replace('vector<Node> cur{root},next;next.reserve(width*4);cur.reserve(width*4);\n        vector<Link> hist;', '''auto& cur=live;auto& next=queue;
        cur.clear();cur.reserve(width);cur.push_back(root);
        if(int(next.size())<width*4)next.resize(width*4);
        auto& hist=history;hist.clear();keys.reserve(width*4);''')
s=s.replace('vector<int> slots(size);','slotsTmp.resize(size);auto& slots=slotsTmp;')
s=s.replace('vector<uint64_t> visited(1<<18,0);', '''auto& visited=memo;
        generation+=0x9e3779b97f4a7c15ULL;''')
s=s.replace('next.clear();fill(slots.begin()', 'keys.clear();fill(slots.begin()')
s=s.replace('auto key=a.hash^(side?mask:0)','auto key=(a.hash^generation)^(side?mask:0)').replace('auto key=c.hash^(side?mask:0)','auto key=(c.hash^generation)^(side?mask:0)')
s=s.replace('Node c=a;c.md=md;swap(c.b[c.z],c.b[q]);c.z=q;c.prev[side]=m;', '''int z=a.z,t=a.b[q],h=a.b[z];
                    uint64_t hash1=a.hash^zob[z][z]^zob[q][q]^zob[z][h]^zob[q][t]^zob[z][t]^zob[q][h];
                    auto key=(hash1^generation)^(side?mask:0);
                    if(tabu&&visited[key&(visited.size()-1)]==key)continue;
                    int slot=hash1&(size-1);
                    while(slots[slot]!=-1&&next[slots[slot]].hash!=hash1)slot=(slot+1)&(size-1);
                    Node& c=next[keys.size()];c=a;c.md=md;swap(c.b[c.z],c.b[q]);c.z=q;c.prev[side]=m;
                    c.hash=hash1;''')
i=s.index('                    int z=a.z,t=a.b[q],h=a.b[z];',s.index('if(c.b==target)'))
j=s.index('                    c.score=delta',i)
s=s[:i]+'''                    while(slots[slot]!=-1&&(next[slots[slot]].b!=c.b||next[slots[slot]].z!=c.z))slot=(slot+1)&(size-1);
                    if(slots[slot]!=-1)continue;
'''+s[j:]
s=s.replace('slots[slot]=int(next.size());next.push_back(c);','slots[slot]=int(keys.size());keys.push_back({c.score,int(keys.size()),c.hash});')
i=s.index('            if(int(next.size())>width)')
j=s.index('            cur.swap(next);',i)+len('            cur.swap(next);')
s=s[:i]+'''            if(int(keys.size())>width){
                auto cmp=[](const Pick& a,const Pick& b){return a.score!=b.score?a.score<b.score:a.hash<b.hash;};
                nth_element(keys.begin(),keys.begin()+width,keys.end(),cmp);keys.resize(width);
            }
            if(hist.size()+keys.size()>16000000)return out;
            cur.clear();
            for(auto k:keys){
                cur.push_back(next[k.index]);auto& a=cur.back();
                hist.push_back({a.trace,a.prev[side],uint8_t(side)});a.trace=hist.size()-1;
            }'''+s[j:]
s=s.replace('p.mode=1;', 'p.mode=1;fill(p.memo.begin(),p.memo.end(),0);p.generation=0;')
Path('fast.cpp').write_text(s)
