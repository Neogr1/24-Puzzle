#pragma once
#include "incremental.hpp"
#include "anytime.hpp"
#include "portfolio_arm.hpp"
#include "incumbent_policy.hpp"
#include "post_weight_window.hpp"
#include "warm_stall.hpp"
#include "refinement.hpp"
#include "bounded_polish.hpp"
#include <memory>
#include "learned.hpp"
#include "portfolio_epoch.hpp"
#include <chrono>
#include <cmath>
#include <climits>
#include <limits>
#include <queue>
#include <unordered_map>
#include <functional>
#include "targeted_sequence_repair.hpp"
namespace p24 {
using Clock=std::chrono::steady_clock;
struct Result {uint64_t splice_calls=0,splice_lookups=0,splice_hits=0,splice_gain=0;double splice_seconds=0;int inline_repair_gain=0,inline_repair_calls=0;double inline_repair_seconds=0;uint64_t inline_repair_nodes=0;std::string path;bool found=false,optimal=false;int lower=0;uint64_t expanded=0;double seconds=0;size_t peak_nodes=0;uint64_t reclaimed=0,reclaims=0,restarts=0,reverse_expanded=0,meetings=0;double reverse_seconds=0;size_t reverse_records=0;uint64_t polish_expanded=0,polish_hits=0,polish_improvements=0;double polish_seconds=0;uint64_t root_pattern_expanded=0,root_pattern_hits=0,root_pattern_failure_hits=0,root_pattern_live_hits=0,root_pattern_live_writes=0,root_pattern_evaluated=0,root_pattern_stronger=0,root_pattern_gain_sum=0;int root_pattern_exact=0,root_pattern_gain=0,root_pattern_groups=0;double root_pattern_seconds=0;uint64_t dual_lazy_evaluated=0,dual_lazy_raised=0,dual_lazy_pruned=0,dual_lazy_requeued=0,epoch_restarts=0,rank_attempts=0,rank_evaluated=0,rank_changed=0,bound_backups=0,bound_cache_hits=0,bound_cache_writes=0,look_attempts=0,look_evals=0,look_proved=0,look_cache_prunes=0,reclaim_attempts=0,potential_intervals=0,potential_expanded=0,retired_hits=0,retired_writes=0,retired_replacements=0,reclaim_arm_switches=0,post_fixed_intervals=0,post_fixed_expanded=0;double reclaim_seconds=0;IncumbentTrace incumbent;bool branch_profile=false;std::array<BranchCounts,2> branches{};};
struct Options {int splice_radius=-1;int inline_repair_ms=0;bool branch_stats=false,reserve_records=false,packed_records=false,wide_records=false,packed_reclaim_single_pass=false,reclaim_reweight=false;unsigned packed_index=0,packed_reclaim_percent=0,grouped_potential_mode=0,retired_g_bits=0;double seconds=10,post_weight=0,post_weight_until=0,post_weight_stall=0;size_t nodes=1000000;double weight=0;bool anytime=true;bool incremental=true;bool reuse=false;bool adaptive=false;bool compact=false;bool refine=false;bool opportunistic=false;bool portfolio=false;bool stitch=false;bool fast_state=false;bool bucket_lower=false;bool grouped_open=false;bool fingerprint_index=false;bool reclaim_open=false;int dual_lazy_window=-1;int portfolio_epoch_ms=0;unsigned residual_rank_stride=0,residual_rank_model=0,restart_bound_window=0,threshold_look_depth=0;int root_pattern_percent=0,root_pairing=0;bool root_cache=false,root_live_cache=false;const Pdb* root_pdb=nullptr;int reverse_percent=0;int polish_percent=0;bool polish_ascending=false;int potential_mode=0;bool stall_restart=false;int perimeter_depth=0;size_t focal=0;const Learned* model=nullptr;};
struct Node {Key key;uint32_t parent;uint16_t g,h;uint8_t move;};
struct Item {double f;uint16_t h;uint32_t id;bool operator<(const Item& o)const{return f!=o.f?f>o.f:(h!=o.h?h>o.h:id<o.id);}};
struct Phase {bool exhausted=false;int lower=0;};
// Restarted weighted A* with independent admissible lower-bound queue.
inline Phase weighted(const Board& start,const Heuristic& h,double w,Clock::time_point deadline,size_t cap,Result& best,size_t focal=0,const Learned* model=nullptr,bool incremental=true){
 const uint32_t NONE=UINT32_MAX;std::vector<Node> nodes;nodes.reserve(std::min<size_t>(cap,1000000));
 std::vector<uint8_t> open;open.reserve(std::min<size_t>(cap,1000000));std::unordered_map<Key,uint32_t,Hash> index;index.reserve(std::min<size_t>(cap,1000000));std::priority_queue<Item> q,lowerq;
 auto add=[&](Key k,uint32_t parent,int g,int hv,int move){uint32_t id=nodes.size();nodes.push_back({k,parent,uint16_t(g),uint16_t(hv),uint8_t(move)});open.push_back(1);index[k]=id;if(!focal)q.push({g+w*hv,uint16_t(hv),id});lowerq.push({double(g+hv),uint16_t(hv),id});};
 auto live=[&](uint32_t id){auto it=index.find(nodes[id].key);return open[id]&&it!=index.end()&&it->second==id;};
 auto lower=[&](){while(!lowerq.empty()&&!live(lowerq.top().id))lowerq.pop();int b=lowerq.empty()?std::numeric_limits<int>::max():int(lowerq.top().f);return best.found?std::min(b,int(best.path.size())):b;};
 IncrementalHeuristic inc(h);
 add(pack(start),NONE,0,h(start),255);int certified=h(start);bool complete=true;
 while(focal ? !lowerq.empty() : !q.empty()){
  if((best.expanded&255)==0&&Clock::now()>=deadline){complete=false;break;}
  if(best.found&&lower()>=int(best.path.size()))break;
  uint32_t id;
  if(focal){
   int floor=lower();if(lowerq.empty())break;
   std::vector<Item> candidates; candidates.reserve(focal);
   while(!lowerq.empty()&&candidates.size()<focal){auto item=lowerq.top();if(!live(item.id)){lowerq.pop();continue;}if(item.f>w*floor)break;lowerq.pop();candidates.push_back(item);}
   if(candidates.empty()){complete=false;break;}
   size_t chosen=0;double score=std::numeric_limits<double>::infinity();
   for(size_t i=0;i<candidates.size();i++){auto& n=nodes[candidates[i].id];double v=model?n.g+(*model)(unpack(n.key)):n.h;if(v<score){score=v;chosen=i;}}
   id=candidates[chosen].id;
   for(auto& item:candidates)lowerq.push(item);
  }else {id=q.top().id;q.pop();if(!live(id))continue;}
  Node n=nodes[id];
  if(best.found&&size_t(n.g+n.h)>=best.path.size()){open[id]=0;continue;}
  if(nodes.size()+4>cap){complete=false;break;}
  open[id]=0;Board b=unpack(n.key);if(n.h==0&&b==goal()){
   std::string path;for(uint32_t p=id;nodes[p].parent!=NONE;p=nodes[p].parent)path+=LABEL[nodes[p].move];std::reverse(path.begin(),path.end());
   if(!replay(start,path))throw std::logic_error("invalid solution");
   if(!best.found||path.size()<best.path.size()){best.path=path;best.found=true;}
   complete=false;break;
  }
  best.expanded++;if(progress_enabled&&(best.expanded&32767)==0)search_progress(best.expanded,best.lower,best.found?int(best.path.size()):-1,best.peak_nodes);int z=blank(b);if(incremental)inc.reset(b);for(int m=0;m<4;m++){
   if(n.move!=255&&m==(n.move^1))continue;
   int p=neighbor(z,m);if(p<0)continue;int tile=b[p];std::swap(b[z],b[p]);Key k=pack(b);int g=n.g+1;auto it=index.find(k);
   if(it==index.end()||nodes[it->second].g>g){int hv=incremental?inc.after(b,tile,p,z):h(b);if(!best.found||size_t(g+hv)<best.path.size())add(k,id,g,hv,m);}
   std::swap(b[z],b[p]);
  }
  best.peak_nodes=std::max(best.peak_nodes,nodes.size());
 }
 int lb=lower();if(lb!=std::numeric_limits<int>::max())certified=std::max(certified,lb);
 return {complete,certified};
}
inline Result ida(const Board& start,const Heuristic& h,const Options& o){
 Result r;auto t=Clock::now();auto deadline=t+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(o.seconds));r.lower=h(start);double w=o.weight>0?o.weight:1.;Board b=start;IncrementalHeuristic inc(h);if(o.incremental)inc.reset(b);std::string path;int bound=int(std::floor(w*r.lower));bool timeout=false;
 for(;!timeout;){int next=INT_MAX;std::unordered_map<Key,int,Hash> tt;tt.reserve(std::min<size_t>(o.nodes,200000));
  std::function<bool(int,int,int)> dfs=[&](int z,int prev,int g){
   if((r.expanded&255)==0&&Clock::now()>=deadline){timeout=true;return false;}int hv=o.incremental?inc.value():h(b),f=g+int(std::floor(w*hv));if(f>bound){next=std::min(next,f);return false;}
   if(hv==0&&b==goal()){r.path=path;r.found=true;return true;}
   auto k=pack(b);auto it=tt.find(k);if(it!=tt.end()&&it->second<=g)return false;if(tt.size()<o.nodes||it!=tt.end())tt[k]=g;r.peak_nodes=std::max(r.peak_nodes,tt.size());r.expanded++;if(progress_enabled&&(r.expanded&32767)==0)search_progress(r.expanded,r.lower,r.found?int(r.path.size()):-1,r.peak_nodes);
   for(int m=0;m<4;m++){if(prev>=0&&m==(prev^1))continue;int q=neighbor(z,m);if(q<0)continue;int tile=b[q];std::swap(b[z],b[q]);if(o.incremental)inc.move(b,tile,q,z);path+=LABEL[m];bool ok=dfs(q,m,g+1);path.pop_back();std::swap(b[z],b[q]);if(o.incremental)inc.move(b,tile,z,q);if(ok)return true;if(timeout)return false;}return false;};
  if(dfs(blank(b),-1,0)){if(w==1){r.optimal=true;r.lower=r.path.size();}break;}if(timeout||next==INT_MAX)break;if(w==1)r.lower=next;bound=next;
 }
 r.seconds=std::chrono::duration<double>(Clock::now()-t).count();return r;
}
template<bool PackedRecords=false,bool WideRecords=false> inline Result solve_impl(const Board& b,const Heuristic& h,const Options& o){
 if(!solvable(b))throw std::invalid_argument("unsolvable board or invalid permutation");
 if(!std::isfinite(o.seconds)||o.seconds<=0||o.nodes<5||o.nodes>=UINT32_MAX||!std::isfinite(o.weight)||(o.weight!=0&&o.weight<1))throw std::invalid_argument("positive timeout and node limit >= 5 required");
 Result r;r.branch_profile=o.branch_stats;auto t=Clock::now();r.lower=h(b);if(b==goal()){r.found=r.optimal=true;if(o.packed_records)r.incumbent.observe(0,0);return r;}
 auto end=t+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(o.seconds));
 std::vector<double> weights=o.weight>0?std::vector<double>{o.weight}:std::vector<double>{4.,2.5,1.7,1.3,1.1,1.};if(!o.anytime)weights.resize(1);
 if(o.adaptive && o.anytime && o.weight==0 && !o.focal){
  using Workspace=AnytimeWorkspaceImpl<PackedRecords,WideRecords>;
  std::unique_ptr<RootPatternTracker> tracker;
  if(o.root_pattern_percent){
   if(!o.root_pdb&&h.pdbs.size()!=1)throw std::invalid_argument("root tracking requires one PDB partition or a separate root PDB");
   auto deadline=t+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(o.seconds*o.root_pattern_percent/100.0));
   tracker=std::make_unique<RootPatternTracker>(b,o.root_pdb?*o.root_pdb:h.pdbs.front(),o.root_pairing,deadline,o.nodes,o.root_cache,o.root_live_cache);
   r.root_pattern_groups=tracker->group_count();
   r.root_pattern_expanded=tracker->expanded;r.expanded+=tracker->expanded;r.root_pattern_exact=tracker->exact_groups;r.root_pattern_seconds=tracker->seconds;
   r.root_pattern_gain=std::max(0,RootPatternTracker::sum(tracker->root())-r.lower);r.lower+=r.root_pattern_gain;
  }
  std::unique_ptr<Workspace> workspace;
  std::unique_ptr<RestartBoundCache<Key,Hash>> bounds;
  if(o.restart_bound_window||o.threshold_look_depth)bounds=std::make_unique<RestartBoundCache<Key,Hash>>(20);
  std::unique_ptr<Perimeter> tail;
  if(o.perimeter_depth)tail=std::make_unique<Perimeter>(o.perimeter_depth);
  std::unique_ptr<ReverseFrontier> reverse;
  size_t forward_cap=o.nodes;
  if(o.reverse_percent&&o.nodes>=100&&h(b)>0){
   size_t reserve=std::max<size_t>(5,o.nodes*size_t(o.reverse_percent)/100);
   auto reverse_end=t+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(o.seconds*o.reverse_percent/100.0));
   reverse=std::make_unique<ReverseFrontier>(b,reserve,reverse_end);
   forward_cap-=reverse->size();r.reverse_records=reverse->size();r.reverse_expanded=reverse->expanded();r.expanded+=r.reverse_expanded;r.reverse_seconds=reverse->elapsed();r.peak_nodes=r.reverse_records;
   if(reverse->distance(pack(b))>=0){r.path=reverse->suffix(pack(b));r.found=true;++r.meetings;if(int(r.path.size())==r.lower){r.optimal=true;r.seconds=std::chrono::duration<double>(Clock::now()-t).count();return r;}}
  }
  double weight=2.2;
  WarmStall warm_stall;
  auto search_end=(o.refine||o.polish_percent)?t+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(o.seconds*(o.polish_percent?1-o.polish_percent/100.0:0.85))):end;
  unsigned stalls=0, quality_stalls=0, attempts=0, generation=0;
  auto last_progress=t;
  std::string last_repaired;
  bool repair_used=false;
  static constexpr std::array<double,6> bias{0.,-0.16,0.18,-0.32,0.36,0.55};
  std::array<unsigned,6> trials{};std::array<double,6> rewards{};unsigned arm=0;
  while(Clock::now()<(r.found?search_end:end)){
   auto now=Clock::now();
   double remaining=std::chrono::duration<double>((r.found?search_end:end)-now).count();
   double elapsed_seconds=std::chrono::duration<double>(now-t).count();
   double elapsed=elapsed_seconds/o.seconds;
   bool fixed_active=post_weight_active(o.post_weight,r.found,elapsed_seconds,o.post_weight_until)&&warm_stall.active(elapsed_seconds,r.incumbent.best_seconds,o.post_weight_stall);
   // Control intervals and smoothed weights limit heap rebuild overhead.
   double interval=std::min(remaining,std::clamp(o.seconds*(r.found?0.13:0.08),0.08,1.5));
   if(fixed_active&&o.post_weight_until>0)interval=std::min(interval,o.post_weight_until-elapsed_seconds);
   if(fixed_active&&o.post_weight_stall>0)interval=std::min(interval,std::max(0.000001,r.incumbent.best_seconds+o.post_weight_stall-elapsed_seconds));
   auto stop=now+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(interval));
   if(!workspace){workspace=std::make_unique<Workspace>(b,h,forward_cap,o.incremental,o.compact,o.portfolio?generation%4:0,tail.get(),o.fast_state,o.bucket_lower,o.grouped_open,o.fingerprint_index,reverse.get(),tracker.get(),o.dual_lazy_window,o.residual_rank_stride,bounds.get(),o.restart_bound_window,o.threshold_look_depth,o.reserve_records,o.packed_index,o.residual_rank_model,o.retired_g_bits);++generation;last_progress=Clock::now();}
   // Preserve the initial weighted search; use a tighter, incumbent-relative
   // ranking after the first solution. All puzzle solutions have equal parity.
   unsigned potential_mode=o.grouped_potential_mode?o.grouped_potential_mode:unsigned(o.potential_mode);
   bool potential=r.found&&(potential_mode==1||(potential_mode==2&&(quality_stalls/2)%2==0));
   int improvement_target=potential?int(r.path.size())-2:-1;
   workspace->reweight(fixed_active?o.post_weight:weight,improvement_target);
   size_t previous=r.found?r.path.size():SIZE_MAX;
   int old_lower=r.lower;
   uint64_t before_expanded=r.expanded;
   auto status=workspace->advance(stop,r);
   if(fixed_active){++r.post_fixed_intervals;r.post_fixed_expanded+=r.expanded-before_expanded;}
   if(potential){++r.potential_intervals;r.potential_expanded+=r.expanded-before_expanded;}
   if(o.stitch)workspace->stitch(r);
   if constexpr(PackedRecords){
    if(o.splice_radius>=0&&r.found&&status!=Workspace::Stop::exhausted){
     auto stamp=Clock::now();
     if(stamp<search_end){
      auto old=r.path.size();++r.splice_calls;
      if(workspace->splice(r,o.splice_radius))r.splice_gain+=old-r.path.size();
      r.splice_seconds+=std::chrono::duration<double>(Clock::now()-stamp).count();
     }
    }
   }
   if(o.opportunistic&&status==Workspace::Stop::goal&&Clock::now()<end){
    auto polish_end=std::min(end,Clock::now()+std::chrono::milliseconds(35));
    r.path=refine_path(b,r.path,polish_end,r.expanded);
   }
   if constexpr(PackedRecords){if(r.found&&r.path.size()<previous)r.incumbent.observe(int(r.path.size()),std::chrono::duration<double>(Clock::now()-t).count());}
   int upper=r.found?int(r.path.size()):INT_MAX;
   int lb=workspace->lower(upper);if(lb!=INT_MAX)r.lower=std::max(r.lower,lb);
   if(progress_enabled)search_progress(r.expanded,r.lower,r.found?int(r.path.size()):-1,r.peak_nodes);
   if(r.found&&r.lower>upper)throw std::logic_error("incumbent below certified lower bound");
   if(r.found&&r.lower==upper){r.optimal=true;break;}
   if(status==Workspace::Stop::exhausted)break;
   // Spend at most one repair allocation on a stalled incumbent, after
   // the fixed-weight phase. Keep the existing workspace and resume it.
   if constexpr(PackedRecords){
    auto stamp=Clock::now();
    double age=std::chrono::duration<double>(stamp-t).count();
    if(o.inline_repair_ms>0&&!repair_used&&r.found&&status==Workspace::Stop::deadline&&
       age>=2.0&&r.incumbent.best_seconds>=0&&age-r.incumbent.best_seconds>=0.6&&
       r.path!=last_repaired&&search_end-stamp>std::chrono::milliseconds(o.inline_repair_ms+100)){
     repair_used=true;last_repaired=r.path;++r.inline_repair_calls;
     auto deadline=std::min(search_end-std::chrono::milliseconds(5),stamp+std::chrono::milliseconds(o.inline_repair_ms));
     srs::TargetStats stats;auto p=r.path;
     if(o.inline_repair_ms==100){
      p=srs::subpath_exact(b,p,std::min(deadline,Clock::now()+std::chrono::milliseconds(50)),stats,true,false);
      if(Clock::now()<deadline)p=srs::residual_repair(b,p,deadline,stats,true,true,true);
     }else p=srs::repair_portfolio(b,p,deadline,stats);
     r.inline_repair_seconds+=std::chrono::duration<double>(Clock::now()-stamp).count();
     r.inline_repair_nodes+=stats.nodes;
     if(!replay(b,p)||p.size()>r.path.size()||int(p.size())<r.lower)throw std::logic_error("inline repair invalid incumbent");
     if(p.size()<r.path.size()){
      r.inline_repair_gain+=int(r.path.size()-p.size());r.path=std::move(p);
      r.incumbent.observe(int(r.path.size()),std::chrono::duration<double>(Clock::now()-t).count());
      upper=int(r.path.size());
      int tightened=workspace->lower(upper);if(tightened!=INT_MAX)r.lower=std::max(r.lower,tightened);
      if(r.lower>upper)throw std::logic_error("inline repair bound");
      if(r.lower==upper){r.optimal=true;break;}
     }
    }
   }
   bool improved=r.found&&r.path.size()<previous;
   if(improved)quality_stalls=0;else if(r.found)++quality_stalls;
   // A voluntary restart is allowed only after sustained lack of shorter paths,
   // with enough budget left for another substantial search. Keep incumbent/L.
   bool stalled=o.stall_restart&&r.found&&quality_stalls>=3&&status==Workspace::Stop::deadline&&
       std::chrono::duration<double>(end-Clock::now()).count()>2*interval;
   bool epoch=false;
   if(o.portfolio_epoch_ms){
    auto stamp=Clock::now();
    if(improved||r.lower>old_lower)last_progress=stamp;
    auto ms=[](auto d){return std::chrono::duration_cast<std::chrono::milliseconds>(d).count();};
    epoch=portfolio_epoch_due(o.portfolio_epoch_ms,ms(stamp-last_progress),ms(search_end-stamp),
      std::max<int64_t>(1,int64_t(interval*1000)),r.found,status==Workspace::Stop::deadline);
    if(epoch){++r.epoch_restarts;last_progress=stamp;}
   }
   bool capped=status==Workspace::Stop::capacity||stalled||epoch;
   if(stalled||epoch)quality_stalls=0;
   if(o.portfolio){++trials[arm];rewards[arm]+=(improved?(previous==SIZE_MAX?2.0:double(previous-r.path.size())):0.0)+0.25*std::max(0,r.lower-old_lower);}
   bool reclaimed_now=false;
   if(capped){
    size_t freed=0;
    if(o.reclaim_open&&r.found&&!stalled&&Clock::now()<end)freed=workspace->reclaim(upper);
    if(o.packed_reclaim_percent&&r.found&&status==Workspace::Stop::capacity&&search_end-Clock::now()>std::chrono::seconds(3)){
     auto begin=Clock::now();++r.reclaim_attempts;
     auto old_writes=workspace->retired_write_count(),old_replacements=workspace->retired_replacement_count();
     freed=workspace->reclaim_ranked(upper,o.packed_reclaim_percent,search_end-std::chrono::seconds(2),o.packed_reclaim_single_pass);
     r.retired_writes+=workspace->retired_write_count()-old_writes;r.retired_replacements+=workspace->retired_replacement_count()-old_replacements;
     r.reclaim_seconds+=std::chrono::duration<double>(Clock::now()-begin).count();
    }
    if(freed){r.reclaimed+=freed;++r.reclaims;capped=false;reclaimed_now=true;}
    else{workspace.reset();++r.restarts;}
   }
   if(improved||r.lower>old_lower)stalls=0;else ++stalls;
   if(!r.found){
    // If finding the first solution is difficult, prioritize goal proximity.
    if(capped||stalls>=2)weight=std::min(4.0,weight+0.3);
   }else{
    double gap=double(upper)/std::max(1,r.lower)-1.0;
    // The gap is a certified upper bound, not the reference optimal distance.
    double target=std::clamp(1.05+1.7*gap*(1.0-0.55*elapsed),1.05,2.5);
    if(o.portfolio){
     bool switch_arm=portfolio_switch_due(capped,reclaimed_now,o.reclaim_reweight);
     if(switch_arm){arm=next_portfolio_arm(arm,trials,rewards);if(reclaimed_now)++r.reclaim_arm_switches;}
     double aim=std::clamp(target+bias[arm]*(1.0-0.4*elapsed),1.02,2.8);
     if(switch_arm)weight=aim;else if(improved||stalls>=2||std::abs(weight-aim)>=0.15)weight=std::clamp(0.45*weight+0.55*aim,1.0,4.0);
    }else if(capped){
     ++attempts;
     static constexpr double offsets[]={0.0,0.20,-0.10,0.35,-0.20,0.10};
     weight=std::clamp(target+offsets[attempts%6],1.02,2.6);
    }else if(improved||stalls>=2||std::abs(weight-target)>=0.15){
     weight=std::clamp(0.45*weight+0.55*target,1.0,4.0);
    }
   }
  }
  workspace.reset();reverse.reset();tail.reset();
  if(tracker){r.root_pattern_hits=tracker->hits;r.root_pattern_failure_hits=tracker->failure_hits;r.root_pattern_live_hits=tracker->shared_hits;r.root_pattern_live_writes=tracker->shared_writes;}
  if(o.polish_percent&&r.found&&!r.optimal&&Clock::now()<end){
   auto polish_start=Clock::now();
   BoundedPolisher polisher(b,h,o.nodes);
   // All solution lengths have the same parity as Manhattan distance.
   // Round a valid lower bound upward to that parity.
   int upper=int(r.path.size());
   if((upper-r.lower)&1)++r.lower;
   if(r.lower==upper)r.optimal=true;
   while(!r.optimal&&Clock::now()<end){
    int bound=o.polish_ascending?r.lower:upper-2;
    if(bound<r.lower)throw std::logic_error("invalid polish bound");
    auto status=polisher.run(bound,end);
    if(status==BoundedPolisher::Status::deadline)break;
    if(status==BoundedPolisher::Status::found){
     r.path=polisher.path();upper=int(r.path.size());++r.polish_improvements;
     if(upper<r.lower)throw std::logic_error("polish below certified lower");
    }else{
     // Exhaustion is a proof that no path at or below bound exists.
     r.lower=std::max(r.lower,bound+2);
    }
    if(r.lower>upper)throw std::logic_error("polish certificate mismatch");
    r.optimal=r.lower==upper;
   }
   r.polish_expanded=polisher.expanded();r.expanded+=r.polish_expanded;
   r.polish_hits=polisher.hits();r.peak_nodes=std::max(r.peak_nodes,polisher.records());
   r.polish_seconds=std::chrono::duration<double>(Clock::now()-polish_start).count();
   if(progress_enabled)search_progress(r.expanded,r.lower,int(r.path.size()),r.peak_nodes);
  }
  if(o.refine&&r.found&&!r.optimal&&Clock::now()<end){r.path=refine_path(b,r.path,end,r.expanded);if(r.lower>=int(r.path.size())){r.optimal=true;r.lower=r.path.size();}}
  r.seconds=std::chrono::duration<double>(Clock::now()-t).count();return r;
 }
 if(o.reuse && o.anytime && o.weight==0 && !o.focal){
  std::unique_ptr<AnytimeWorkspace> workspace;
  for(size_t i=0;i<weights.size();++i){
   auto now=Clock::now();if(now>=end)break;
   auto stop=i+1==weights.size()?end:now+(end-now)/int(weights.size()-i);
   if(!workspace)workspace=std::make_unique<AnytimeWorkspace>(b,h,o.nodes,o.incremental,o.compact);
   workspace->reweight(weights[i]);
   // At the last weight, continue after an incumbent until proof or budget.
   auto status=workspace->advance(stop,r);
   while(i+1==weights.size() && status==AnytimeWorkspace::Stop::goal && Clock::now()<stop)
    status=workspace->advance(stop,r);
   int upper=r.found?int(r.path.size()):INT_MAX;
   int lb=workspace->lower(upper);if(lb!=INT_MAX)r.lower=std::max(r.lower,lb);
   if(r.found&&r.lower>=upper){r.optimal=true;r.lower=upper;break;}
   if(status==AnytimeWorkspace::Stop::exhausted)break;
   // At the record cap, restart at the next weight; keep incumbent and certificate.
   if(status==AnytimeWorkspace::Stop::capacity)workspace.reset();
  }
  r.seconds=std::chrono::duration<double>(Clock::now()-t).count();return r;
 }
 for(size_t i=0;i<weights.size();i++){
  auto now=Clock::now();if(now>=end)break;auto stop=i+1==weights.size()?end:now+(end-now)/int(weights.size()-i);
  auto phase=weighted(b,h,weights[i],stop,o.nodes,r,o.focal,o.model,o.incremental);r.lower=std::max(r.lower,phase.lower);
  if(progress_enabled)search_progress(r.expanded,r.lower,r.found?int(r.path.size()):-1,r.peak_nodes);
  if(r.found&&r.lower>=int(r.path.size())){r.optimal=true;r.lower=r.path.size();break;}
  if(phase.exhausted&&r.found){r.optimal=true;r.lower=r.path.size();break;}
 }
 r.seconds=std::chrono::duration<double>(Clock::now()-t).count();return r;
}
inline Result solve(const Board& b,const Heuristic& h,const Options& o){
 if(o.residual_rank_model&&(!o.packed_records||!o.residual_rank_stride||o.residual_rank_model>2||o.grouped_potential_mode||!o.portfolio))throw std::invalid_argument("hard rank model requires packed portfolio and rank stride");
 if(o.grouped_potential_mode&&(!o.packed_records||o.grouped_potential_mode>2||o.potential_mode||o.packed_reclaim_percent||!o.portfolio))throw std::invalid_argument("grouped potential requires packed portfolio without reclaim");
 if(o.retired_g_bits&&(!o.packed_records||!o.packed_reclaim_percent||o.residual_rank_stride||(o.retired_g_bits!=20&&o.retired_g_bits!=22)))throw std::invalid_argument("retired cache requires plain packed ranked reclaim and 20 or 22 bits");
 if(!valid_warm_stall(o.post_weight_stall,o.post_weight_until,o.post_weight))throw std::invalid_argument("stall window requires positive fixed weight and cutoff greater than stall");
 if(!valid_post_window(o.post_weight,o.post_weight_until,o.seconds))throw std::invalid_argument("post weight window must be positive, below total budget and paired with post weight");
 if(!valid_post_weight(o.post_weight)||(o.post_weight>0&&(!o.packed_records||!o.portfolio||!o.packed_reclaim_single_pass||!o.packed_reclaim_percent||o.grouped_potential_mode||o.reclaim_reweight||o.residual_rank_stride||o.retired_g_bits)))throw std::invalid_argument("post weight requires plain packed single-pass portfolio, weight 1..4");
 if(o.wide_records&&(!o.packed_records||o.packed_index!=2||!o.packed_reclaim_single_pass||!o.packed_reclaim_percent||o.retired_g_bits||o.residual_rank_stride||o.grouped_potential_mode||o.reclaim_reweight))throw std::invalid_argument("wide records require plain dense single-pass ranked reclaim");
 if(o.reclaim_reweight&&(!o.portfolio||!o.packed_records||!o.packed_reclaim_percent||!o.packed_reclaim_single_pass||o.retired_g_bits||o.residual_rank_stride))throw std::invalid_argument("reclaim reweight requires plain single-pass packed portfolio");
 if(o.packed_reclaim_single_pass&&(!o.packed_records||!o.packed_reclaim_percent))throw std::invalid_argument("single-pass rebuild requires ranked reclaim");
 if(o.packed_reclaim_percent&&(!o.packed_records||o.packed_reclaim_percent>99||o.reclaim_open))throw std::invalid_argument("ranked reclaim requires packed records and percent 1..99");
 if(o.packed_index&&(!o.packed_records||o.packed_index>2))throw std::invalid_argument("packed index requires packed records mode 1 or 2");
 if(o.packed_records){
  if(!o.adaptive||!o.anytime||o.weight!=0||o.focal||!o.compact||!o.fast_state||!o.bucket_lower||!o.grouped_open||!o.reserve_records||o.nodes>(o.wide_records?48000000u:32000000u)||o.root_pattern_percent||o.fingerprint_index||o.dual_lazy_window>=0||o.reclaim_open||o.reverse_percent||o.perimeter_depth||o.potential_mode||(o.residual_rank_stride&&!o.residual_rank_model)||o.restart_bound_window||o.threshold_look_depth||o.refine||o.opportunistic||o.polish_percent||o.stitch||o.stall_restart||o.portfolio_epoch_ms)
   throw std::invalid_argument("packed records require reserved standard compact grouped forward search within capacity");
  if(o.wide_records)return solve_impl<true,true>(b,h,o);
  return solve_impl<true>(b,h,o);
 }
 return solve_impl<false>(b,h,o);
}
}
