from pathlib import Path
s=Path('div.cpp').read_text()
s=s.replace('int family=0,pen=0;', 'int family=0,pen=0;uint16_t lines[28]{};')
s=s.replace('void load(int idx,int modelId){','''int pattern[16384]{},type=0;
    int slot[49][2],shift[49][2],bits[49][50][2];
    int lane(int u,int v)const{
        int dir=(u>0)-(u<0)+1;
        if(type==1)return v?3:dir;
        if(type==2)return (u==0&&v)?3:dir;
        if(type==3)return u==0?(v?3:1):(v?1:dir);
        if(type==4)return (v>0)-(v<0)+1;
        return dir;
    }
    bool enabled()const{return type&&active==&ensemble[4];}
    int resetLines(Node& a)const{
        fill_n(a.lines,28,0);
        for(int i=0;i<n;i++)for(int k=0;k<2;k++){
            a.lines[slot[i][k]]|=bits[i][i==a.z?49:a.b[i]][k];
            a.lines[14+slot[i][k]]|=bits[i][i==a.b[a.z]?49:a.pos[i]][k];
        }
        int h=0;
        for(int j=0;j<2*w;j++)h+=pattern[a.lines[j]]+pattern[a.lines[14+j]];
        return h;
    }
    int modify(Node& c,int off,int i,int t) const {
        int change=0;
        for(int k=0;k<2;k++){
            auto& key=c.lines[off+slot[i][k]];
            int newKey=(key&~shift[i][k])|bits[i][t][k];
            change+=pattern[newKey]-pattern[key];key=newKey;
        }
        return change;
    }
    void load(int idx,int modelId){''')
s=s.replace('ifstream f(idx==4?', '''for(int i=0;i<n;i++){
            slot[i][0]=i/w;slot[i][1]=w+i%w;
            shift[i][0]=bits[i][49][0]=3<<(2*(i%w));
            shift[i][1]=bits[i][49][1]=3<<(2*(i/w));
            for(int t=0;t<n;t++){
                int x=t%w-i%w,y=t/w-i/w;
                bits[i][t][0]=lane(x,y)<<(2*(i%w));
                bits[i][t][1]=lane(y,x)<<(2*(i/w));
            }
        }
        ifstream f(type&&idx==4?"table"+to_string(type)+"_"+to_string(w)+".txt":idx==4?''')
s=s.replace('if(!f)throw', 'if(type&&idx==4)for(int i=0;i<1<<(2*w);i++)f>>pattern[i];\n        if(!f)throw')
s=s.replace('return (10-blend)*priority','if(enabled())v+=resetLines(a);\n        return (10-blend)*priority')
s=s.replace('return a.score+blend*v','''if(enabled()){
            v+=modify(c,0,z,t);v+=modify(c,0,q,49);v+=modify(c,14,t,z);
        }
        return a.score+blend*v''')
s=s.replace('p.option=stoi(argv[3]);','p.option=stoi(argv[3])%10;p.type=stoi(argv[3])/10;')
Path('lanes.cpp').write_text(s)
