// Language checks: every text has a Russian version, and both versions show the same figures. Run: node tests/language.js
const {createCanvas,Image}=require('@napi-rs/canvas'),window={},devicePixelRatio=1,requestAnimationFrame=f=>queueMicrotask(f);
const box=()=>({dataset:{},contains(){return false},style:{setProperty(){}},children:[],classList:{toggle(){}},click(){this.onclick?.()},attributes:{},setAttribute(k,v){this.attributes[k]=v},parts:{},querySelector(k){return this.parts[k]??=box()},appendChild(a){this.children.push(a)}});
const cc=(w,h)=>Object.assign(createCanvas(w,h),{attributes:{},setAttribute(k,v){this.attributes[k]=v},classList:{toggle(){}},style:{},clientWidth:w,clientHeight:h}),row=n=>({children:Array.from({length:n},box)});
const elements={hud:cc(1,1),lens:cc(1,1),sky:cc(1024,861),chart:cc(300,115),sweep:cc(296,184),models:row(3),measure:row(2),effect:row(3),unit:row(2)},document={getElementById:id=>elements[id]??=box(),createElement:t=>t==='canvas'?createCanvas(2,2):box()};
const {code,markup,opening,partCount}=require('./page.js');
eval(code.replace('tex=a;draw()','tex=a;draw();test()')+`
function test(){
const assert=(v,s)=>{if(!v)throw Error(s)},letters=s=>s.replace(/&[a-z]+;/g,' ').replace(/<[^>]*>/g,' ');
// The markup.
const fixed=[...markup.matchAll(/ (?:data-hint|aria-label|data-tip)="([^"]*)"/g)].map(m=>m[1]).concat([...markup.matchAll(/>([^<>]+)</g)].map(m=>m[1]),names).filter(s=>/[a-z]{2}|g[/]m/i.test(s));
assert(fixed.length>60,'texts of the markup '+fixed.length);
for(const s of fixed)assert(russian[s],'no Russian for: '+s);
for(const [en,ru] of Object.entries(russian)){assert(fixed.includes(en),'not on the page: '+en);assert(/[а-я]/i.test(ru)&&!ru.includes('"'),'Russian: '+ru)}
// Everything the code writes: canvases, tooltips, labels.
let seen=[];for(const c of [g,cg,$('sweep').getContext('2d'),$('lens').getContext('2d')]){const write=c.fillText.bind(c);c.fillText=(t,...r)=>{seen.push(String(t));write(t,...r)}}
const collect=()=>{
 seen=[];setWide(true);const stretched=$('widen').attributes['data-hint'];setWide(false);if(lensOn)drawLens();
 const texts=[...seen,$('current').textContent,$('currentValue').textContent,cycleText,$('powerText').textContent,$('widen').attributes['data-hint'],stretched,chart.attributes['aria-label'],totalDetails(0),totalDetails(4)];
 for(effect=0;effect<3;effect++)for(unit=0;unit<2;unit++){updateInfluence();texts.push($('matrix').innerHTML.replace(/<[^>]*?(?:data-hint|data-tip)="([^"]*)"/g,' $1 <x'))}
 // Surface hides the box with the size.
 if(mode)texts.push($('counts').textContent,$(mode===2?'ribbonSize':'size').textContent,$('sweep').attributes['aria-label'],mode===2?$('ribbonRow').attributes['data-tip']:'');
 if(mode)for(const b of buttons(mode===2?'ribbonLabels':'sizeLabels'))texts.push(b.textContent,b.attributes['data-tip'],b.attributes['aria-label']);
 for(const b of buttons('bands'))texts.push(b.querySelector('output').textContent,b.querySelector('small').textContent,b.querySelector('.orbits').innerHTML,b.querySelector('.orbits').attributes['data-hint']);
 return texts.map(letters)
};
const cases=[[2,1,ribbonBase,0],[2,15,ribbonBase,1],[2,1,10.591,0],[2,3,1.7,1],[2,0,ribbonBase,0],[1,1,1,0],[1,1,1,1],[1,15,1,0],[1,15,10000,1],[1,15,largest,0],[1,1,litMax,0],[1,0,1,0],[0,15,1,1],[0,3,1,0]];let count=0;
for(const [m,bands,area,what] of cases)for(const close of [false,true]){
 mode=m;mask=bands;if(m===2)ribbonArea=area;else panelArea=area;metric=what;effect=unit=0;setSunView(false);if(close)$('sideView').onclick();lensOn=close;lensAt=null;
 setLanguage('en');const en=collect();setLanguage('ru');const ru=collect();
 assert(en.length===ru.length,'same number of texts');
 en.forEach((s,i)=>{
  const t=ru[i],where=[m,bands,area,what,close].join()+': '+s+' | '+t;
  assert(!/[а-я]/i.test(s),'Russian in the English version '+where);
  assert(!/[a-z]{2}/i.test(t.replace(/BELT|LTAN/g,'')),'English in the Russian version '+where);
  assert(!/\\d\\.\\d|undefined|NaN/.test(t),'decimal comma '+where);
  // The same figures. Large numbers have other separators, and 1 orbit or a plural changes only the word.
  const figures=(x,l)=>(x.replace(/[\\u00a0\\u202f](?=\\d{3})/g,'').match(l?/\\d+(?:,\\d+)?/g:/\\d[\\d,]*(?:\\.\\d+)?/g)||[]).map(v=>l?v.replace(',','.'):v.replaceAll(',','')).sort().join(' ');
  assert(figures(s)===figures(t,true),'figures '+where+' ['+figures(s)+'] ['+figures(t,true)+']');
  count++
 })
}
setLanguage('ru');
assert([1,2,5,11,12,21,22,25,101,111,196].map(orbitWord).join()==='орбита,орбиты,орбит,орбит,орбит,орбита,орбиты,орбит,орбита,орбит,орбит','plural forms');
$('language').onclick();assert(lang==='en'&&$('site').href==='https://entropianism.org/'&&$('language').textContent==='RU','to English');
$('language').onclick();assert(lang==='ru'&&$('site').href==='https://entropianism.org/ru/'&&$('language').textContent==='EN','to Russian');
// While the page loads: the first language, the bar, and the language button before the rest is there.
{const start=(address,saved,browser)=>{
  const at={name:{dataset:{en:'Ponfilenok Belt',ru:'Пояс Понфилёнка'}},language:{},loading:{firstChild:{style:{}},setAttribute(k,v){this[k]=v}}},parts=[],kept={},win={},classes=new Set;let tick;
  const root={classList:classes},doc={documentElement:root,getElementById:id=>at[id],getElementsByClassName:()=>parts};
  new Function('window','document','localStorage','location','navigator','history','setInterval','clearInterval','keepLanguage',opening.replace('window.keepLanguage=','keepLanguage=window.keepLanguage='))
   (win,doc,{getItem:()=>saved,setItem:(k,v)=>kept[k]=v},{search:address,hash:''},{language:browser},{replaceState:(a,b,url)=>kept.url=url},go=>{tick=go;return 1},()=>tick=null);
  return {at,parts,kept,win,classes,root,tick:()=>tick?.(),counting:()=>!!tick}};
 for(const [address,saved,browser,want] of [['','','ru-RU','ru'],['','','de','en'],['','en','ru','en'],['?lang=ru','en','en','ru'],['?lang=en','ru','ru','en']])assert(start(address,saved,browser).root.lang===want,'first language '+[address,saved,browser]);
 const s=start('','','en-US'),{at}=s,shift=()=>+/-?[0-9.]+/.exec(at.loading.firstChild.style.transform)[0];
 assert(s.classes.has('loading')&&at.language.textContent==='RU'&&at.name.textContent==='Ponfilenok Belt','loading in English');
 at.language.onclick();assert(s.root.lang==='ru'&&s.kept.language==='ru'&&s.kept.url==='?lang=ru'&&at.language.textContent==='EN'&&at.name.textContent==='Пояс Понфилёнка','language while loading');
 let last=-101;for(let i=0;i<partCount;i++){s.parts.push(0);s.tick();assert(shift()>last,'the bar moves');last=shift()}
 assert(abs(last)<1e-9&&at.loading['aria-valuenow']===100,'the whole bar for the tables '+last);s.win.stopCounting();assert(!s.counting(),'stops counting');
 // Nothing is prepared until the panel properties open.
 assert(packing.step()<.01,'no altitude is ready')}
clearTimeout(sweepTimer);console.log('Language checks passed: '+fixed.length+' fixed and '+count+' written texts')
}`);
