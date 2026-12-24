from pathlib import Path
s=Path('fit.cpp').read_text()
s=s.replace('mt19937 rng(427+w);Train model;', '''int seed=stoi(argv[3]);
 mt19937 rng(427+w+seed*1009);Train model;
 double totals[M]{};int count=0;''')
s=s.replace('model.step(-.75*k,logit,.23);','''model.step(-.75*k,logit,.23);
    if(rep>=250000 && rep%2000==1999){
        for(int i=0;i<M;i++)totals[i]+=model.vals[i];
        count++;
    }''').replace('model.save("a"+to_string(arm)','''for(int i=0;i<M;i++)model.vals[i]=totals[i]/count;
 model.save("mean"+to_string(arm)+"s"+to_string(seed)''')
Path('average.cpp').write_text(s)
