from pathlib import Path
s=Path('train.cpp').read_text().replace('ids[96]','ids[256]')
i=s.index('void readData')
j=s.index('void assess')
s=s[:i]+'''void readData(Puzzle& p,int src,int style){
    long long total[2]{},solved[2]{},win[2]{},tie[2]{},nodes[2]{},miss[2][2]{};
    for(int shard=0;shard<8;shard++){
        ifstream f("/tmp/border19-"+to_string(shard),ios::binary);
        assert(f);Row r[2];
        while(f.read((char*)r,sizeof r)){
            assert(r[0].id==r[1].id);
            int held=r[0].id>=352;total[held]++;
            for(int i:{0,1}){
                nodes[held]+=r[i].nodes[0];
                miss[held][i]+=r[i].len[0]==0;
            }
            if(!r[0].len[0]||!r[1].len[0])continue;
            solved[held]++;win[held]+=r[0].len[0]>r[1].len[0];
            tie[held]+=r[0].len[0]==r[1].len[0];
            State a{};a.src=0;a.id=r[0].id;
            p.active=&p.ensemble[r[0].model];
            Node b[2]{};
            for(int i:{0,1}){
                b[i].b=r[i].b;b[i].z=r[i].z;
                a.m[i].len=r[i].len[0];a.m[i].base=p.initScore(b[i],0);
            }
            assert(a.m[0].base<=a.m[1].base);
            for(int j=0;j<36;j++)for(int d:{0,1}){
                int k=d?b[0].d[j]:b[0].c[j],l=d?b[1].d[j]:b[1].c[j];
                if(k==l)continue;
                if(style!=5||hole[k])a.m[0].idx.push_back(canon[k]+1);
                if(style!=5||hole[l])a.m[1].idx.push_back(canon[l]+1);
            }
            (held?test:train).push_back(move(a));
        }
    }
    for(int i:{0,1})cout<<"held "<<i<<" total "<<total[i]<<" complete "<<solved[i]<<" outside wins "<<win[i]<<" ties "<<tie[i]<<" incomplete "<<miss[i][0]<<" "<<miss[i][1]<<" nodes "<<nodes[i]<<"\\n";
}
'''+s[j:]
s=s.replace('for(int j:{0,1})readData(p,j,style);','readData(p,0,style);').replace('for(int src:{0,1})','for(int src:{0})').replace('style==2?1.2:.65','style==7?1.1:.45').replace('style==4','style==8')
Path('edge.cpp').write_text(s)
