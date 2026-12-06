"use strict";
const $=id=>document.getElementById(id),goal=Array.from({length:25},(_,i)=>i);
let board=[...goal],original=[...goal],frames=[],step=0,timer=null,busy=false,profiles=[],cases=[],reference=null,inputName="직접 입력";
let benchmarks=[],recommended=null;
const number=x=>Number(x).toLocaleString("ko-KR");
function neighbor(z,m){let p=z+({L:-1,R:1,U:-5,D:5}[m]);return p>=0&&p<25&&(!"LR".includes(m)||Math.floor(p/5)===Math.floor(z/5))?p:-1}
function solvable(b){if(b.length!==25||new Set(b).size!==25||b.some(t=>!Number.isInteger(t)||t<0||t>24))return false;let inv=0;for(let i=0;i<25;i++)for(let j=i+1;j<25;j++)if(b[i]!==24&&b[j]!==24&&b[i]>b[j])inv++;return inv%2===0}
function display(t){return t===24?0:t+1}
function syncInput(){const b=$("encoding").value==="native"?original:original.map(display);$("scramble").value=Array.from({length:5},(_,i)=>b.slice(i*5,i*5+5).join(" ")).join("\n")}
function stop(){if(timer!==null)clearInterval(timer);timer=null;$("play").textContent="재생"}
function render(){const box=$("board");box.replaceChildren();const z=board.indexOf(24);board.forEach((t,i)=>{let el=document.createElement("button");el.className="tile"+(t===24?" blank":t===i?" correct":"");el.textContent=t===24?"":String(t+1);el.setAttribute("aria-label",t===24?"빈칸":"타일 "+(t+1));el.disabled=busy||frames.length>0||t===24||!["L","R","U","D"].some(m=>neighbor(z,m)===i);el.addEventListener("click",()=>{let b=[...board];[b[z],b[i]]=[b[i],b[z]];setBoard(b)});box.append(el)});$("validity").textContent=solvable(original)?"풀이 가능":"풀이 불가능";$("step").textContent=step+" / "+Math.max(0,frames.length-1);$("seek").max=Math.max(0,frames.length-1);$("seek").value=step;for(const id of ["seek","play","back","next","restore"])$(id).disabled=busy||frames.length===0}
function clearResult(){for(const id of ["length","lower","error","time","expanded","wall"])$(id).textContent="–";$("path").textContent="";$("proof").textContent=""}
function setBoard(b,ref=null,name="직접 입력"){stop();if(!solvable(b)){message("잘못된 배열 또는 풀이 불가능한 보드입니다.");return}board=[...b];original=[...b];frames=[];step=0;reference=ref;inputName=name;syncInput();clearResult();$("reference").textContent=ref===null?"알려진 최적해 없음":name+" · 기준 최적해 "+ref+"회";render();message("")}
function message(s){$("status").textContent=s}
function shuffle(){let b=[...goal];for(let i=24;i>0;i--){let j=Math.floor(Math.random()*(i+1));[b[i],b[j]]=[b[j],b[i]]}if(!solvable(b)){let i=b.indexOf(0),j=b.indexOf(1);[b[i],b[j]]=[b[j],b[i]]}return b}
function walk(n){let b=[...goal],z=24,last="";const opposite={L:"R",R:"L",U:"D",D:"U"};for(let i=0;i<n;i++){let ms=["L","R","U","D"].filter(m=>m!==opposite[last]&&neighbor(z,m)>=0);let m=ms[Math.floor(Math.random()*ms.length)],p=neighbor(z,m);[b[z],b[p]]=[b[p],b[z]];z=p;last=m}return b}
async function api(path,body){let r=await fetch(path,body===undefined?{}:{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)});let d=await r.json();if(!r.ok)throw Error(d.error||"Request failed");return d}
function applyPreset(id){
  const r=benchmarks.find(b=>b.id===id);
  if(r){$("profile").value=r.profile;$("strategy").value=r.strategy;$("nodes").value=String(r.nodes);$("seconds").value=String(r.seconds)}
  else if(id==="quick"){$("profile").value=profiles.find(p=>p.id==="balanced"&&p.ready)?"balanced":"light";$("strategy").value="adaptive";$("nodes").value="1000000";$("seconds").value="10"}
  $("preset").value=id;profileState();
}
function showModel(){
  const r=benchmarks.find(b=>b.id===$("preset").value),el=$("model-detail");el.replaceChildren();
  if(!r){el.textContent=$("preset").value==="quick"?"준비된 소형 PDB 또는 Linear Conflict로 바로 실행합니다. 비교 가능한 전체 벤치마크 없음.":"사용자 지정 설정 · 저장된 벤치마크와 직접 대응하지 않습니다.";return}
  const title=document.createElement("strong");title.textContent=(r.id===recommended.id?"추천 · ":"")+r.label;
  const desc=document.createElement("div");desc.textContent=r.suite+" · 평균 "+r.mean.toFixed(2)+"% · P95 "+r.p95.toFixed(2)+"% · "+r.time.toFixed(2)+"초";
  const a=document.createElement("a");a.href="https://github.com/Neogr1/24-Puzzle/actions/runs/"+r.run;a.textContent="실측 출처 #"+r.run;a.target="_blank";a.rel="noopener";
  el.append(title,desc,a);
}
function renderBench(){
  const table=$("benchmark-models");table.replaceChildren();
  const rows=benchmarks.filter(r=>r.suite===$("bench-suite").value).sort((a,b)=>a.mean-b.mean||a.p95-b.p95||b.run-a.run);
  for(const r of rows){const tr=document.createElement("tr");if(r.id===recommended.id)tr.className="recommended";
    const label=document.createElement("td"),a=document.createElement("a"),small=document.createElement("small");label.textContent=r.label+(r.id===recommended.id?" · 추천":"");a.href="https://github.com/Neogr1/24-Puzzle/actions/runs/"+r.run;a.textContent="#"+r.run;a.target="_blank";a.rel="noopener";small.append(a);label.append(small);tr.append(label);
    for(const v of [r.mean.toFixed(2)+"%",r.p95.toFixed(2)+"%",r.exact+"/"+r.cases,r.time.toFixed(2)+"s",number(r.nodes)]){const td=document.createElement("td");td.textContent=v;tr.append(td)}
    const td=document.createElement("td"),btn=document.createElement("button");btn.textContent="선택";btn.disabled=busy;btn.onclick=()=>{applyPreset(r.id);$("preset").focus();$("preset").scrollIntoView({block:"center",behavior:"smooth"})};td.append(btn);tr.append(td);table.append(tr)
  }
}
function profileState(){let p=profiles.find(p=>p.id===$("profile").value);$("ready").textContent=p?.ready?"준비됨":p?"미생성 그룹 "+p.missing+"개":"";$("prepare").disabled=busy||!p||p.ready;$("solve").disabled=busy||!p?.ready;$("prepare-note").hidden=!!p?.ready;showModel()}
async function refresh(){let d=await api("/api/config");profiles=d.profiles;benchmarks=d.benchmarks;recommended=d.recommended;
 if($("profile").options.length===0){for(const p of profiles){let o=document.createElement("option");o.value=p.id;o.textContent=p.label;$("profile").append(o)}
 const choices=[{id:recommended.id,label:"추천 · "+recommended.label+" ("+recommended.mean.toFixed(2)+"%)"},{id:"quick",label:"빠른 시작 · 소형 PDB"},{id:"custom",label:"직접 설정"},...benchmarks.filter(r=>r.id!==recommended.id).sort((a,b)=>a.suite.localeCompare(b.suite)||a.mean-b.mean).map(r=>({id:r.id,label:r.label+" · "+r.suite+" · "+r.mean.toFixed(2)+"% #"+r.run}))];
 for(const c of choices){let o=document.createElement("option");o.value=c.id;o.textContent=c.label;$("preset").append(o)}applyPreset(recommended.id)
 }
 profileState();renderBench();if(busy&&d.status.state==="preparing")message("PDB 생성 중: "+d.status.message)}
