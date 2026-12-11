"use strict";
const $=id=>document.getElementById(id),goal=Array.from({length:25},(_,i)=>i);
let board=[...goal],original=[...goal],frames=[],step=0,timer=null,busy=false,profiles=[],cases=[],reference=null,inputName="직접 입력";
let benchmarks=[],recommended=null,beamAvailable=false;
const beamStrategies=["beam","ranktie","rankglobal"],packedStrategies=["packed32","dense32","reclaim20","single20","warm2"];
const metric=(n,digits=2,suffix="")=>n==null?"–":Number(n).toFixed(digits)+suffix;
const modelSource=r=>r.run?"https://github.com/Neogr1/24-Puzzle/actions/runs/"+r.run:"https://github.com/Neogr1/24-Puzzle/blob/main/benchmarks/"+r.source;
const modelMetric=r=>r.mean!=null?metric(r.mean,2,"%"):r.extra!=null?metric(r.extra,3,"수 초과"):metric(r.mean_length,2,"수");
const modelKind=r=>({recommended:"5초 검증 추천",candidate:"연구 후보",experimental:"실험",research:"연구",historical:"기존"}[r.kind]||"");
let pollToken=0;
let solutionPath=null,copyGeneration=0;
const number=x=>Number(x).toLocaleString("ko-KR");
function neighbor(z,m){let p=z+({L:-1,R:1,U:-5,D:5}[m]);return p>=0&&p<25&&(!"LR".includes(m)||Math.floor(p/5)===Math.floor(z/5))?p:-1}
function solvable(b){if(b.length!==25||new Set(b).size!==25||b.some(t=>!Number.isInteger(t)||t<0||t>24))return false;let inv=0;for(let i=0;i<25;i++)for(let j=i+1;j<25;j++)if(b[i]!==24&&b[j]!==24&&b[i]>b[j])inv++;return inv%2===0}
function display(t){return t===24?0:t+1}
function syncInput(){const b=$("encoding").value==="native"?original:original.map(display);$("scramble").value=Array.from({length:5},(_,i)=>b.slice(i*5,i*5+5).join(" ")).join("\n")}
function stop(){if(timer!==null)clearInterval(timer);timer=null;$("play").textContent="재생"}
function render(){const box=$("board");box.replaceChildren();const z=board.indexOf(24);board.forEach((t,i)=>{let el=document.createElement("button");el.className="tile"+(t===24?" blank":t===i?" correct":"");el.textContent=t===24?"":String(t+1);el.setAttribute("aria-label",t===24?"빈칸":"타일 "+(t+1));el.disabled=busy||step>0||t===24||!["L","R","U","D"].some(m=>neighbor(z,m)===i);el.addEventListener("click",()=>{let b=[...board];[b[z],b[i]]=[b[i],b[z]];setBoard(b)});box.append(el)});$("validity").textContent=solvable(original)?"풀이 가능":"풀이 불가능";$("step").textContent=step+" / "+Math.max(0,frames.length-1);$("seek").max=Math.max(0,frames.length-1);$("seek").value=step;for(const id of ["seek","play","back","next","restore"])$(id).disabled=busy||frames.length===0;$("copy-path").disabled=busy||solutionPath===null;for(const el of $("path").querySelectorAll(".path-move")){const n=Number(el.dataset.step);el.classList.toggle("done",n<=step);el.classList.toggle("current",n===step);el.disabled=busy||!frames.length}}
function clearResult(){solutionPath=null;++copyGeneration;$("copy-path").disabled=true;$("copy-status").textContent="";$("copy-manual").hidden=true;$("copy-manual").value="";for(const id of ["length","lower","error","time","expanded","wall"])$(id).textContent="–";$("path").replaceChildren();$("proof").textContent=""}
function setBoard(b,ref=null,name="직접 입력"){stop();if(!solvable(b)){message("잘못된 배열 또는 풀이 불가능한 보드입니다.");return}board=[...b];original=[...b];frames=[];step=0;reference=ref;inputName=name;syncInput();clearResult();$("progress-panel").hidden=true;$("reference").textContent=ref===null?"알려진 최적해 없음":name+" · 기준 최적해 "+ref+"회";render();message("")}
function message(s){$("status").textContent=s}
function shuffle(){let b=[...goal];for(let i=24;i>0;i--){let j=Math.floor(Math.random()*(i+1));[b[i],b[j]]=[b[j],b[i]]}if(!solvable(b)){let i=b.indexOf(0),j=b.indexOf(1);[b[i],b[j]]=[b[j],b[i]]}return b}
function walk(n){let b=[...goal],z=24,last="";const opposite={L:"R",R:"L",U:"D",D:"U"};for(let i=0;i<n;i++){let ms=["L","R","U","D"].filter(m=>m!==opposite[last]&&neighbor(z,m)>=0);let m=ms[Math.floor(Math.random()*ms.length)],p=neighbor(z,m);[b[z],b[p]]=[b[p],b[z]];z=p;last=m}return b}
async function api(path,body){let r=await fetch(path,body===undefined?{}:{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)});let d=await r.json();if(!r.ok)throw Error(d.error||"Request failed");return d}
function applyPreset(id){
  const r=benchmarks.find(b=>b.id===id);
  if(r){$("profile").value=r.profile;$("strategy").value=r.strategy;$("nodes").value=String(r.nodes);$("seconds").value=String(r.seconds)}
  else if(id==="quick"){$("profile").value=profiles.find(p=>p.id==="balanced"&&p.ready)?"balanced":"light";$("strategy").value="adaptive";$("nodes").value="1000000";$("seconds").value="10"}
  if(r){$("bench-suite").value=r.suite;$("bench-budget").value=String(r.seconds);renderBench()}
  $("preset").value=id;profileState();
}
function showModel(){
  const r=benchmarks.find(b=>b.id===$("preset").value),el=$("model-detail");el.replaceChildren();
  if(!r){el.textContent=$("preset").value==="quick"?"준비된 소형 PDB 또는 Linear Conflict로 바로 실행합니다. 비교 가능한 전체 벤치마크 없음.":"사용자 지정 설정 · 저장된 벤치마크와 직접 대응하지 않습니다.";return}
  const title=document.createElement("strong");title.textContent=(r.id===recommended.id?"추천 · ":"")+r.label;
  const desc=document.createElement("div");desc.textContent=r.suite+" · "+r.seconds+"초 제한 · "+modelKind(r)+" · "+modelMetric(r)+" · 평균 "+metric(r.time,3,"초")+" · RSS "+metric(r.rss,0," MiB");
  const a=document.createElement("a");a.href=modelSource(r);a.textContent=r.run?"실측 출처 #"+r.run:"실측 CSV";a.target="_blank";a.rel="noopener";
  el.append(title,desc,a);
}
function renderBench(){
  const table=$("benchmark-models");table.replaceChildren();
  const rows=benchmarks.filter(r=>r.suite===$("bench-suite").value&&r.seconds===Number($("bench-budget").value)).sort((a,b)=>(a.extra??a.mean??a.mean_length??Infinity)-(b.extra??b.mean??b.mean_length??Infinity)||a.time-b.time);
  for(const r of rows){const tr=document.createElement("tr");if(r.id===recommended.id)tr.className="recommended";
    const label=document.createElement("td"),a=document.createElement("a"),small=document.createElement("small");label.textContent=r.label+" · "+modelKind(r);a.href=modelSource(r);a.textContent=r.run?"#"+r.run:"CSV";a.target="_blank";a.rel="noopener";small.append(a);label.append(small);tr.append(label);
    for(const v of [metric(r.mean,2,"%"),metric(r.extra,3),metric(r.worst,0),metric(r.mean_length,2),r.exact==null?"–":r.exact+"/"+r.cases,metric(r.time,3,"s"),metric(r.rss,0," MiB"),r.nodes?number(r.nodes):"자동 폭"]){const td=document.createElement("td");td.textContent=v;tr.append(td)}
    const td=document.createElement("td"),btn=document.createElement("button");btn.textContent="선택";btn.disabled=busy;btn.onclick=()=>{applyPreset(r.id);$("preset").focus();$("preset").scrollIntoView({block:"center",behavior:"smooth"})};td.append(btn);tr.append(td);table.append(tr)
  }
}
function profileState(){
  const p=profiles.find(p=>p.id===$("profile").value),strategy=$("strategy").value;
  const beam=beamStrategies.includes(strategy),packed=packedStrategies.includes(strategy);
  for(const o of $("strategy").options)if(beamStrategies.includes(o.value))o.disabled=!beamAvailable;
  for(const o of $("nodes").options)o.disabled=beam?o.value!=="0":o.value==="0"||(!packed&&Number(o.value)>8000000);
  if(beam)$("nodes").value="0";else if(!$("nodes").value||Number($("nodes").value)===0||(!packed&&Number($("nodes").value)>8000000))$("nodes").value=packed?"32000000":"5000000";
  $("nodes").disabled=busy||beam;
  const invalid=(beam||packed)&&p?.id!=="component"?"Component Zero 프로필을 선택하세요":beam&&!beamAvailable?"Beam 실행 파일 빌드 필요":strategy==="warm2"&&Number($("seconds").value)<=2?"Warm2는 2초 초과 필요":"";
  $("ready").textContent=invalid||(p?.ready?"준비됨":p?"미생성 그룹 "+p.missing+"개":"");
  $("prepare").disabled=busy||!p||p.ready;$("solve").disabled=busy||!p?.ready||!!invalid;$("prepare-note").hidden=!!p?.ready;showModel()
}
async function refresh(){let d=await api("/api/config");profiles=d.profiles;benchmarks=d.benchmarks;recommended=d.recommended;beamAvailable=!!d.beam_available;
 if($("profile").options.length===0){for(const p of profiles){let o=document.createElement("option");o.value=p.id;o.textContent=p.label;$("profile").append(o)}
 const choices=[{id:recommended.id,label:"추천 · "+recommended.label+" · "+recommended.seconds+"초 · "+modelMetric(recommended)},{id:"quick",label:"빠른 시작 · 소형 PDB"},{id:"custom",label:"직접 설정"},...benchmarks.filter(r=>r.id!==recommended.id).sort((a,b)=>(b.kind!=="historical")-(a.kind!=="historical")||b.seconds-a.seconds||a.suite.localeCompare(b.suite)||a.label.localeCompare(b.label)).map(r=>({id:r.id,label:modelKind(r)+" · "+r.label+" · "+r.seconds+"초 · "+r.suite+" · "+modelMetric(r)}))];
 for(const c of choices){let o=document.createElement("option");o.value=c.id;o.textContent=c.label;$("preset").append(o)}applyPreset(recommended.id)
 }
 profileState();renderBench()}
