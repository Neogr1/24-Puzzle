const test=require("node:test");
const assert=require("node:assert/strict");
const fs=require("node:fs");
const path=require("node:path");
const vm=require("node:vm");
const source=fs.readFileSync(path.join(__dirname,"../web/static/app.js"),"utf8");
const html=fs.readFileSync(path.join(__dirname,"../web/static/index.html"),"utf8");
const start=source.indexOf('$("reset").onclick=');
assert.ok(start>0,"app startup marker");
function fixture({clipboard,legacy=true}={}){
  const elements=new Map(),writes=[];
  let doc;
  function element(){return {textContent:"",value:"",hidden:true,disabled:false,focus(){doc.activeElement=this},select(){this.selected=true},setSelectionRange(a,b){this.selection=[a,b]},remove(){this.removed=true},replaceChildren(){},append(){},querySelectorAll(){return []}}}
  doc={activeElement:null,body:{append(el){doc.buffer=el}},getElementById(id){if(!elements.has(id))elements.set(id,element());return elements.get(id)},createElement:element,execCommand(command){assert.equal(command,"copy");writes.push(doc.buffer.value);return legacy}};
  const ctx=vm.createContext({document:doc,navigator:clipboard===undefined?{}:{clipboard}});
  vm.runInContext(source.slice(0,start),ctx);
  const run=code=>vm.runInContext(code,ctx);
  return {run,writes,doc,el:id=>doc.getElementById(id)};
}
test("button markup starts disabled and is wired",()=>{
  assert.match(html,/<button id="copy-path" type="button" disabled>풀이 복사<\/button>/);
  assert.match(source,/\$\("copy-path"\)\.onclick=copySolution/);
});
test("format full path in groups of five, including zero moves",()=>{
  const {run}=fixture();
  assert.equal(run('formatSolution("RULDLLLDDRRRDUUR")'),"16-RULDL LLDDR RRDUU R");
  assert.equal(run('formatSolution("LRUDL")'),"5-LRUDL");
  assert.equal(run('formatSolution("L")'),"1-L");
  assert.equal(run('formatSolution("")'),"0-");
  assert.throws(()=>run('formatSolution("X")'));
});
test("secure clipboard writes exact full path",async()=>{
  const writes=[];
  const {run,el}=fixture({clipboard:{writeText:async t=>writes.push(t)}});
  run('solutionPath="RULDLLLDDRRRDUUR";step=7');
  await run("copySolution()");
  assert.deepEqual(writes,["16-RULDL LLDDR RRDUU R"]);
  assert.equal(el("copy-status").textContent,"풀이 복사 완료");
  assert.equal(el("copy-manual").hidden,true);
});
test("HTTP LAN fallback copies and restores focus",async()=>{
  const {run,writes,doc,el}=fixture();
  el("copy-path").focus();
  run('solutionPath="LRUDL"');
  await run("copySolution()");
  assert.deepEqual(writes,["5-LRUDL"]);
  assert.equal(doc.buffer.removed,true);
  assert.equal(doc.activeElement,el("copy-path"));
  assert.equal(el("copy-status").textContent,"풀이 복사 완료");
});
test("rejected Clipboard API falls back, with manual copy if blocked",async()=>{
  const {run,writes,el}=fixture({clipboard:{writeText:async()=>{throw Error("denied")}},legacy:false});
  run('solutionPath="L"');
  await run("copySolution()");
  assert.deepEqual(writes,["1-L"]);
  assert.equal(el("copy-manual").hidden,false);
  assert.equal(el("copy-manual").value,"1-L");
  assert.equal(el("copy-manual").selected,true);
  assert.match(el("copy-status").textContent,/직접 복사/);
});
test("reset and in-progress search cannot copy stale results",async()=>{
  const {run,writes,el}=fixture();
  run('solutionPath="L";busy=true');
  await run("copySolution()");
  run("busy=false;clearResult()");
  await run("copySolution()");
  assert.deepEqual(writes,[]);
  assert.equal(el("copy-path").disabled,true);
  assert.equal(el("copy-manual").hidden,true);
  assert.equal(el("copy-status").textContent,"");
});
test("zero-move solution is copyable",async()=>{
  const {run,writes}=fixture();
  run('solutionPath=""');
  await run("copySolution()");
  assert.deepEqual(writes,["0-"]);
});
test("late clipboard completion does not restore old status after reset",async()=>{
  let resolve;
  const {run,el}=fixture({clipboard:{writeText:()=>new Promise(r=>{resolve=r})}});
  run('solutionPath="L"');
  const pending=run("copySolution()");
  run("clearResult()");
  resolve();await pending;
  assert.equal(el("copy-status").textContent,"");
  assert.equal(el("copy-path").disabled,true);
});