function lock(on){busy=on;for(const id of ["reset","random","walk","apply","encoding","scramble","dataset","case","loadcase","profile","strategy","seconds","nodes","preset","bench-suite"])$(id).disabled=on;profileState();renderBench();render()}
async function loadCases(){const selected=$("dataset").value;const result=await api("/api/cases/"+selected);if(selected!==$("dataset").value)return;cases=result;$("case").replaceChildren();for(const c of cases){const o=document.createElement("option");o.value=c.id;o.textContent="#"+c.id+" ("+c.optimal+"회)";$("case").append(o)}}
function setStep(n){step=Math.max(0,Math.min(frames.length-1,n));board=[...frames[step]];render()}
function buildFrames(path){let b=[...original],z=b.indexOf(24);frames=[[...b]];for(const m of path){let p=neighbor(z,m);if(p<0)throw Error("잘못된 풀이 경로");[b[z],b[p]]=[b[p],b[z]];z=p;frames.push([...b])}if(b.some((t,i)=>t!==i))throw Error("목표 상태 불일치");setStep(0)}
function errorText(r){if(!r.found)return "–";if(reference!==null)return (100*(r.length/reference-1)).toFixed(2)+"% 실제";if(r.optimal)return "0% 증명";if(r.lower>0)return "≤"+(100*(r.length/r.lower-1)).toFixed(2)+"%";return "–"}
function history(r){let tr=document.createElement("tr");for(const v of [inputName,profiles.find(p=>p.id===r.profile)?.label+" / "+r.strategy,r.found?r.length:"미해결",r.lower,errorText(r),r.seconds.toFixed(3)+"s",number(r.expanded)]){let td=document.createElement("td");td.textContent=v;tr.append(td)}$("history").prepend(tr)}
$("reset").onclick=()=>setBoard(goal);$("random").onclick=()=>setBoard(shuffle(),null,"완전 무작위");$("walk").onclick=()=>setBoard(walk(80),null,"80회 스크램블");$("encoding").onchange=syncInput;
$("apply").onclick=()=>{let t=$("scramble").value.trim().split(/[\s,;]+/);if(t.some(x=>!/^\d+$/.test(x))){message("숫자 25개를 입력하세요.");return}let b=t.map(Number);if(b.length!==25||b.some(x=>!Number.isInteger(x)||x<0||x>24)){message("0~24의 숫자 25개를 중복 없이 입력하세요.");return}if($("encoding").value==="display")b=b.map(x=>x===0?24:x-1);setBoard(b)};
$("dataset").onchange=()=>loadCases().catch(e=>message(e.message));$("loadcase").onclick=()=>{let c=cases.find(c=>String(c.id)===$("case").value);if(c)setBoard(c.board,c.optimal,$("dataset").value+" #"+c.id)};
$("preset").onchange=()=>applyPreset($("preset").value);$("bench-suite").onchange=renderBench;for(const id of ["profile","strategy","seconds","nodes"])$(id).onchange=()=>{$("preset").value="custom";profileState()};$("prepare").onclick=async()=>{lock(true);message("PDB 준비 중…");let poll=setInterval(()=>refresh().catch(()=>{}),1500);try{await api("/api/prepare",{profile:$("profile").value});await refresh();message("PDB 준비 완료")}catch(e){message(e.message)}finally{clearInterval(poll);lock(false)}};
$("solve").onclick=async()=>{stop();frames=[];step=0;board=[...original];clearResult();lock(true);message("탐색 중… PDB 로딩 시간은 탐색 제한과 별도입니다.");try{let r=await api("/api/solve",{board:original,profile:$("profile").value,strategy:$("strategy").value,seconds:Number($("seconds").value),nodes:Number($("nodes").value)});$("length").textContent=r.found?r.length+"회":"미해결";$("lower").textContent=r.lower+"회";$("error").textContent=errorText(r);$("time").textContent=r.seconds.toFixed(3)+"s";$("wall").textContent=r.wall_seconds.toFixed(3)+"s";$("expanded").textContent=number(r.expanded);$("proof").textContent=r.optimal?"최적성 증명 완료":r.found?"시간 제한 내 최선의 해":"제한 내 해를 찾지 못했습니다.";$("path").textContent=r.path;history(r);if(r.found)buildFrames(r.path);message("탐색 완료")}catch(e){message(e.message)}finally{lock(false)}};
$("seek").oninput=()=>{stop();setStep(Number($("seek").value))};$("back").onclick=()=>{stop();setStep(step-1)};$("next").onclick=()=>{stop();setStep(step+1)};$("restore").onclick=()=>{stop();setStep(0);frames=[];render()};$("play").onclick=()=>{if(timer!==null){stop();return}if(step===frames.length-1)setStep(0);$("play").textContent="일시정지";timer=setInterval(()=>{if(step>=frames.length-1){stop();return}setStep(step+1)},180)};$("clear").onclick=()=>$("history").replaceChildren();
setBoard(walk(30),null,"30회 스크램블");Promise.all([refresh(),loadCases()]).catch(e=>message(e.message));