function lock(on){busy=on;for(const id of ["reset","random","walk","apply","encoding","scramble","dataset","case","loadcase","profile","strategy","seconds","nodes","preset","bench-suite","bench-budget"])$(id).disabled=on;profileState();renderBench();render()}
async function loadCases(){const selected=$("dataset").value;const result=await api("/api/cases/"+selected);if(selected!==$("dataset").value)return;cases=result;$("case").replaceChildren();for(const c of cases){const o=document.createElement("option");o.value=c.id;o.textContent="#"+c.id+(c.optimal==null?" (최적해 미확인)":" ("+c.optimal+"회)");$("case").append(o)}}
function setStep(n){if(!frames.length)return;step=Math.max(0,Math.min(frames.length-1,n));board=[...frames[step]];render()}
function formatSolution(path){
  if(typeof path!=="string"||!/^[LRUD]*$/.test(path))throw Error("잘못된 풀이 경로");
  return path.length+"-"+(path.match(/.{1,5}/g)||[]).join(" ");
}
function legacyCopy(text){
  const previous=document.activeElement,buffer=document.createElement("textarea");
  buffer.className="copy-buffer";buffer.value=text;buffer.readOnly=true;buffer.tabIndex=-1;
  document.body.append(buffer);
  try{buffer.focus();buffer.select();buffer.setSelectionRange(0,text.length);return typeof document.execCommand==="function"&&document.execCommand("copy")}
  catch(e){return false}
  finally{buffer.remove();if(previous&&typeof previous.focus==="function")previous.focus()}
}
async function copySolution(){
  if(busy||solutionPath===null)return;
  const generation=++copyGeneration,text=formatSolution(solutionPath);
  $("copy-status").textContent="";$("copy-manual").hidden=true;$("copy-manual").value="";
  let copied=false;
  // Clipboard API requires a secure context; private LAN HTTP uses the synchronous fallback.
  if(navigator.clipboard&&typeof navigator.clipboard.writeText==="function"){
    try{await navigator.clipboard.writeText(text);copied=true}catch(e){/* fall back */}
  }
  if(generation!==copyGeneration)return;
  if(!copied)copied=legacyCopy(text);
  if(copied){$("copy-status").textContent="풀이 복사 완료";return}
  const manual=$("copy-manual");manual.value=text;manual.hidden=false;manual.focus();manual.select();
  $("copy-status").textContent="자동 복사가 제한되었습니다. 선택된 텍스트를 직접 복사하세요.";
}
function showPath(path){
  const box=$("path");box.replaceChildren();
  const arrows={L:"←",R:"→",U:"↑",D:"↓"};
  for(let i=0;i<path.length;i+=5){
    const group=document.createElement("div");group.className="path-group";
    const range=document.createElement("span");range.className="path-range";range.textContent=(i+1)+"–"+Math.min(i+5,path.length);group.append(range);
    for(let j=i;j<Math.min(i+5,path.length);j++){
      const button=document.createElement("button");button.className="path-move";button.dataset.step=j+1;
      button.textContent=path[j];button.title=(j+1)+"회: "+arrows[path[j]];button.setAttribute("aria-label",button.title);
      button.onclick=()=>{stop();setStep(j+1)};group.append(button);
    }box.append(group)
  }
}
const phaseNames={preparing:"PDB 구축",loading:"PDB 로딩",searching:"탐색",finalizing:"결과 검증"};
const stepNames={starting:"시작 준비",allocate:"테이블 메모리 할당",bfs:"거리 테이블 생성 (BFS)",bfs_done:"거리 생성 완료",sort_overrides:"Zero-Aware 레코드 정렬 및 인덱스 구축",base_write:"기본 PDB 저장",zero_write:"Zero-Aware 압축 저장",verify_archive:"저장 데이터 재검증",base_read:"기본 PDB 파일 읽기",base_decode:"압축 거리 복원",zero_read:"Zero-Aware 파일 읽기",zero_index:"희소 인덱스 구축",direct_index:"직접 조회 인덱스 구축",pack_residual:"3bit 런타임 테이블 구성",group_done:"그룹 로딩 완료",expand:"해 탐색 및 개선",verify_result:"해 경로 검증"};
const secs=x=>Number(x||0).toFixed(1)+"초";
function renderProgress(s){
  if(!s||s.state==="idle")return;
  const panel=$("progress-panel");panel.hidden=false;
  const phase=phaseNames[s.phase]||s.phase,m=s.metrics||{},done=s.state==="done",failed=s.state==="failed";
  $("progress-title").textContent=done?"작업 완료":failed?"작업 실패":phase;
  $("progress-elapsed").textContent=secs(s.elapsed);
  $("progress-detail").textContent=(s.detail?s.detail+" · ":"")+(stepNames[s.step]||s.step)+" · 단계 "+secs(s.step_elapsed);
  const bar=$("progress-bar"),counts=[];
  bar.removeAttribute("value");bar.max=1;
  if(s.groups_total>0)counts.push("PDB 그룹 "+s.groups_done+" / "+s.groups_total);
  if(s.phase==="preparing"&&m.entries>0){
    counts.push("순열 거리 확보 "+number(m.filled)+" / "+number(m.entries)+" ("+(100*m.filled/m.entries).toFixed(1)+"%)");
    if(m.depth!==undefined)counts.push("BFS 깊이 "+m.depth);
    if(m.layer_total>0)counts.push("현재 계층 "+number(m.layer_done)+" / "+number(m.layer_total));
    bar.value=m.filled/m.entries;
    counts.push("순열 확보율이며 Zero-Aware 전체 완료율은 아님");
  }else if(s.phase==="loading"&&s.groups_total>0){bar.value=s.groups_done/s.groups_total}
  else if(s.phase==="searching"&&m.budget_ms>0){
    bar.value=Math.min(1,(s.phase_elapsed||0)*1000/m.budget_ms);
    counts.push("탐색 시간 예산 "+secs(s.phase_elapsed)+" / "+secs(m.budget_ms/1000));
  }
  if(done)bar.value=1;
  if(failed)bar.hidden=true;else bar.hidden=false;
  $("progress-count").textContent=counts.join(" · ");
  const timings=$("progress-timings");timings.replaceChildren();
  for(const key of ["preparing","loading","searching","finalizing"]){
    if(s.timings?.[key]===undefined)continue;
    const el=document.createElement("div"),label=document.createElement("span"),value=document.createElement("strong");
    label.textContent=phaseNames[key];value.textContent=secs(key==="searching"&&m.search_ms!==undefined?m.search_ms/1000:s.timings[key]);el.append(label,value);timings.append(el);
  }
  const stats=$("progress-stats");stats.replaceChildren();
  for(const [label,value] of [["확장 노드",m.expanded],["현재 최선 해",m.incumbent],["최적해 하한",m.lower],["최대 레코드",m.peak_nodes]]){
    if(value===undefined||value<0)continue;
    const el=document.createElement("div"),name=document.createElement("span"),v=document.createElement("strong");name.textContent=label;v.textContent=number(value);el.append(name,v);stats.append(el);
  }
}
function startProgress(text){
  const token=++pollToken;
  $("progress-panel").hidden=false;$("progress-title").textContent=text;$("progress-elapsed").textContent="0.0초";
  $("progress-detail").textContent="네이티브 솔버 시작 준비";$("progress-count").textContent="";
  $("progress-timings").replaceChildren();$("progress-stats").replaceChildren();$("progress-bar").hidden=false;$("progress-bar").removeAttribute("value");
  async function poll(){
    if(token!==pollToken)return;
    try{const s=await api("/api/status");if(token!==pollToken)return;if(s.state==="preparing"||s.state==="solving")renderProgress(s)}catch(e){/* next poll retries */}
    if(token===pollToken)setTimeout(poll,400);
  }setTimeout(poll,150);return token;
}
function endProgress(token,s){if(token!==pollToken)return;++pollToken;if(s)renderProgress(s)}
async function failProgress(token){try{const s=await api("/api/status");endProgress(token,s.state==="failed"?s:null)}catch(e){endProgress(token,null)}$("progress-title").textContent="작업 실패";$("progress-bar").hidden=true}
function buildFrames(path){let b=[...original],z=b.indexOf(24);frames=[[...b]];for(const m of path){let p=neighbor(z,m);if(p<0)throw Error("잘못된 풀이 경로");[b[z],b[p]]=[b[p],b[z]];z=p;frames.push([...b])}if(b.some((t,i)=>t!==i))throw Error("목표 상태 불일치");solutionPath=path;showPath(path);setStep(0)}
function errorText(r){if(!r.found)return "–";if(reference!==null)return (100*(r.length/reference-1)).toFixed(2)+"% 실제";if(r.optimal)return "0% 증명";if(r.lower>0)return "≤"+(100*(r.length/r.lower-1)).toFixed(2)+"%";return "–"}
function history(r){let tr=document.createElement("tr");for(const v of [inputName,profiles.find(p=>p.id===r.profile)?.label+" / "+r.strategy,r.found?r.length:"미해결",r.lower,errorText(r),r.seconds.toFixed(3)+"s",number(r.expanded)]){let td=document.createElement("td");td.textContent=v;tr.append(td)}$("history").prepend(tr)}
$("reset").onclick=()=>setBoard(goal);$("random").onclick=()=>setBoard(shuffle(),null,"완전 무작위");$("walk").onclick=()=>setBoard(walk(80),null,"80회 스크램블");$("encoding").onchange=syncInput;
$("apply").onclick=()=>{let t=$("scramble").value.trim().split(/[\s,;]+/);if(t.some(x=>!/^\d+$/.test(x))){message("숫자 25개를 입력하세요.");return}let b=t.map(Number);if(b.length!==25||b.some(x=>!Number.isInteger(x)||x<0||x>24)){message("0~24의 숫자 25개를 중복 없이 입력하세요.");return}if($("encoding").value==="display")b=b.map(x=>x===0?24:x-1);setBoard(b)};
$("dataset").onchange=()=>loadCases().catch(e=>message(e.message));$("loadcase").onclick=()=>{let c=cases.find(c=>String(c.id)===$("case").value);if(c)setBoard(c.board,c.optimal,$("dataset").value+" #"+c.id)};
$("preset").onchange=()=>applyPreset($("preset").value);$("bench-suite").onchange=renderBench;$("bench-budget").onchange=renderBench;for(const id of ["profile","strategy","seconds","nodes"])$(id).onchange=()=>{$("preset").value="custom";profileState()};$("prepare").onclick=async()=>{lock(true);message("PDB 준비 중…");const token=startProgress("PDB 구축");try{const r=await api("/api/prepare",{profile:$("profile").value});endProgress(token,r.progress);await refresh();message("PDB 준비 완료")}catch(e){await failProgress(token);message(e.message)}finally{lock(false)}};
$("solve").onclick=async()=>{stop();frames=[];step=0;board=[...original];clearResult();lock(true);message("솔버 실행 중");const token=startProgress("PDB 로딩");try{let r=await api("/api/solve",{board:original,profile:$("profile").value,strategy:$("strategy").value,seconds:Number($("seconds").value),nodes:Number($("nodes").value)});$("length").textContent=r.found?r.length+"회":"미해결";$("lower").textContent=r.lower+"회";$("error").textContent=errorText(r);$("time").textContent=r.seconds.toFixed(3)+"s";$("wall").textContent=r.wall_seconds.toFixed(3)+"s";$("expanded").textContent=number(r.expanded);$("proof").textContent=r.optimal?"최적성 증명 완료":r.found?"시간 제한 내 최선의 해":"제한 내 해를 찾지 못했습니다.";history(r);if(r.found)buildFrames(r.path);endProgress(token,r.progress);message("탐색 완료")}catch(e){await failProgress(token);message(e.message)}finally{lock(false)}};
$("copy-path").onclick=copySolution;
$("seek").oninput=()=>{stop();setStep(Number($("seek").value))};$("back").onclick=()=>{stop();setStep(step-1)};$("next").onclick=()=>{stop();setStep(step+1)};$("restore").onclick=()=>{stop();setStep(0)};$("play").onclick=()=>{if(timer!==null){stop();return}if(step===frames.length-1)setStep(0);$("play").textContent="일시정지";timer=setInterval(()=>{if(step>=frames.length-1){stop();return}setStep(step+1)},180)};$("clear").onclick=()=>$("history").replaceChildren();
setBoard(walk(30),null,"30회 스크램블");Promise.all([refresh(),loadCases()]).catch(e=>message(e.message));
