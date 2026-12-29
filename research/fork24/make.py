from pathlib import Path
r=Path('research/fork24')
q=Path('experiment/research/relay')
b=Path('experiment/research/relative_beam.cpp').read_text()
b=b[b.index('template<bool Cache=false,typename Ranking=std::nullptr_t> Answer run'):b.index('void audit(')]
b=b.replace('Answer run(', 'Answer forked(Fork& save,int mode,int penalty,int until,')
b=b.replace('    for(int depth=0;depth<upper-1', '''    int at=0;
    if(mode==31||mode==36)save.reset(start,upper,width,mode==36);
    else if(save.origin==start&&save.upper==upper&&save.width==width){
        int join=first<0?-first:(first==0?(period?period:24):0);
        for(int j=2;j>=0;--j)if(join>=8*(j+1)&&!save.layers[j].empty()){
            at=8*(j+1);side=1;
            layer=save.layers[j];
            history.assign(save.trace.begin(),save.trace.begin()+save.end[j]);break;
        }
    }
    for(int depth=at;depth<upper-1''')
b=b.replace('                slot[i]=next.size();', '''                if(mode==33&&depth<until&&!save.visited.empty()&&save.visited[save.index(r.hash,depth)])
                    r.score+=penalty;
                slot[i]=next.size();''')
b=b.replace('        layer.swap(next);','''        layer.swap(next);
        if(mode==31||mode==36){
            if(depth==7||depth==15||depth==23){
                int j=depth/8;
                save.layers[j]=layer;
                save.end[j]=history.size();
                save.trace.assign(history.begin(),history.end());
            }
            if(mode==36&&depth<64)
                for(auto& n:layer)save.visited[save.index(n.hash,depth)]=1;
        }''')
(q/'fork.hpp').write_text((r/'core.hpp').read_text()+'\nnamespace moving {\n'+b+'}\n')
s=(q/'driver.cpp').read_text()
s=s.replace('struct Trial {','#include "fork.hpp"\nstruct Trial {')
s=s.replace('    if(t.method>=20)','''    if(t.method>=31){
        if((t.method==31||t.method==36)&&(t.first!=0||t.period!=24))throw std::logic_error("prefix");
        return moving::forked<true>(cache,t.method,t.tail,t.cut,*atlas,b,t.width,t.first,t.period,upper,end,&learned_pass);
    }
    if(t.method==27)return search(&combined);
    if(t.method==28)return search(&edge_models[0]);
    if(t.method==29)return search(&challenger);
    if(t.method==30)return search(&edge_models[2]);
    if(t.method>=20)''')
s=s.replace('int a=(j+offset)%trials.size();','int a=j;')
s=s.replace('auto t0=Clock::now();','if(!j)cache.reset(x.b,0,0,false);auto t0=Clock::now();')
s=s.replace('#include "clocked.hpp"', '#include "live.hpp"')
s=s.replace('struct Row{int id,upper; Board b;};', 'struct Row{int id,upper; Board b; std::string ref;};')
s=s.replace('            rows.push_back(r);','            r.ref.clear();s>>r.ref;rows.push_back(r);')
probe=Path('research/recover24/scan.cpp').read_text()
probe=probe[probe.index('struct Pair'):probe.index('int main()')].replace('row.path','row.ref').replace('row.i','row.id')
s=s.replace('void screen(',probe+'\nvoid screen(')
s=s.replace('        auto ans=attempt(x.b,trials[a],x.upper,Clock::time_point::max());','''        auto t=trials[a];
        moving::Answer ans;
        int lost=-1,gap=0;
        if(t.method<0){
            if(!replay(x.b,x.ref)||int(x.ref.size())>=x.upper)throw std::logic_error("witness");
            Tracker watch{t.method==-1?learned_pass:edge_models[1],*atlas,x,nullptr,{x.b,uint8_t(blank(x.b))},0,int(x.ref.size())};
            ans=moving::run<true>(*atlas,x.b,t.width,t.first,t.period,x.upper,Clock::time_point::max(),&watch);
            lost=watch.loss;gap=watch.gap;
        }else ans=attempt(x.b,t,x.upper,Clock::time_point::max());''')
s=s.replace('arm,expanded,seconds,path','arm,expanded,seconds,lost,gap,path').replace("<<ans.moves<<","<<lost<<','<<gap<<','<<ans.moves<<")
(q/'fork.cpp').write_text(s)
s=(q/'clocked.hpp').read_text()
s=s.replace('auto start=Clock::now(),end=start+std::chrono::milliseconds(4900);','''auto start=Clock::now(),end=start+std::chrono::milliseconds(4900);
        cache.reset(c.b,0,0,false);
        bool lean=menu.front().method==-11;
        bool front=menu.front().method==-12;
        int began=0;''')
s=s.replace('for(auto p:opening)if(!step(p))break;','''for(auto p:opening){
            if(lean&&p.w==8192)p.w=4096;
            if(!step(p))break;
        }''')
s=s.replace('int prefix=four>=110?6:9;','int prefix=front?2:(four>=110?6:9);')
s=s.replace('            if(!room())break;', '''            if(t.method<0)continue;
            if(!room())break;
            began++;''')
s=s.replace('rss_kib,path,updates','rss_kib,path,began,updates').replace("<<path<<','<<updates","<<path<<','<<began<<','<<updates")
(q/'live.hpp').write_text(s)
