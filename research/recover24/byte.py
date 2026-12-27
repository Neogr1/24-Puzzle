"""Generate an isolated build. The production sources are unchanged."""
from pathlib import Path
import shutil
q=Path('experiment')
for folder in ['src','research']:
    shutil.copytree(folder,q/folder,dirs_exist_ok=True,ignore=shutil.ignore_patterns('.git','*.bin','*.csv','__pycache__'))
p=q/'src/component_supplement.hpp'
s=p.read_text().replace('    int lookup(uint32_t rank,','''    bool flagged(uint32_t i)const{
        return marked.empty() || (marked[i>>6]&(U64(1)<<(i&63)));
    }
    int correction(U64 id,int blank,int base)const{
        auto slot=index->slot(id,blank);
        return ComponentRank::absent(slot)?base:base+2*int(codec.get(slot));
    }
    int lookup(uint32_t rank,''')
p.write_text(s)
p=q/'research/relative_beam.cpp'
s=p.read_text()
a=s.index('    void setup(const Pdb&')
b=s.index('\n};',a)
s=s[:a]+'''    const ComponentSupplement* aux=nullptr;
    void setup(const Pdb& p,int z,const std::vector<int>& group){
        const bool common=z==-1||z==24;
        const auto file=common?patch_root+"/6666/"+group_name(group)+".bin":patch_root+"/patch"+std::to_string(z)+".bin";
        values=read_pdb(file,entries(6),group);
        if(common){
            shared=&p;index=z==-1?0:3;aux=&p.component_tables[index];
        }else{
            auto zero=ZeroAware::read(file+".zero.gz",values.size(),group);
            supplement=std::make_unique<ComponentSupplement>(
                ComponentSupplement::build(std::move(zero),values,6,p.component_index));
            aux=supplement.get();
        }
        for(uint32_t i=0;i<values.size();i++){
            if(values[i]>=128)throw std::runtime_error("base overflow");
            if(aux->flagged(i))values[i]|=128;
        }
    }
    bool ready()const{return aux!=nullptr;}
    inline int value(uint32_t id,int z)const{
        auto v=values[rank6_fixed(id)];
        if(v<128)return v;
        return aux->correction(id,z,v&127);
    }'''+s[b:]
p.write_text(s)
