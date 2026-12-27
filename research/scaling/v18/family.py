import sys
sys.path.insert(0,'../v16')
from gen import base,save
s=base.replace('uint8_t z,prev[2];','uint8_t z,prev[2];').replace('int md=0;array<uint8_t,50>', 'int md=0;int ancestor=0;array<uint8_t,50>')
s=s.replace('int side=0; auto& visited', '''int freq[2048]{};
        int kind=mode/10%10;
        int span=kind==1?6:kind==2?12:kind==3?24:kind==4?48:0;
        int scale=(mode%10)*850;
        if((mode/100==1&&upper<500)||(mode/100==2&&upper>=500))scale=0;
        int side=0; auto& visited''')
s=s.replace('keys.clear();fill(slots.begin()', '''bool spread=scale&&depth>0;
            if(spread){
                if(span&&depth%span==1)for(int i=0;i<count;i++)cur[i].ancestor=i;
                fill_n(freq,span?width:49,0);
                for(int i=0;i<count;i++){
                    auto& a=cur[i];
                    ++freq[span?a.ancestor:a.z];
                }
            }
            keys.clear();fill(slots.begin()''')
s=s.replace('++out.expanded;', '''++out.expanded;
                int penalty=spread?scale*(int(bit_width(unsigned(freq[span?a.ancestor:a.z])))-1):0;''')
s=s.replace('int64_t(score)*4294967296LL','int64_t(score+penalty)*4294967296LL')
s=s.replace('int freq[2048]{};','int freq[2048];if(width>2048)throw logic_error("width");')
save(s,'family')
