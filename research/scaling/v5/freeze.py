from pathlib import Path
s=Path('ensemble.cpp').read_text()
a=s.index('            static const int series[]');b=s.index('            auto got=beam',a)
s=s[:a]+'''            active=&ensemble[0];
'''+s[b:]
s=s.replace('active=&ensemble[policy<4?policy:policy==4?step%4:1];','active=&ensemble[policy];')
s=s.replace('p.ensemble.resize(4);for(int i=0;i<4;i++)','p.ensemble.resize(2);for(int i=0;i<2;i++)').replace('p.policy=arm;', 'p.policy=arm;').replace('arm>=9','arm>=2')
s=s.replace('int(seconds*(plan==4?170:plan==5?700:340))','int(seconds*340)')
a=s.index('            if(plan!=0)');b=s.index('            active=&ensemble[0]',a)
s=s[:a]+'''            static constexpr int strengths2[]={10,10,8,8,10,10,9,9,10,10,7,7};
            blend=strengths2[j%12];
            width=j<2?160:256+j*35;
'''+s[b:]
s=s.replace('int plan=0; ','').replace('p.plan=1;','')
Path('solver.cpp').write_text(s)
