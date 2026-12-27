import sys
sys.path.insert(0,'../v16')
from gen import base,save
s='#include <cmath>\n'+base
def edit(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
edit('array<int16_t,37>','array<int32_t,37>')
edit('int16_t square[10000]','int16_t square[456976]')
edit('int16_t diff[6]','int32_t diff[6]')
edit('code[i][t]=4+clamp(t%w-i%w,-1,1)+3*clamp(t/w-i/w,-1,1);','code[i][t]=unit[i][t];')
edit('d==1?10:d==7?100:d==8?1000','d==1?26:d==7?676:d==8?17576')
edit('code[z][t]-9','code[z][t]-25')
edit('9-code[q][t]','25-code[q][t]')
edit('i==z?9:code','i==z?25:code')
edit('10*c[i+1]+100*c[i+w]+1000*c[i+w+1]','26*c[i+1]+676*c[i+w]+17576*c[i+w+1]')
edit('for(auto& x:square)f>>x;','''int coarse[10000];for(auto& x:coarse)f>>x;
        vector<int16_t> correction(456976);
        if(mode&&idx>=5&&(! (mode/100)||idx==4+mode/100)){
            ifstream file("p"+to_string(mode/10%10)+".bin",ios::binary);
            if(!file.read((char*)correction.data(),913952))throw runtime_error("weights");
        }
        for(int i=0;i<456976;i++){
            int key=0;
            for(int j=0,p=1,v=i;j<4;j++,p*=10,v/=26){
                int t=v%26;
                key+=p*(t==25?9:4+clamp(t%5-2,-1,1)+3*clamp(t/5-2,-1,1));
            }
            square[i]=coarse[key]+lround(correction[i]*(mode%10)*.25);
        }''')
save(s,'rich')
