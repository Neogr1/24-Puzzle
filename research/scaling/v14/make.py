from pathlib import Path
s=Path('../v11/v11.cpp').read_text()
s=s.replace('struct Puzzle{','''struct Puzzle{
    int mode=0;
    vector<uint32_t> past;
    uint64_t queries=0,hits=0,roots=0,repeats=0;
    unordered_set<string> starts;
''').replace('p.option=stoi(argv[3]);','p.option=5;p.mode=stoi(argv[3]);')
s=s.replace('Answer ans;passes=0;', '''past.assign(1<<22,0);queries=hits=roots=repeats=0;starts.clear();
        Answer ans;passes=0;''')
s=s.replace('        Answer out;', '''        Answer out;
        if(mode==1){
            string key((const char*)b.data(),49);
            key+=char(startZ<0?blank(b):startZ);
            roots++;repeats+=!starts.insert(key).second;
        }''')
s=s.replace('                ++out.expanded;', '''                ++out.expanded;
                past[a.hash&(past.size()-1)]=uint32_t(a.hash>>32)|1;''')
s=s.replace('                    moves[keys.size()]={hash1', '''                    int bonus=0;
                    bool seen=past[hash1&(past.size()-1)]==(uint32_t(hash1>>32)|1);
                    if(mode==1){queries++;hits+=seen;}
                    if(seen){
                        static constexpr int bias[]={0,0,500,1500,3500,7000,12000,-1500};
                        bonus=bias[mode];
                    }
                    moves[keys.size()]={hash1''').replace('keys.push_back({score,','keys.push_back({score+bonus,')
s=s.replace('pre,path','pre,roots,repeats,queries,hits,path').replace('<<ans.path<<endl;',"<<p.roots<<','<<p.repeats<<','<<p.queries<<','<<p.hits<<','<<ans.path<<endl;")
Path('reuse.cpp').write_text(s)
