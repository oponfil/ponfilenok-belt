// Writes the orbits of all bands that the page calculates, for model/pressure_check.cpp.
// Run: node tests/pressure_layout.js 300 30 1 > layout.txt    (g/m2, deflected %, area of a panel in km2)
// First line: rings, kg/m2, deflected share, absorptance, area.
// Then for each ring its altitude, panels and 64 dates with the shift (2 numbers).
const [density,deflected,area]=process.argv.slice(2).map(Number);
const {createCanvas,Image}=require('@napi-rs/canvas'),window={},devicePixelRatio=1,requestAnimationFrame=f=>queueMicrotask(f);
const box=()=>({dataset:{},style:{setProperty(){}},children:[],classList:{toggle(){}},setAttribute(){},querySelector(){return this},appendChild(a){this.children.push(a)},contains(){return false}});
const canvas=(w,h)=>Object.assign(createCanvas(w,h),{setAttribute(){},style:{},clientWidth:w,clientHeight:h}),group=n=>({children:Array.from({length:n},box)});
const elements={hud:canvas(1,1),sky:canvas(900,700),chart:canvas(300,115),sweep:canvas(296,184),styles:group(2),models:group(2),measure:group(2),effect:group(3),unit:group(2)};
const document={getElementById:id=>elements[id]??=box(),createElement:t=>t==='canvas'?createCanvas(2,2):box()};
const {code}=require('./page.js');
eval(code+`
clearTimeout(sweepTimer);
const o=layouts[area],rings=packing(density/1000,deflected/100,panelDefaults.absorptance/100)(o.root,o.days?o.first.panels[0]:0,o.floor);
console.log(rings.length,density/1000,deflected/100,panelDefaults.absorptance/100,area);
rings.forEach(o=>console.log(o.h,o.n,Array.from({length:64},(_,j)=>[o.x[j],o.y[j]].join(' ')).join(' ')));
`);
