// Use the old relative-state equality check and tie break after the memory requests finish.
#include <immintrin.h>
#include <cstring>
namespace moving {
inline Key packed(const Board& b){
#ifdef __BMI2__
    auto chunk=[](const uint8_t* p){
        uint64_t x;std::memcpy(&x,p,8);
        return _pext_u64(x,0x1f1f1f1f1f1f1f1fULL);
    };
    uint64_t a=chunk(&b[0]),m=chunk(&b[8]),c=chunk(&b[16]);
    return {a|((m&0xfffff)<<40)|(uint64_t(b[24])<<60),
            (m>>20)|(c<<20)|(uint64_t(b[24]>>4)<<60)};
#else
    return pack(b);
#endif
}
struct Request{
    const Table* t;
    const uint8_t* ptr;
    uint32_t id;
    uint8_t g,blank,partial;
    inline void issue(const Layout& l,const CachedGroups& old,int j,int tile,int q,int z,int sum){
        g=l.group[tile];
        const auto& map=l.map[g];
        id=old.id[j][g]+(uint32_t(map[z]-map[q])<<l.shift[tile]);
        t=l.table[g];blank=map[q];partial=sum-old.v[j][g];
        ptr=t->values.data()+rank6_fixed(id);
        __builtin_prefetch(ptr,0,1);
    }
    inline int get()const{
        auto v=*ptr;
        return v<128?v:t->aux->correction(id,blank,v&127);
    }
};
struct Job {
    const SavedNode* n;
    Request req[2];
    uint8_t m,q,tile;
};
