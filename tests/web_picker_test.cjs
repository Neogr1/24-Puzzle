const test=require("node:test"),assert=require("node:assert/strict"),fs=require("node:fs"),vm=require("node:vm"),path=require("node:path");
const source=fs.readFileSync(path.join(__dirname,"../web/static/app.js"),"utf8");
const html=fs.readFileSync(path.join(__dirname,"../web/static/index.html"),"utf8");
function fixture(){
  const elements=new Map();
  function element(tag="div"){
    return {tagName:tag.toUpperCase(),value:"",checked:false,disabled:false,hidden:false,children:[],dataset:{},options:[],className:"",textContent:"",
      append(...nodes){this.children.push(...nodes)},replaceChildren(...nodes){this.children=nodes;this.textContent=""},setAttribute(){},classList:{toggle(){}},querySelectorAll(){return []}};
  }
  const doc={createElement:element,querySelectorAll(){return []},getElementById(id){if(!elements.has(id))elements.set(id,element());return elements.get(id)}};
  const ctx=vm.createContext({document:doc,navigator:{}});
  vm.runInContext(source.slice(0,source.indexOf('$("reset").onclick=')),ctx);
  const run=code=>vm.runInContext(code,ctx);
  const el=id=>doc.getElementById(id);
  const row=(id,strategy,run,suite,seconds,exact,extra,mean_length,nodes=32000000)=>({id,profile:"component",strategy,nodes,label:strategy,run,suite,seconds,cases:suite==="korf50"?50:100,solved:suite==="korf50"?50:100,exact,extra,mean_length,time:4.9,rss:700,kind:"research"});
  const rows=[row("a","warm2",1,"korf50",5,17,2.04,null),row("b","warm2",2,"korf50",5,18,2,null),row("c","warm2",3,"korf50",30,30,.8,null),row("d","ranktie",4,"korf50",5,16,1.88,null,0),row("e","ranktie",4,"own_uniform100",5,null,null,103.34,0),row("f","grouped",5,"korf50",10,15,2,null,5000000)];
  ctx.rows=rows;run('benchmarks=rows;recommended=rows[1];profiles=[{id:"component",label:"Component Zero",ready:true},{id:"light",label:"Light",ready:true}];beamAvailable=true;modelChoices=collectModels(benchmarks)');
  return {run,el,rows};
}
test("every static id exists once; standalone benchmark section removed",()=>{
  const ids=[...html.matchAll(/\bid="([^"]+)"/g)].map(m=>m[1]);
  assert.equal(new Set(ids).size,ids.length);
  for(const [,id] of source.matchAll(/\$\("([^"]+)"\)/g))assert.ok(ids.includes(id),id);
  assert.doesNotMatch(html,/<h2>모델 벤치마크<\/h2>/);
  assert.match(html,/<dialog id="model-dialog"/);
});
test("deduplicates by executable configuration, not benchmark records",()=>{
  const {run}=fixture();
  assert.equal(run("modelChoices.length"),3);
  assert.equal(run('modelChoices.find(m=>m.strategy==="warm2").results.length'),3);
  assert.equal(run('measured(modelChoices[0],"korf50",5).id'),"b");
  assert.equal(run('measured(modelChoices[0],"korf50",30).id'),"c");
  assert.equal(run('measured(modelChoices[0],"korf50",10)'),null);
  assert.equal(run('measured(modelChoices[0],"own_uniform100",5)'),null);
});
test("exact rate uses entire corpus and null remains missing, not zero",()=>{
  const {run}=fixture();
  assert.equal(run("exactRate(rows[1])"),36);
  assert.equal(run("exactRate(rows[4])"),null);
  assert.equal(run('valueText(null,2,"%")'),"미측정");
  assert.equal(run('valueText(0,2,"%")'),"0.00%");
});
test("selection updates actual profile strategy budget and nodes",()=>{
  const {run,el}=fixture();
  run('selectModel("component|ranktie|0",5,"korf50")');
  assert.equal(el("profile").value,"component");assert.equal(el("strategy").value,"ranktie");
  assert.equal(el("nodes").value,"0");assert.equal(el("seconds").value,"5");assert.equal(el("nodes").disabled,true);
  assert.equal(run("comparisonSuite"),"korf50");
  run('selectModel("component|warm2|32000000",30,"korf50")');
  assert.equal(el("nodes").value,"32000000");assert.equal(el("seconds").value,"30");assert.equal(el("nodes").disabled,false);
});
test("custom budget never substitutes measurements from other budgets",()=>{
  const {run,el}=fixture();run('selectModel("component|warm2|32000000",5,"korf50")');
  el("seconds").value="7";run("profileState()");
  assert.match(el("model-detail").children.at(-1).textContent,/실측 기록 없음/);
  el("seconds").value="1";run("profileState()");assert.equal(el("solve").disabled,true);
});
test("known and unknown corpora show different labeled columns",()=>{
  const {run,el}=fixture();
  run('selectModel("component|warm2|32000000",5,"korf50")');
  el("model-suite").value="korf50";el("model-budget").value="5";el("model-sort").value="quality";
  run("renderModelPicker()");
  assert.equal(el("model-rows").children.length,2);
  const names=el("model-columns").children[0].children.map(c=>c.textContent);
  assert.ok(names.includes("최적해 일치율 ↑"));assert.ok(!names.includes("평균 해 길이 ↓"));
  assert.equal(el("model-rows").children[0].children[1].textContent,"36.0%");
  el("model-suite").value="own_uniform100";run("renderModelPicker()");
  assert.ok(el("model-columns").children[0].children.some(c=>c.textContent==="평균 해 길이 ↓"));
  assert.ok(!el("model-columns").children[0].children.some(c=>c.textContent.includes("최적해 일치율")));
  assert.equal(el("model-rows").children[0].children[1].textContent,"103.34수");
  assert.equal(el("model-rows").children[1].children[1].textContent,"미측정");
  el("show-legacy").checked=true;run("renderModelPicker()");assert.equal(el("model-rows").children.length,3);
});
test("quick start and zero-reference error handling",()=>{
  const {run,el}=fixture();run('selectModel("quick")');
  assert.equal(el("profile").value,"light");assert.equal(el("strategy").value,"adaptive");
  assert.equal(el("model-detail").children[0].children[0].textContent,"빠른 시작");
  assert.equal(run('reference=0;errorText({found:true,length:0})'),"0% 실제");
});
test("Early 33 fixes the budget and unlocks it again on switching models",()=>{
  const {run,el}=fixture();
  run(`profiles.push({id:"relative",label:"Relative",ready:true});
       rows.push({...rows[0],profile:"relative",strategy:"early33",nodes:0,suite:"deepcubea496",seconds:5,cases:496,exact:496,repeats:3});
       modelChoices=collectModels(rows);selectModel("relative|early33|0",5,"deepcubea496")`);
  assert.equal(el("seconds").value,"5");
  assert.ok(el("seconds").disabled && el("nodes").disabled);
  assert.equal(el("nodes").value,"0");
  assert.equal(el("solve").disabled,false);
  run('selectModel("component|warm2|32000000",30,"korf50")');
  assert.equal(el("seconds").value,"30");
  assert.equal(el("seconds").disabled,false);
});
