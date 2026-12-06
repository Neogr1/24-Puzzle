#include "validation.hpp"
#include "zero_test.hpp"
#include <iomanip>
#include <random>
#include <sstream>
#include <memory>
using namespace p24;
Board scramble(std::mt19937_64& rng,int steps){Board b=goal();if(steps<0){do{std::shuffle(b.begin(),b.end(),rng);}while(!solvable(b));return b;}int z=24,prev=-1;for(int i=0;i<steps;i++){int m;do{m=rng()%4;}while((prev>=0&&m==(prev^1))||neighbor(z,m)<0);int p=neighbor(z,m);std::swap(b[z],b[p]);z=p;prev=m;}return b;}
void print_result(const Result& r){std::cout<<"found="<<r.found<<" optimal="<<r.optimal<<" lower="<<r.lower<<" length="<<(r.found?int(r.path.size()):-1)<<" expanded="<<r.expanded<<" seconds="<<r.seconds<<" peak_nodes="<<r.peak_nodes<<'\n';if(r.found)std::cout<<r.path<<'\n';}
int main(int argc,char** argv){try{
 if(argc<2){std::cerr<<"puzzle24 generate|solve|bench|test|verify|dataset|validate|heuristic-bench|rank-check|rank-bench [--pdb 444444,55554,6666,6666b] [--seconds 10] [--nodes 1000000] [--weight 2] [--ida] [--reuse|--adaptive] [--portfolio] [--stitch] [--perimeter DEPTH] [--fast-state] [--bucket-lower] [--fast-lines] [--rank-fixed|--rank-split] [--potential|--potential-mix] [--stall-restart] [--corpus FILE] [--zero-aware --zero-direct --lazy-partitions] [--root db]\n";return 1;}
 std::string cmd=argv[1],pdbs="",root="db";Options o;int count=5,steps=60,group=-1;uint64_t seed=42;bool useida=false,sym=true,packed_pdb=false,zero_pdb=false,zero_direct=false,lazy_partitions=false,fast_lines=false;std::string model_path,corpus_path;int offset=0,rank_mode=0;
 for(int i=2;i<argc;i++){std::string a=argv[i];auto value=[&](){if(++i>=argc)throw std::invalid_argument("missing value for "+a);return std::string(argv[i]);};if(a=="--pdb")pdbs=value();else if(a=="--root")root=value();else if(a=="--seconds")o.seconds=std::stod(value());else if(a=="--nodes")o.nodes=std::stoull(value());else if(a=="--weight")o.weight=std::stod(value());else if(a=="--seed")seed=std::stoull(value());else if(a=="--corpus")corpus_path=value();else if(a=="--offset")offset=std::stoi(value());else if(a=="--count")count=std::stoi(value());else if(a=="--steps")steps=std::stoi(value());else if(a=="--group")group=std::stoi(value());else if(a=="--focal")o.focal=std::stoull(value());else if(a=="--model")model_path=value();else if(a=="--zero-direct")zero_direct=true;else if(a=="--rank-fixed")rank_mode=1;else if(a=="--rank-split")rank_mode=2;else if(a=="--fast-lines")fast_lines=true;else if(a=="--lazy-partitions")lazy_partitions=true;else if(a=="--zero-aware")zero_pdb=true;else if(a=="--packed-pdb")packed_pdb=true;else if(a=="--compact")o.compact=true;else if(a=="--opportunistic-refine")o.opportunistic=true;else if(a=="--refine")o.refine=true;else if(a=="--potential")o.potential_mode=1;else if(a=="--potential-mix")o.potential_mode=2;else if(a=="--stall-restart")o.stall_restart=true;else if(a=="--fast-state")o.fast_state=true;else if(a=="--bucket-lower")o.bucket_lower=true;else if(a=="--stitch")o.stitch=true;else if(a=="--perimeter")o.perimeter_depth=std::stoi(value());else if(a=="--portfolio")o.portfolio=true;else if(a=="--adaptive")o.adaptive=true;else if(a=="--reuse")o.reuse=true;else if(a=="--restart")o.reuse=false;else if(a=="--full-heuristic")o.incremental=false;else if(a=="--ida")useida=true;else if(a=="--no-symmetry")sym=false;else if(a=="--first")o.anytime=false;else throw std::invalid_argument("unknown option "+a);}
 if(cmd=="rank-check"){rank_check();return 0;}
 if(cmd=="rank-bench"){rank_bench(count,seed);return 0;}
 if(cmd=="verify"){auto groups=partition(pdbs);for(auto& g:groups){auto path=fs::path(root)/pdbs/(group_name(g)+".bin");auto raw=read_pdb(path,entries(g.size()),g);auto archive=read_pdb(path,entries(g.size()),g,true);if(raw!=archive)throw std::logic_error("archive mismatch");std::cout<<path<<" verified "<<raw.size()<<" bytes\n";}return 0;}
 if(cmd=="generate"){auto groups=partition(pdbs);if(group>=int(groups.size()))throw std::invalid_argument("invalid group");for(size_t i=0;i<groups.size();i++){if(group>=0&&int(i)!=group)continue;auto p=fs::path(root)/pdbs/(group_name(groups[i])+".bin");auto t=Clock::now();ZeroAware extra;auto d=generate(groups[i],zero_pdb?&extra:nullptr);write_pdb(p,d);if(zero_pdb){auto path=p.string()+".zero.gz";extra.write(path,d.size(),groups[i]);auto restored=ZeroAware::read(path,d.size(),groups[i]);if(restored.records!=extra.records)throw std::logic_error("zero-aware archive mismatch");std::cerr<<path<<" overrides="<<extra.records.size()<<" indexed_bytes="<<extra.marked.size()*8+extra.records.size()*8+extra.blocks.size()*4<<" disk_bytes="<<fs::file_size(path)<<'\n';}std::cerr<<p<<" "<<d.size()<<" bytes "<<std::chrono::duration<double>(Clock::now()-t).count()<<"s\n";}return 0;}
 if(cmd=="test"){test_zero_aware();auto b=goal();if(!valid(b)||!solvable(b)||unpack(pack(b))!=b||line_conflict(b)!=0)throw std::logic_error("goal test");std::swap(b[0],b[1]);if(solvable(b))throw std::logic_error("parity test");std::mt19937_64 rng(7);Heuristic h;Options opt;opt.seconds=2;opt.weight=1;for(int d=1;d<=16;d++){auto s=scramble(rng,d);if(unpack(pack(s))!=s)throw std::logic_error("pack");auto r=solve(s,h,opt);auto q=ida(s,h,opt);if(!r.found||!r.optimal||!replay(s,r.path)||!q.optimal||q.path.size()!=r.path.size()||r.path.size()>size_t(d))throw std::logic_error("search mismatch");}auto small=generate({0,1});if(small.size()!=600||small[rank(1,2)]!=0)throw std::logic_error("pdb test");std::cout<<"PASS\n";return 0;}
 std::unique_ptr<Learned> model;if(!model_path.empty()){if(!o.focal)throw std::invalid_argument("--model requires --focal K");model=std::make_unique<Learned>(model_path);o.model=model.get();}if((o.compact||o.refine||o.opportunistic||o.portfolio||o.stitch||o.perimeter_depth||o.fast_state||o.bucket_lower||o.potential_mode||o.stall_restart)&&!o.adaptive)throw std::invalid_argument("optimization flags require --adaptive");if(o.stall_restart&&!o.potential_mode)throw std::invalid_argument("--stall-restart requires a potential search mode");if(o.perimeter_depth<0||o.perimeter_depth>12)throw std::invalid_argument("perimeter depth must be 0..12");if(o.adaptive&&(useida||o.focal||o.weight!=0||!o.anytime))throw std::invalid_argument("--adaptive requires automatic weighted A* mode");if(useida&&o.focal)throw std::invalid_argument("--ida and --focal are exclusive");if(!std::isfinite(o.seconds)||o.seconds<=0||o.nodes<5||o.nodes>=UINT32_MAX||!std::isfinite(o.weight)||(o.weight!=0&&o.weight<1)||o.focal>10000)throw std::invalid_argument("invalid search limits");if((zero_direct||lazy_partitions)&&!zero_pdb)throw std::invalid_argument("--zero-direct and --lazy-partitions require --zero-aware");Heuristic h;h.symmetry=sym;h.lazy_partitions=lazy_partitions;h.fast_lines=fast_lines;std::stringstream ss(pdbs);std::string p;while(std::getline(ss,p,','))if(!p.empty()&&p!="none")h.pdbs.emplace_back(p,root,packed_pdb,zero_pdb,zero_direct,rank_mode);
 if(cmd=="validate"){validate(h,steps,count);return 0;}
 if(cmd=="heuristic-bench"){heuristic_bench(h,count,seed);return 0;}
 if(cmd=="solve"){Board b{};for(auto& t:b){int n;if(!(std::cin>>n)||n<0||n>24)throw std::invalid_argument("enter 25 tile IDs 0..24 (24 blank)");t=n;}if(!solvable(b))throw std::invalid_argument("unsolvable board");print_result(useida?ida(b,h,o):solve(b,h,o));return 0;}
 if(cmd=="dataset"){std::mt19937_64 rng(seed);Options exact=o;exact.weight=1;exact.focal=0;exact.model=nullptr;std::cout<<"distance";for(int i=0;i<N;i++)std::cout<<",p"<<i;std::cout<<'\n';for(int i=0;i<count;i++){auto b=scramble(rng,1+rng()%std::max(1,steps));auto r=solve(b,h,exact);if(!r.optimal)continue;int z=blank(b),dist=r.path.size();for(size_t j=0;j<=r.path.size();j++){std::cout<<dist--;for(int t:b)std::cout<<','<<t;std::cout<<'\n';if(j<r.path.size()){int m=std::find(LABEL,LABEL+4,r.path[j])-LABEL;int q=neighbor(z,m);std::swap(b[z],b[q]);z=q;}}}return 0;}
 if(cmd=="bench"){
  if(count<1||offset<0)throw std::invalid_argument("invalid count or offset");
  std::mt19937_64 rng(seed);std::vector<std::pair<Board,int>> cases;std::vector<int> ids;
  if(!corpus_path.empty()){
   std::ifstream in(corpus_path);if(!in)throw std::runtime_error("cannot open corpus");
   std::string line;
   while(std::getline(in,line)){
    if(line.empty()||line[0]=='#')continue;
    std::istringstream row(line);int id,dist;
    if(!(row>>id>>dist)||dist<0)throw std::runtime_error("invalid corpus row");
    Board b{};for(auto& t:b){int n;if(!(row>>n)||n<0||n>24)throw std::runtime_error("invalid corpus board");t=n;}
    if(!solvable(b))throw std::runtime_error("unsolvable corpus board");
    std::string extra;if(row>>extra)throw std::runtime_error("extra corpus columns");
    cases.emplace_back(b,dist);ids.push_back(id);
   }
   if(size_t(offset)>cases.size()||size_t(count)>cases.size()-offset)throw std::invalid_argument("corpus range exceeds data");
  }else{
   if(offset>INT_MAX-count)throw std::invalid_argument("invalid range");
   for(int i=0;i<offset+count;i++){cases.emplace_back(scramble(rng,steps),-1);ids.push_back(i);}
  }
  std::cout<<"case,steps,seed,heuristic,algorithm,found,optimal,lower,length,expanded,seconds,peak_nodes,path,board,known_optimal,error_pct\n";
  for(int i=offset;i<offset+count;i++){
   auto [b,known]=cases[i];auto r=useida?ida(b,h,o):solve(b,h,o);
   if(r.found&&!replay(b,r.path))throw std::logic_error("invalid result");
   if(known>=0&&(r.lower>known||(r.found&&int(r.path.size())<known)||(r.optimal&&int(r.path.size())!=known)))throw std::logic_error("corpus distance or certificate mismatch");
   std::cout<<ids[i]<<','<<(corpus_path.empty()?steps:-2)<<','<<seed<<','<<'"'<<(pdbs.empty()?"LC":pdbs)<<'"'<<','<<(useida?"IDA":o.focal?"FOCAL":o.adaptive?(o.stall_restart?"ADAPTIVE_POTENTIAL_RESTART":o.potential_mode==2?"ADAPTIVE_POTENTIAL_MIX":o.potential_mode==1?"ADAPTIVE_POTENTIAL":o.fast_state&&o.bucket_lower&&fast_lines?"ADAPTIVE_FAST_ALL":o.fast_state&&o.bucket_lower?"ADAPTIVE_FAST_BUCKETS":o.fast_state?"ADAPTIVE_FAST_STATE":o.bucket_lower?"ADAPTIVE_BUCKET_LOWER":o.stitch&&o.perimeter_depth?"ADAPTIVE_HYBRID":o.stitch?"ADAPTIVE_STITCH":o.perimeter_depth?"ADAPTIVE_PERIMETER":o.portfolio?"ADAPTIVE_PORTFOLIO":o.opportunistic?"ADAPTIVE_OPPORTUNISTIC":o.refine?(o.compact?"ADAPTIVE_COMPACT_REFINE":"ADAPTIVE_REFINE"):o.compact?"ADAPTIVE_COMPACT":"ADAPTIVE"):o.reuse&&o.anytime&&o.weight==0?"ANYTIME_REUSE":"WA")<<','<<r.found<<','<<r.optimal<<','<<r.lower<<','<<(r.found?int(r.path.size()):-1)<<','<<r.expanded<<','<<std::fixed<<std::setprecision(6)<<r.seconds<<','<<r.peak_nodes<<','<<r.path<<',';
   for(int j=0;j<25;j++)std::cout<<(j?" ":"")<<int(b[j]);
   std::cout<<','<<known<<',';if(known>0&&r.found)std::cout<<100.0*(double(r.path.size())/known-1);else if(known==0&&r.found)std::cout<<0;std::cout<<'\n'<<std::flush;
  }return 0;
 }
 throw std::invalid_argument("unknown command");
 }catch(const std::exception& e){std::cerr<<"error: "<<e.what()<<'\n';return 1;}}
