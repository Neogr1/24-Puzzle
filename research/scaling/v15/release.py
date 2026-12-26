from pathlib import Path
s=Path('momentum.cpp').read_text().replace('48-puzzle v11','48-puzzle v15').replace('int mode=0,decay=0;uint64_t left=0,total=0;', 'static constexpr int decay=7;')
s=s[:s.index('        decay=mode/')]+'''        constexpr int gain=2;
'''+s[s.index('        auto target=goal();'):]
s=s.replace('p.mode=stoi(argv[3]);','if(stoi(argv[3])!=32)return 2;')
s=s.replace('++out.expanded;', '''++out.expanded;
                const int historyOffset=(a.trend*decay)/8-a.score;''')
s=s.replace('gain*(a.trend*decay/8+score-a.score)/8','gain*(historyOffset+score)/8')
Path('v15.cpp').write_text(s)
