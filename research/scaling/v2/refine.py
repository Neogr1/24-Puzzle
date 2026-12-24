from pathlib import Path
s=Path('radial.cpp').read_text().replace('int first,int period,int upper,int rank,Clock::time_point end,bool tabu=false','int first,int period,int upper,int rank,Clock::time_point end,bool tabu=false,int startZ=-1')
s=s.replace('Node root{b,uint8_t(blank(b))','Node root{b,uint8_t(startZ<0?blank(b):startZ)').replace('if(!replay(b,out.path)||','if((startZ<0&&!replay(b,out.path))||')
a=s.index('        int base=');b=s.index('    struct Answer',a)
s=s[:a]+'''        int base=100*md+180*lc;
        int co=0;
        for(int i=0;i<n;i++)if(i!=z){
            if(i%w!=w-1&&i+1!=z)co+=dist[b[i]][b[i+1]]-1;
            if(i+w<n&&i+w!=z)co+=dist[b[i]][b[i+w]]-1;
        }
        switch(variant){
          case 0:return base+3*co;
          case 1:return base+4*co-35*active;
          case 2:return base+4*co-60*active;
          case 3:return base+3*co-6*radial;
          case 4:return base+3*co+60*near-30*active;
          default:return base+6*co-20*active;
        }
    }
    void shorten(const Board& b,Answer& ans,Clock::time_point end,int& passes)const;
'''.replace('    void shorten(const Board& b,Answer& ans,Clock::time_point end,int& passes)const;','')+s[b:]
s=s.replace('int variant=arm;', 'int variant=arm;').replace('j%2?0:1000,0,up','j%2?0:1000,0,up')
Path('trial.cpp').write_text(s)
