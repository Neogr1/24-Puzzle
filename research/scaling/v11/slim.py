from late import *
def slim(s):
    s=s.replace('    vector<Link> history;', '''    // Store the distance to the previous link in 13 bits. A zero field is
    // reserved for the root. Overflow on unusually wide beams uses a side list.
    struct Trail{
        vector<uint16_t> links;
        vector<pair<uint32_t,uint32_t>> far;
        auto size()const{return links.size();}
        void clear(){links.clear();far.clear();}
        void push_back(Link a){
            uint32_t p=0;
            if(a.parent!=UINT32_MAX){
                p=uint32_t(links.size())-a.parent;
                if(p>=8191){far.emplace_back(uint32_t(links.size()),a.parent);p=8191;}
            }
            links.push_back((p<<3)|(a.side<<2)|a.move);
        }
        Link operator[](uint32_t i)const{
            auto c=links[i];uint32_t p=c>>3;
            uint32_t parent=p?i-p:UINT32_MAX;
            if(p==8191){
                auto it=lower_bound(far.begin(),far.end(),make_pair(i,0u));
                if(it==far.end()||it->first!=i)throw logic_error("bad trail");
                parent=it->second;
            }
            return {parent,uint8_t(c&3),uint8_t((c>>2)&1)};
        }
    };
    Trail history;''').replace('const vector<Link>& hist','const Trail& hist')
    s=s.replace('int square[10000],single', 'int16_t square[10000],single')
    i=s.index('            if(m==4)continue;')
    j=s.index('        if(idx==3)for(int z=',i)
    s=s[:i]+'''        }
        auto key=[](int a,int b,int c,int e){return (((a+2)*5+b+2)*5+c+2)*5+e+2;};
        for(int m=0;m<4;m++)for(int t=0;t<25;t++)for(int u=0;u<25;u++){
            int x=t%5-2,y=t/5-2,dx=u%5-2,dy=u/5-2,d=m%2?1:-1;
            int a=d*(m<2?y:x),b=-d*(m<2?dy:dx),p=m<2?x:y,q=m<2?dx:dy;
            pairCost[m][t][u]=pair[min({key(a,p,b,q),key(a,-p,b,-q),key(b,q,a,p),key(b,-q,a,-p)})];
        }
'''+s[j:]
    return s
def hwm(s):
    return s.replace("<<u.ru_maxrss<<",'''<<([]{ifstream f("/proc/self/status");string k;long size;while(f>>k){if(k=="VmHWM:"){f>>size;return size;}getline(f,k);}return -1L;})()<<''')
if __name__=='__main__':
    for k,x in [('orig',base),('slim',slim(compact(base))),('skip',slim(defer(compact(base))))]:
        Path(k+'.cpp').write_text(hwm(limit(x,64)))
