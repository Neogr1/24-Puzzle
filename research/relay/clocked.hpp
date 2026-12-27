// Preserve the opening. Allow a run-time menu after the first compact bundle.
void timed(const std::vector<Row>& rows,int j,const Heuristic& h,const std::vector<Trial>& menu,std::ostream& out){
    out<<"id,lower,expanded,passes,seconds,rss_kib,path,updates\n";
    for(int k=j;k<int(rows.size());k+=8){
        const auto& c=rows[k];
        if(c.upper!=-1)throw std::logic_error("timed upper");
        auto start=Clock::now(),end=start+std::chrono::milliseconds(4900);
        int lower=std::max(h(c.b),reverse_corner::lower(c.b,h)),seed=0,four=0,passes=0;
        long long expanded=0;
        std::string path,updates;
        auto room=[&](){return path.empty()||(int(path.size())>lower&&seconds_left(end)>=.02);};
        auto take=[&](const moving::Answer& a,int tag){
            expanded+=a.expanded;passes++;
            if(!a.moves.empty()&&(path.empty()||a.moves.size()<path.size())){
                path=a.moves;
                updates+=std::to_string(tag)+"="+std::to_string(path.size())+" ";
            }
            if(path.empty())throw std::logic_error("empty seed");
            if(passes==1)seed=path.size();
            if(passes<=4)four=path.size();
        };
        const moving::TwoEnds neutral{*atlas,edge_models[1],0,0},both{*atlas,edge_models[0],4,4};
        auto step=[&](Pass p,int cutoff=181,int ratio=1){
            if(!room())return false;
            auto search=[&](const auto* score){
                return moving::run<true>(*atlas,c.b,p.w,p.f,p.p,path.empty()?181:int(path.size()),end,score);
            };
            moving::LocalWindow window{{{edge_models[p.m==13?0:(p.m==14||p.m==16)?2:1],p.m==12?3:p.m==14?2:1,p.m==16?10800:p.m==12||p.m==15?1400:3200},cutoff,ratio}};
            auto a=p.m==17?search(&learned_pass):p.m>=11?search(&window):p.m==9?search(&neutral):p.m==10?search(&both):p.m<3?search(&edge_models[p.m]):p.m<6?search(p.m==3?&combined:p.m==4?&challenger:&ranker):search(p.m==6?&second_score:p.m==7?&smooth1:&smooth3);
            take(a,p.m);
            return true;
        };
        for(auto p:opening)if(!step(p))break;
        int prefix=four>=110?6:9;
        for(int n=0;n<prefix;n++)if(!step(compact[n]))break;
        if(menu.empty())step({17,0,24,4096});
        int tag=100;
        for(auto t:menu){
            if(!room())break;
            take(attempt(c.b,t,int(path.size()),end),tag++);
        }
        const bool plateau=seed==four,long_path=four>=110,short_stall=plateau&&four<102;
        if(long_path){
            step({15,-5,0,2048});step({10,-3,0,2048});step({11,181,0,16384},40,8);step({12,-8,0,8192});
        }else if(short_stall){step({13,4,0,12288},40,32);step({11,181,0,16384},60,8);}
        for(int n=prefix;n<9;++n)step(compact[n]);
        if(plateau&&!short_stall&&!long_path)step({11,0,24,8192},56,8);
        if(!plateau&&four>=102&&!long_path)step({16,0,0,8192});
        step(compact[9]);step(compact[10]);step(compact[11]);step({9,-6,0,2048});
        for(int n=12;n<16;++n)if(!step(compact[n]))break;
        if(!replay(c.b,path)||int(path.size())<lower)throw std::logic_error("replay");
        double sec=-seconds_left(start);
        struct rusage u{};getrusage(RUSAGE_SELF,&u);
        out<<c.id<<','<<lower<<','<<expanded<<','<<passes<<','<<std::setprecision(9)<<sec<<','<<u.ru_maxrss<<','<<path<<','<<updates<<std::endl;
    }
}
