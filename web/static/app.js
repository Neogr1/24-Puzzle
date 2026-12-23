"use strict";
const $=id=>document.getElementById(id),goal=Array.from({length:25},(_,i)=>i);
let board=[...goal],original=[...goal],frames=[],step=0,timer=null,busy=false,profiles=[],cases=[],reference=null,inputName="직접 입력";
let benchmarks=[],recommended=null,beamAvailable=false,modelChoices=[],selectedModel=null,comparisonSuite="deepcubea496";
const beamStrategies=["beam","ranktie","rankglobal","rankv2","cutoff4","mix3"],packedStrategies=["packed32","dense32","reclaim20","single20","warm2"];
const modelSource=r=>r.run?"https://github.com/Neogr1/24-Puzzle/actions/runs/"+r.run:"https://github.com/Neogr1/24-Puzzle/blob/main/benchmarks/"+r.source;
// A model is an executable configuration, not a historical benchmark row.
const configKey=r=>[r.profile,r.strategy,r.nodes].join("|");
const suiteNames={deepcubea496:"DeepCubeA496 (496문제)",korf50:"Korf50 (50문제)",deepcubea100:"DeepCubeA100 (100문제)",own_uniform100:"OwnUniform100 (100문제, 최적해 미확인)"};
const strategyInfo={
  early33:["Early 33","5초 고정 · 양방향 탐색. 공개 496개와 Korf 50개에서 3회 모두 최적 길이와 일치했습니다. 별도 무작위 순열은 비교 최단 경로와 227/240개 일치했습니다."],
  warm2:["Warm2","첫 해를 찾은 뒤 짧은 해를 집중 탐색합니다."],
  mix3:["Mix3 Beam","Cutoff4와 3.125% 우회 슬롯 탐색을 교대합니다. 공개496 평균 초과 0.673수, 최대 4수의 저메모리 후보입니다."],
  cutoff4:["Cutoff4 Beam","연쇄 정렬 가능성을 선택 경계에서 평가합니다. 공개496에서 Rank v2보다 평균 해가 짧았던 저메모리 후보입니다."],
  rankv2:["Rank v2 Beam","11개 특징으로 후보 순위를 판단합니다. 기존 Rank-Tie보다 짧은 해를 찾고 메모리 사용량이 적은 대안입니다."],
  ranktie:["Rank-Tie Beam","5개 특징을 사용하는 이전 학습 기반 비교 모델입니다."],
  beam:["Pure Beam","깊이마다 유망한 후보만 유지하는 가벼운 탐색입니다."],
  rankglobal:["Rank-Global Beam","학습 점수와 하한을 결합하는 비교 실험입니다."],
  single20:["Single20","탐색 기록을 한 번의 순회로 회수하는 A* 계열입니다."],
  reclaim20:["Dense + Reclaim20","탐색 기록을 회수해 메모리를 재사용합니다."],
  dense32:["Dense","압축 기록과 밀집 상태 인덱스를 사용합니다."],
  packed32:["Packed","압축된 탐색 기록을 사용하는 모델입니다."],
  grouped:["Grouped OPEN","같은 탐색 점수의 상태를 묶어 관리합니다."]
};
const modernOrder=["early33","warm2","mix3","cutoff4","rankv2","ranktie","beam","single20","reclaim20","dense32","packed32","rankglobal"];
const groupLabel=m=>m.key===configKey(recommended||{})?"기본 추천":m.strategy==="mix3"?"저메모리 후보":m.modern?"실험·비교용":"이전 비교용";
const kindRank=m=>m.key===configKey(recommended||{})?-1:modernOrder.includes(m.strategy)?modernOrder.indexOf(m.strategy):100;
function collectModels(rows){
  const groups=new Map();
  for(const r of rows){
    if(!groups.has(configKey(r)))groups.set(configKey(r),[]);
    groups.get(configKey(r)).push(r)
  }
  return [...groups].map(([key,results])=>{
    const r=[...results].sort((a,b)=>(b.run||0)-(a.run||0))[0],info=strategyInfo[r.strategy],modern=modernOrder.includes(r.strategy);
    const name=modern?(info?.[0]||r.label):r.label.replace(/ · \d+M$/,"");
    return {key,profile:r.profile,strategy:r.strategy,nodes:r.nodes,name,modern,description:info?.[1]||"이전 탐색 구성과 비교하기 위한 설정입니다.",results}
  }).sort((a,b)=>kindRank(a)-kindRank(b)||a.name.localeCompare(b.name)||a.nodes-b.nodes||a.key.localeCompare(b.key));
}
function measured(model,suite,seconds){
  if(!model)return null;
  const rows=model.results.filter(r=>r.suite===suite&&Number(r.seconds)===Number(seconds));
  return rows.sort((a,b)=>(b.run||0)-(a.run||0)||a.id.localeCompare(b.id))[0]||null;
}
const exactRate=r=>r&&r.exact!=null&&r.cases>0?100*r.exact/r.cases:null;
const knownSuite=s=>s!=="own_uniform100";
function qualityValue(r,suite){return !r?null:knownSuite(suite)?r.extra??null:r.mean_length??null}
function compareModels(a,b,suite,seconds,sort){
  const ar=measured(a,suite,seconds),br=measured(b,suite,seconds);
  const by=(x,y)=>x==null&&y==null?0:x==null?1:y==null?-1:x-y;
  let order=0;
  if(sort==="quality")order=knownSuite(suite)?by(exactRate(ar)==null?null:-exactRate(ar),exactRate(br)==null?null:-exactRate(br))||by(qualityValue(ar,suite),qualityValue(br,suite)):by(qualityValue(ar,suite),qualityValue(br,suite));
  if(sort==="time")order=by(ar?.time,br?.time);
  if(sort==="memory")order=by(ar?.rss,br?.rss);
  if(sort==="name")order=a.name.localeCompare(b.name);
  return order||kindRank(a)-kindRank(b)||a.name.localeCompare(b.name)||a.nodes-b.nodes||a.key.localeCompare(b.key)
}
const valueText=(v,d,suffix="")=>v==null||!Number.isFinite(Number(v))?"미측정":Number(v).toFixed(d)+suffix;
function element(tag,cls,content){const e=document.createElement(tag);if(cls)e.className=cls;if(content!==undefined)e.textContent=content;return e}
function modelTitle(m){return m.name+(m.nodes?" · "+number(m.nodes/10000)+"만 레코드":" · 자동 폭")}
function profileLabel(id){return profiles.find(p=>p.id===id)?.label||id}
function selectModel(key,budget,suite){
  if(busy)return;
  comparisonSuite=suite||comparisonSuite;
  if(key==="quick"){
    $("profile").value=profiles.find(p=>p.id==="balanced"&&p.ready)?"balanced":"light";
    $("strategy").value="adaptive";$("nodes").value="1000000";$("seconds").value="10";
  }else{
    const m=modelChoices.find(m=>m.key===key);if(!m)return;
    $("profile").value=m.profile;$("strategy").value=m.strategy;$("nodes").value=String(m.nodes);
    $("seconds").value=String(m.strategy==="warm2"&&Number(budget)<=2?5:budget);
  }
  profileState();
}
function quickConfig(){return ["light","balanced"].includes($("profile").value)&&$("strategy").value==="adaptive"&&Number($("nodes").value)===1000000}
function currentModel(){return modelChoices.find(m=>m.key===configKey({profile:$("profile").value,strategy:$("strategy").value,nodes:Number($("nodes").value)}))||null}
function showModel(){
  const el=$("model-detail");el.replaceChildren();
  const m=currentModel();selectedModel=m;
  const budget=Number($("seconds").value),r=measured(m,comparisonSuite,budget);
  const head=element("div","selected-model-title");
  head.append(element("strong","",m?modelTitle(m):quickConfig()?"빠른 시작":"직접 설정"));
  if(m)head.append(element("span","model-kind",groupLabel(m)));
  el.append(head,element("p","model-description",m?m.description:quickConfig()?"준비된 소형 PDB 또는 Linear Conflict로 바로 실행할 수 있습니다.":"고급 설정에서 휴리스틱과 탐색 전략을 직접 구성한 설정입니다."));
  el.append(element("div","selected-config",profileLabel($("profile").value)+" · "+budget+"초 제한"));
  if(!m||!r){el.append(element("p","measurement-note",m?(suiteNames[comparisonSuite]||comparisonSuite)+" · 이 시간 제한의 실측 기록 없음":"이 설정의 실측 비교 기록이 없습니다."));return}
  const context=element("div","measurement-context",(suiteNames[comparisonSuite]||comparisonSuite)+" · "+r.seconds+"초 제한 실측"+(r.repeats?" · "+r.repeats+"회 평균":""));
  const link=element("a","","출처");link.href=modelSource(r);link.target="_blank";link.rel="noopener noreferrer";context.append(link);el.append(context);
  const grid=element("div","model-metrics");
  const metrics=knownSuite(comparisonSuite)?
    [["최적해 일치율",valueText(exactRate(r),1,"%")],["평균 초과 이동",valueText(r.extra,2,"수")],["평균 오차율",valueText(r.mean,2,"%")],["최대 초과 이동",valueText(r.worst,0,"수")]]:
    [["평균 해 길이",valueText(r.mean_length,2,"수")],["해결률",valueText(r.cases?100*r.solved/r.cases:null,1,"%")]];
  metrics.push(["평균 탐색 시간",valueText(r.time,2,"초")],["최대 메모리",valueText(r.rss,0," MiB")]);
  for(const [label,value] of metrics){const cell=element("div","");cell.append(element("span","",label),element("strong","",value));grid.append(cell)}
  el.append(grid);
}
function renderModelPicker(){
  const suite=$("model-suite").value,budget=Number($("model-budget").value),sort=$("model-sort").value;
  const known=knownSuite(suite);
  const models=modelChoices.filter(m=>(m.strategy!=="early33"||budget===5)&&($("show-legacy").checked||m.modern||m.key===configKey(recommended||{}))).sort((a,b)=>compareModels(a,b,suite,budget,sort));
  $("model-count").textContent=models.length+"개 모델 · 실측 "+models.filter(m=>measured(m,suite,budget)).length+"개";
  $("comparison-note").textContent=known?"정답 길이를 아는 문제 세트입니다. 최적해 일치율은 높을수록, 초과 이동과 오차율은 낮을수록 좋습니다. 다른 시간·문제 세트의 수치는 표시하지 않습니다.":"최적해 미확인 문제 세트입니다. 평균 해 길이는 같은 입력끼리만 비교합니다. 최적해 일치율과 오차율은 계산하지 않습니다.";
  const headings=known?["모델","최적해 일치율 ↑","평균 초과 이동 ↓","평균 오차율 ↓","평균 탐색 시간","최대 메모리","선택"]:["모델","평균 해 길이 ↓","해결률 ↑","평균 탐색 시간","최대 메모리","선택"];
  const header=element("tr");for(const name of headings){const th=element("th","",name);th.scope="col";header.append(th)}$("model-columns").replaceChildren(header);
  const table=$("model-rows");table.replaceChildren();
  for(const m of models){
    const r=measured(m,suite,budget),tr=element("tr",m.key===currentModel()?.key?"selected-row":"");
    const td=element("td","model-name-cell");
    td.append(element("strong","",modelTitle(m)),element("span","model-kind",groupLabel(m)),element("small","",profileLabel(m.profile)),element("small","",m.description));
    if(r){const a=element("a","model-source","실측 출처");a.href=modelSource(r);a.target="_blank";a.rel="noopener noreferrer";td.append(a)}
    tr.append(td);
    const cells=known?[valueText(exactRate(r),1,"%"),valueText(r?.extra,2,"수"),valueText(r?.mean,2,"%")]:[valueText(r?.mean_length,2,"수"),valueText(r&&r.cases?100*r.solved/r.cases:null,1,"%")];
    cells.push(valueText(r?.time,2,"초"),valueText(r?.rss,0," MiB"));
    for(const [i,v] of cells.entries()){const cell=element("td","numeric "+(v==="미측정"?"unmeasured":""),v);cell.dataset.label=headings[i+1].replace(/ [↑↓]$/,"");tr.append(cell)}
    const action=element("td","model-action"),selected=m.key===currentModel()?.key&&Number($("seconds").value)===budget;
    const btn=element("button",selected?"selected-choice":"",""+(selected?"선택됨":"선택"));btn.type="button";btn.disabled=busy;btn.setAttribute("aria-label",modelTitle(m)+" "+budget+"초 선택");btn.onclick=()=>{selectModel(m.key,budget,suite);$("model-dialog").close()};action.append(btn);tr.append(action);table.append(tr)
  }
}
let pollToken=0;
let solutionPath=null,copyGeneration=0;
const number=x=>Number(x).toLocaleString("ko-KR");
function neighbor(z,m){let p=z+({L:-1,R:1,U:-5,D:5}[m]);return p>=0&&p<25&&(!"LR".includes(m)||Math.floor(p/5)===Math.floor(z/5))?p:-1}
function solvable(b){if(b.length!==25||new Set(b).size!==25||b.some(t=>!Number.isInteger(t)||t<0||t>24))return false;let inv=0;for(let i=0;i<25;i++)for(let j=i+1;j<25;j++)if(b[i]!==24&&b[j]!==24&&b[i]>b[j])inv++;return inv%2===0}
function display(t){return t===24?0:t+1}
function syncInput(){const b=$("encoding").value==="native"?original:original.map(display);$("scramble").value=Array.from({length:5},(_,i)=>b.slice(i*5,i*5+5).join(" ")).join("\n")}
function stop(){if(timer!==null)clearInterval(timer);timer=null;$("play").textContent="재생"}
function render(){const box=$("board");box.replaceChildren();const z=board.indexOf(24);board.forEach((t,i)=>{let el=document.createElement("button");el.className="tile"+(t===24?" blank":t===i?" correct":"");el.textContent=t===24?"":String(t+1);el.setAttribute("aria-label",t===24?"빈칸":"타일 "+(t+1));el.disabled=busy||step>0||t===24||!["L","R","U","D"].some(m=>neighbor(z,m)===i);el.addEventListener("click",()=>{let b=[...board];[b[z],b[i]]=[b[i],b[z]];setBoard(b)});box.append(el)});$("validity").textContent=solvable(original)?"풀이 가능":"풀이 불가능";$("step").textContent=step+" / "+Math.max(0,frames.length-1);$("seek").max=Math.max(0,frames.length-1);$("seek").value=step;$("seek").disabled=busy||frames.length<2;$("play").disabled=busy||frames.length<2;$("back").disabled=busy||step===0;$("next").disabled=busy||step>=frames.length-1;$("restore").disabled=busy||step===0;$("copy-path").disabled=busy||solutionPath===null;for(const el of $("path").querySelectorAll(".path-move")){const n=Number(el.dataset.step);el.classList.toggle("done",n<=step);el.classList.toggle("current",n===step);el.disabled=busy||!frames.length}}
function clearResult(){solutionPath=null;++copyGeneration;$("copy-path").disabled=true;$("copy-status").textContent="";$("copy-manual").hidden=true;$("copy-manual").value="";for(const id of ["length","lower","error","time","expanded","wall"])$(id).textContent="–";$("path").replaceChildren();$("proof").textContent="";$("error-label").textContent="해 길이 오차"}
function setBoard(b,ref=null,name="직접 입력"){stop();if(!solvable(b)){message("잘못된 배열 또는 풀이 불가능한 보드입니다.");return}board=[...b];original=[...b];frames=[];step=0;reference=ref;inputName=name;syncInput();clearResult();$("progress-panel").hidden=true;$("reference").textContent=ref===null?"알려진 최적해 없음":name+" · 기준 최적해 "+ref+"회";render();message("")}
function message(s){$("status").textContent=s}
function shuffle(){let b=[...goal];for(let i=24;i>0;i--){let j=Math.floor(Math.random()*(i+1));[b[i],b[j]]=[b[j],b[i]]}if(!solvable(b)){let i=b.indexOf(0),j=b.indexOf(1);[b[i],b[j]]=[b[j],b[i]]}return b}
function walk(n){let b=[...goal],z=24,last="";const opposite={L:"R",R:"L",U:"D",D:"U"};for(let i=0;i<n;i++){let ms=["L","R","U","D"].filter(m=>m!==opposite[last]&&neighbor(z,m)>=0);let m=ms[Math.floor(Math.random()*ms.length)],p=neighbor(z,m);[b[z],b[p]]=[b[p],b[z]];z=p;last=m}return b}
async function api(path,body){let r=await fetch(path,body===undefined?{}:{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)});let d=await r.json();if(!r.ok)throw Error(d.error||"Request failed");return d}
let pdbCache=null;
function renderCache(c){
  if(c)pdbCache=c;
  const cache=pdbCache,note=$("pdb-cache-note");
  $("release-cache").disabled=busy||!cache||cache.state!=="idle";
  if(!cache){note.textContent="PDB 메모리 캐시 확인 중";return}
  const name=profiles.find(p=>p.id===cache.profile)?.label||cache.profile;
  note.textContent=!cache.enabled?"PDB 메모리 유지 꺼짐":cache.state==="active"?name+" · 사용 중":cache.state==="idle"?name+" · RAM 유지 중 ("+Math.floor(cache.remaining_seconds/60)+"분 "+cache.remaining_seconds%60+"초)": "PDB 메모리 미로딩 · 최초 실행 시 로딩";
}
async function updateCache(){if(busy)return;try{const s=await api("/api/status");if(!busy)renderCache(s.pdb_cache)}catch(e){}}
function profileState(){
  const p=profiles.find(p=>p.id===$("profile").value),strategy=$("strategy").value;
  const relative=strategy==="early33",beam=relative||beamStrategies.includes(strategy),packed=packedStrategies.includes(strategy);
  $("seconds").disabled=busy||relative;
  if(relative)$("seconds").value="5";
  for(const o of $("strategy").options)if(beamStrategies.includes(o.value))o.disabled=!beamAvailable;
  for(const o of $("nodes").options)o.disabled=beam?o.value!=="0":o.value==="0"||(!packed&&Number(o.value)>8000000);
  if(beam)$("nodes").value="0";else if(!$("nodes").value||Number($("nodes").value)===0||(!packed&&Number($("nodes").value)>8000000))$("nodes").value=packed?"32000000":"5000000";
  $("nodes").disabled=busy||beam;
  const sec=Number($("seconds").value);
  const invalid=!Number.isFinite(sec)||sec<.1||sec>120?"탐색 시간은 0.1~120초로 입력하세요":relative!==(p?.id==="relative")?"Early 33과 빈칸 보정표 프로필을 함께 선택하세요":!relative&&(beam||packed)&&p?.id!=="component"?"Component Zero 프로필을 선택하세요":!relative&&beam&&!beamAvailable?"Beam 실행 파일 빌드 필요":strategy==="warm2"&&Number($("seconds").value)<=2?"Warm2는 2초 초과 필요":"";
  $("ready").textContent=invalid||(p?.ready?"준비됨":p?"미생성 그룹 "+p.missing+"개":"");
  $("prepare").disabled=busy||!p||p.ready;$("solve").disabled=busy||!p?.ready||!!invalid;$("prepare-note").hidden=!!p?.ready;for(const b of document.querySelectorAll("[data-seconds]")){b.disabled=busy||relative;b.classList.toggle("active",Number(b.dataset.seconds)===sec);b.setAttribute("aria-pressed",String(Number(b.dataset.seconds)===sec))}showModel();renderCache()
}
async function refresh(){const d=await api("/api/config");profiles=d.profiles;benchmarks=d.benchmarks;recommended=d.recommended;beamAvailable=!!d.beam_available;modelChoices=collectModels(benchmarks);pdbCache=d.status?.pdb_cache||null;
  if($("profile").options.length===0){
    if(!profiles.some(p=>p.id==="relative"))$("strategy").querySelector('[value="early33"]')?.remove();
    for(const p of profiles){const o=element("option","",p.label);o.value=p.id;$("profile").append(o)}
    comparisonSuite=recommended.suite;selectModel(configKey(recommended),recommended.seconds,recommended.suite)
  }
  $("choose-model").disabled=busy;profileState()
}
function lock(on){busy=on;for(const id of ["reset","random","walk","walk-count","apply","encoding","scramble","dataset","case","loadcase","profile","strategy","seconds","nodes","choose-model","quick-model","play-speed"])$(id).disabled=on;profileState();render()}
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
const stepNames={starting:"시작 준비",cache_hit:"PDB 메모리 재사용",cache_miss:"PDB 최초 로딩",component_index:"Component 인덱스 구축",allocate:"테이블 메모리 할당",bfs:"거리 테이블 생성 (BFS)",bfs_done:"거리 생성 완료",sort_overrides:"Zero-Aware 레코드 정렬 및 인덱스 구축",base_write:"기본 PDB 저장",zero_write:"Zero-Aware 압축 저장",verify_archive:"저장 데이터 재검증",base_read:"기본 PDB 파일 읽기",base_decode:"압축 거리 복원",zero_read:"Zero-Aware 파일 읽기",zero_index:"희소 인덱스 구축",direct_index:"직접 조회 인덱스 구축",pack_residual:"3bit 런타임 테이블 구성",group_done:"그룹 로딩 완료",expand:"해 탐색 및 개선",verify_result:"해 경로 검증"};
const secs=x=>Number(x||0).toFixed(1)+"초";
function renderProgress(s){
  renderCache(s.pdb_cache);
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
function errorText(r){if(!r.found)return "–";if(reference!==null)return reference===0?(r.length===0?"0% 실제":"정의되지 않음"):(100*(r.length/reference-1)).toFixed(2)+"% 실제";if(r.optimal)return "0% 증명";if(r.lower>0)return "≤"+(100*(r.length/r.lower-1)).toFixed(2)+"%";return "–"}
function history(r){let tr=document.createElement("tr");for(const v of [inputName,(currentModel()?modelTitle(currentModel()):r.strategy)+" / "+$("seconds").value+"초",r.found?r.length:"미해결",r.lower,errorText(r),r.seconds.toFixed(3)+"s",number(r.expanded)]){let td=document.createElement("td");td.textContent=v;tr.append(td)}$("history").prepend(tr);while($("history").children.length>50)$("history").lastElementChild.remove()}
$("reset").onclick=()=>setBoard(goal);$("random").onclick=()=>setBoard(shuffle(),null,"완전 무작위");$("walk").onclick=()=>{const n=Number($("walk-count").value);setBoard(walk(n),null,n+"회 스크램블")};$("encoding").onchange=syncInput;
$("apply").onclick=()=>{let t=$("scramble").value.trim().split(/[\s,;]+/);if(t.some(x=>!/^\d+$/.test(x))){message("숫자 25개를 입력하세요.");return}let b=t.map(Number);if(b.length!==25||b.some(x=>!Number.isInteger(x)||x<0||x>24)){message("0~24의 숫자 25개를 중복 없이 입력하세요.");return}if($("encoding").value==="display")b=b.map(x=>x===0?24:x-1);setBoard(b)};
$("dataset").onchange=()=>loadCases().catch(e=>message(e.message));$("loadcase").onclick=()=>{let c=cases.find(c=>String(c.id)===$("case").value);if(c)setBoard(c.board,c.optimal,$("dataset").value+" #"+c.id)};
$("choose-model").onclick=()=>{if(busy)return;$("model-suite").value=comparisonSuite;const seconds=Number($("seconds").value);$("model-budget").value=[5,10,30].includes(seconds)?String(seconds):"5";if(selectedModel&&!selectedModel.modern)$("show-legacy").checked=true;renderModelPicker();$("model-dialog").showModal()};
$("close-model").onclick=()=>$("model-dialog").close();
$("quick-model").onclick=()=>{selectModel("quick");$("model-dialog").close()};
for(const id of ["model-suite","model-budget","model-sort","show-legacy"])$(id).onchange=renderModelPicker;
for(const id of ["profile","strategy","seconds","nodes"])$(id).onchange=()=>{
  if(id==="strategy"){
    if($("strategy").value==="early33")$("profile").value="relative";
    else if($("profile").value==="relative")$("profile").value="component";
  }
  if(id==="profile"){
    if($("profile").value==="relative")$("strategy").value="early33";
    else if($("strategy").value==="early33")$("strategy").value=$("profile").value==="component"?"warm2":"adaptive";
  }
  profileState();
};
$("seconds").oninput=profileState;
for(const b of document.querySelectorAll("[data-seconds]"))b.onclick=()=>{$("seconds").value=b.dataset.seconds;profileState()};
$("prepare").onclick=async()=>{lock(true);message("PDB 준비 중…");const token=startProgress("PDB 구축");try{const r=await api("/api/prepare",{profile:$("profile").value});endProgress(token,r.progress);await refresh();message("PDB 준비 완료")}catch(e){await failProgress(token);message(e.message)}finally{lock(false)}};
$("solve").onclick=async()=>{stop();frames=[];step=0;board=[...original];clearResult();lock(true);message("솔버 실행 중");const token=startProgress("PDB 로딩");try{let r=await api("/api/solve",{board:original,profile:$("profile").value,strategy:$("strategy").value,seconds:Number($("seconds").value),nodes:Number($("nodes").value)});$("length").textContent=r.found?r.length+"회":"미해결";$("lower").textContent=r.lower+"회";$("error").textContent=errorText(r);$("error-label").textContent=reference!==null?"실제 해 길이 오차":r.optimal?"증명된 오차":"해 길이 오차 상한";$("time").textContent=r.seconds.toFixed(3)+"s";$("wall").textContent=r.wall_seconds.toFixed(3)+"s";$("expanded").textContent=number(r.expanded);$("proof").textContent=r.optimal?"최적성 증명 완료":r.found?"시간 제한 내 최선의 해":"제한 내 해를 찾지 못했습니다.";history(r);if(r.found)buildFrames(r.path);endProgress(token,r.progress);message(r.pdb_cache_hit?"탐색 완료 · PDB 메모리 재사용":"탐색 완료")}catch(e){await failProgress(token);message(e.message)}finally{lock(false)}};
$("copy-path").onclick=copySolution;
$("seek").oninput=()=>{stop();setStep(Number($("seek").value))};$("back").onclick=()=>{stop();setStep(step-1)};$("next").onclick=()=>{stop();setStep(step+1)};$("restore").onclick=()=>{stop();setStep(0)};$("play").onclick=()=>{if(timer!==null){stop();return}if(step===frames.length-1)setStep(0);$("play").textContent="일시정지";timer=setInterval(()=>{if(step>=frames.length-1){stop();return}setStep(step+1)},Number($("play-speed").value))};$("play-speed").onchange=()=>{if(timer!==null){stop();$("play").click()}};$("clear").onclick=()=>$("history").replaceChildren();
document.addEventListener("keydown",e=>{if(busy||e.altKey||e.ctrlKey||e.metaKey||$("model-dialog").open||["INPUT","SELECT","TEXTAREA","BUTTON"].includes(document.activeElement?.tagName))return;if(e.key==="ArrowLeft"&&frames.length){e.preventDefault();stop();setStep(step-1)}else if(e.key==="ArrowRight"&&frames.length){e.preventDefault();stop();setStep(step+1)}});
$("release-cache").onclick=async()=>{if(busy)return;lock(true);try{const r=await api("/api/cache/release",{});renderCache(r.pdb_cache);message("PDB 메모리 해제 완료")}catch(e){message(e.message)}finally{lock(false)}};
setInterval(updateCache,5000);
setBoard(walk(30),null,"30회 스크램블");Promise.all([refresh(),loadCases()]).catch(e=>message(e.message));
