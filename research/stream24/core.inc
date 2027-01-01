// These counters are process local. A fresh cache is used for every puzzle.
namespace moving {
struct Meter {
    int strategy=0;
    long long cap=0,left=LLONG_MAX,queried=0,hits=0,delayed=0,ranked=0;
    static constexpr int bits=16;
    uint64_t memo[1<<bits]{};
    void start(){
        left=cap?cap:LLONG_MAX;
        queried=hits=delayed=ranked=0;
        if(strategy&2)std::fill_n(memo,1<<bits,0ULL);
    }
    inline int get(const Table* table,uint32_t id,unsigned blank){
        if(!(strategy&2))return table->value(id,blank);
        ++queried;
        // 30 bits for the packed six positions and a unique nonzero atlas tag.
        uint64_t key=(uint64_t(table->tag)<<30)|id;
        auto& item=memo[(key*0x9e3779b97f4a7c15ULL)>>(64-bits)];
        if((item>>16)==key){
            unsigned stored=(item>>8)&255;
            if(stored==31||stored==blank){++hits;return int(item&255);}
        }
        unsigned raw=table->values[rank6_fixed(id)];
        int v=raw<128?int(raw):table->aux->correction(id,blank,raw&127);
        item=(key<<16)|((raw<128?31u:blank)<<8)|unsigned(v);
        return v;
    }
};
static Meter meter;
struct Pick {int score; unsigned index; uint64_t hash;};
}
