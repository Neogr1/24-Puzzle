import sys
sys.path.insert(0,'../v16')
from gen import base,save
s='#include <cmath>\n'+base
s=s.replace('for(auto& x:square)f>>x;','''for(auto& x:square)f>>x;
        if(mode&&idx>=5&&(! (mode/100)||idx==4+mode/100)){
            ifstream table("w"+to_string(mode/10%10)+".txt");
            for(auto& x:square){
                int delta;
                if(!(table>>delta))throw logic_error("invalid table");
                x+=lround(delta*(mode%10)*.25);
            }
        }''')
save(s,'value')
