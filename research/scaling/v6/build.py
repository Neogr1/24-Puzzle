from pathlib import Path
s=Path('../v5/next.cpp').read_text()
s=s.replace('ifstream f((idx>=2?', '''ifstream f(idx==4?"a"+to_string(experiment%10)+"_"+to_string(w)+".txt":"../v5/"+(idx>=2?''')
s=s.replace('int code[MAX]', 'int experiment=0; int code[MAX]')
s=s.replace('if(argc!=3)','if(argc!=4)').replace('p.ensemble.resize(4);for(int i=0;i<4;i++)p.load(i);','p.experiment=stoi(argv[3]);p.ensemble.resize(5);for(int i=0;i<4+(p.experiment%10!=0);i++)p.load(i);')
s=s.replace('active=&ensemble[model];','''if(experiment%10)model=4;
            active=&ensemble[model];''')
Path('search.cpp').write_text(s)
