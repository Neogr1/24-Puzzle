    struct Five {
        uint64_t mask=0;
        int t[5],map[49];
        const uint8_t* data;size_t bytes;
        int gap(const Board& pos)const{
            int k=0;
            for(int i=4;i>=0;--i)k=k*49+map[pos[t[i]]];
            int v=((data[k>>2]>>(2*(k&3)))&3)*2;
            if(v!=6)return v;
            size_t lo=0,hi=(bytes-70618813)/4;
            while(lo<hi){
                size_t mid=(lo+hi)/2;uint32_t x;
                __builtin_memcpy(&x,data+70618813+4*mid,4);
                if(x==uint32_t(k))return 8;
                if(x<uint32_t(k))lo=mid+1;else hi=mid;
            }
            return 6;
        }
    };
    vector<Five> extra;
    int strategy=0;
    void setup(int id){
        strategy=id%10;
        pdb.load(550+strategy);
        if(strategy==1)return;
        int shapes[][5]={{0,1,2,3,4},{0,1,2,7,8},{1,2,3,4,5}};
        for(int i=0;i<3;i++){
            int fd=open(("pdb/"+to_string(i)+".packed").c_str(),O_RDONLY);
            struct stat st{};
            if(fd<0||fstat(fd,&st)||st.st_size<70618813||(st.st_size-70618813)%4)throw logic_error("size");
            void* data=mmap(nullptr,st.st_size,PROT_READ,MAP_PRIVATE|MAP_POPULATE,fd,0);
            close(fd);if(data==MAP_FAILED)throw logic_error("mapping");
            for(int r=0;r<8;r++){
                Five a{};a.data=(uint8_t*)data;a.bytes=st.st_size;
                for(int j=0;j<49;j++)a.map[Patterns::transform(j,r)]=j;
                for(int j=0;j<5;j++){
                    a.t[j]=Patterns::transform(shapes[i][j],r);
                    a.mask|=1ULL<<a.t[j];
                }
                if(none_of(extra.begin(),extra.end(),[&](auto& b){return b.mask==a.mask;}))extra.push_back(a);
            }
        }
        assert(extra.size()==20);
    }
    int combined(const Board& pos,int hole,int& four,int& five)const{
        uint64_t masks[16][112];int count[16]={},split[16];int high=0;
        auto add=[&](int cost,uint64_t mask){
            if(!cost)return;
            int k=cost/2;assert(k<16&&cost%2==0);
            masks[k][count[k]++]=mask;high=max(high,k);
        };
        for(auto& a:pdb.groups)if(!(a.mask>>hole&1))add(a.value(a.index(pos)),a.mask);
        copy(count,count+16,split);
        for(auto& a:extra)if(!(a.mask>>hole&1))add(a.gap(pos),a.mask);
        auto greedy=[&](int which){
            uint64_t used=0;int sum=0;
            for(int k=high;k>0;k--){
                int end=which==1?split[k]:count[k];
                for(int j=which==2?split[k]:0;j<end;j++){
                    auto m=masks[k][j];
                    if(!(m&used)){used|=m;sum+=2*k;}
                }
            }
            return sum;
        };
        four=greedy(1);five=greedy(2);
        return max({four,five,greedy(0)});
    }
    int estimate(const Board& pos,int hole)const{
        int f,g,x,y;
        int best=combined(pos,hole,f,g);
        best=max(best,combined(inv(pos),pos[hole],x,y));
        int delta=best-max(f,x);
        if(strategy==2)return best;
        if(strategy==3)return delta;
        if(strategy==4)return -delta;
        return max(f,x);
    }
    Patterns pdb;
