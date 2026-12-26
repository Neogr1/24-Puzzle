#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
struct Patterns{
    #ifdef TWO_BIT
    static constexpr int size=(5764801+3)/4;
    static constexpr const char* suffix=".2bit";
#else
    static constexpr int size=5764801;
    static constexpr const char* suffix=".bin";
#endif
    int mode=0,weight=0;
    struct Group{
        const uint8_t* table;
        int value(int k)const{
#ifdef TWO_BIT
            return ((table[k>>2]>>(2*(k&3)))&3)*2;
#else
            return table[k];
#endif
        }
        int target[4];
        int map[49];
        uint64_t mask;
        int index(const Board& pos)const{
            return map[pos[target[0]]]+49*(map[pos[target[1]]]+49*(map[pos[target[2]]]+49*map[pos[target[3]]]));
        }
    };
    struct Ref{int id,scale;};
    vector<Group> groups;
    vector<Ref> used[49];
    const uint8_t* data[14]{};
    static int transform(int i,int r){
        int x=i%7,y=i/7;if(r&1)swap(x,y);if(r&2)x=6-x;if(r&4)y=6-y;
        return 7*y+x;
    }
    void load(int arm){
        mode=arm/10;weight=(arm%10)*1000;
        int shape=mode%10;
        if(!shape)return;
        uint64_t seen=0;
        for(int id=0;id<14;id++){
            if((shape==2&&id>=6)||(shape==3&&id<6))continue;
            int corners[]={0,1,2,8,9,16};
            int g=id<6?corners[id]:7*((id-6)/2)+(id-6)%2;
            int src[]={g,g+1,g+(id<6?7:2),g+(id<6?8:3)};
            for(int r=0;r<8;r++){
                Group a{};int lo=49;
                for(int i=0;i<4;i++){
                    int x=transform(src[i],r);
                    a.target[i]=x;lo=min(lo,x);a.mask|=1ULL<<x;
                }
                if(shape==1){
                    if(id<6){if(lo%7%2||lo/7%2)continue;}
                    else if(lo!=6&&lo!=42)continue;
                }
                if(any_of(groups.begin(),groups.end(),[&](const Group& old){return old.mask==a.mask;}))continue;
                if(shape==1&&a.mask&seen)throw logic_error("overlap");
                seen|=a.mask;
                if(!data[id]){
                    int fd=open(("pdb/"+to_string(id)+suffix).c_str(),O_RDONLY);
                    struct stat st{};
                    if(fd<0||fstat(fd,&st)||st.st_size!=size)throw logic_error("build PDB first");
                    void* ptr=mmap(nullptr,size,PROT_READ,MAP_PRIVATE|MAP_POPULATE,fd,0);
                    close(fd);if(ptr==MAP_FAILED)throw logic_error("mmap");
                    data[id]=(const uint8_t*)ptr;
                }
                a.table=data[id];
                for(int i=0;i<49;i++)a.map[transform(i,r)]=i;
                for(int i=0,f=1;i<4;i++,f*=49)used[a.target[i]].push_back({int(groups.size()),f});
                groups.push_back(a);
            }
        }
        if(groups.size()!=size_t(shape==1?11:shape==2?36:shape==3?56:92))throw logic_error("group count");
    }
    int sum(const Board& pos,int hole)const{
        int gap=0;
        for(auto& a:groups)if(!(a.mask>>hole&1))gap+=a.value(a.index(pos));
        return gap;
    }
    int delta(const Board& pos,int hole,int t,int q,int z)const{
        int gap=0;
        for(auto u:used[t]){
            auto& a=groups[u.id];
            if(a.mask>>hole&1)continue;
            int index=a.index(pos);
            gap+=a.value(index+u.scale*(a.map[z]-a.map[q]))-a.value(index);
        }
        return gap;
    }
};
