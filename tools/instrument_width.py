"""Build a test-only LayerBeam copy with a per-layer width controller."""
from pathlib import Path
src=Path('src/layer_beam.hpp').read_text()
def inject(mark,add):
    global src
    assert src.count(mark)==1
    src=src.replace(mark,add+mark)
inject('    // Incomplete search', '''    int discount=-1;
    std::vector<std::pair<int,size_t>> changes;
''')
inject('        for(int depth=0;', '''        Clock::time_point sample{};
        double per_layer=0;
''')
inject('            if(candidates.size()>width){','''            // Only reduce the cap. Do not discard parents or reuse a new frontier.
            if(discount>=0 && found && depth>=19 && (depth-19)%8==0){
                auto now=Clock::now();
                if(depth>19){
                    double layer=std::chrono::duration<double>(now-sample).count()/8;
                    per_layer=per_layer>0 ? .5*(per_layer+layer) : layer;
                    int remain=upper-2-(depth+1)-discount;
                    double left=std::chrono::duration<double>(deadline-now).count();
                    if(remain>0 && width>4096 && per_layer*remain>left){
                        double ratio=std::clamp(.94*left/(per_layer*remain),0.,1.);
                        size_t next=std::max<size_t>(4096,size_t(width*ratio)/1024*1024);
                        if(next<width){
                            per_layer*=double(next)/width;
                            width=next;
                            changes.emplace_back(depth+1,width);
                        }
                    }
                }
                sample=now;
            }
''')
Path('tests/timed_layer.hpp').write_text(src)
