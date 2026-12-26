from pathlib import Path
s=Path('extra.h').read_text().replace('const uint8_t* data;', 'const uint8_t* data;size_t bytes;')
s=s.replace('return data[k];','''int v=((data[k>>2]>>(2*(k&3)))&3)*2;
            if(v!=6)return v;
            size_t lo=0,hi=(bytes-70618813)/4;
            while(lo<hi){
                size_t mid=(lo+hi)/2;uint32_t x;
                __builtin_memcpy(&x,data+70618813+4*mid,4);
                if(x==uint32_t(k))return 8;
                if(x<uint32_t(k))lo=mid+1;else hi=mid;
            }
            return 6;''').replace('.bin','.packed').replace('st.st_size!=282475249','st.st_size<70618813||(st.st_size-70618813)%4').replace('a.data=(uint8_t*)data;', 'a.data=(uint8_t*)data;a.bytes=st.st_size;')
Path('compact.h').write_text(s)
Path('compact.cpp').write_text(Path('solver.cpp').read_text().replace('"extra.h"','"compact.h"'))
