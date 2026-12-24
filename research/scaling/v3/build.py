from pathlib import Path
s=Path('../v2/window.cpp').read_text()
s=s.replace('int hole=b[z],radial','int diag=0,sq=0,edge=0; int hole=b[z],radial').replace('            md+=d;', '''            md+=d;
            diag+=i/w!=t/w && i%w!=t%w;
            sq+=d*d;
            edge+=(i/w==0||i/w==w-1)+(i%w==0||i%w==w-1);''')
s=s.replace('switch(variant){','''switch(variant){
          case 6:return base+4*co-45*active-45*diag;
          case 7:return base+4*co-55*active-65*diag+5*sq;
          case 8:return base+3*co-35*active-35*diag+10*sq+25*edge;
          case 9:return base+4*co-70*active+8*sq;
          case 10:return base+2*co-60*active-55*diag+35*edge;
          case 11:return base+3*co-40*active-60*diag+5*sq+20*edge;''')
s=s.replace('int variant=j%4<2?2:1;', '''int variant=arm==0||arm>=12?(j%4<2?2:1):arm+5;
            int period=arm==12?16:arm==13?32:0;''').replace('j%2?0:1000,0,up','period?0:(j%2?0:1000),period,up').replace('&&arm==1)polish',')polish').replace('arm>1','arm>13')
Path('probe.cpp').write_text(s)
