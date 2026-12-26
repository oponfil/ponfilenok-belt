// Writes the orbits of the ribbons for the default density, deflected share and absorptance, for all lengths of the graph.
// Run after a build: node tests/ribbon_plan.js > ribbon_plan.bin && mv ribbon_plan.bin data/   Then run model/ribbon.cpp and build again.
// Little-endian: 3 float64 with the density in g/m2, the deflected share and the absorptance in %; int32 number of lengths, for each
// float64 length in km, float64 gap between neighbours on an orbit in km, float64 highest altitude of BELT, int32 number of orbits, their float64 altitudes and float32 eccentricities;
// int32 number of altitudes for the steering beam, for each the float64 altitude, 64 uint16 directions in 1e-4 radians and
// 64 uint16 shares of the deflected light in 1e-4; float64 longest ribbon and float64 ribbon of the baseline design with these properties in km.
const {createCanvas,Image}=require('@napi-rs/canvas'),window={},devicePixelRatio=1,requestAnimationFrame=f=>queueMicrotask(f);
const box=()=>({dataset:{},style:{setProperty(){}},children:[],classList:{toggle(){}},setAttribute(){},querySelector(){return this},appendChild(a){this.children.push(a)},contains(){return false}});
const canvas=(w,h)=>Object.assign(createCanvas(w,h),{setAttribute(){},style:{},clientWidth:w,clientHeight:h}),group=n=>({children:Array.from({length:n},box)});
const elements={hud:canvas(1,1),sky:canvas(900,700),chart:canvas(300,115),sweep:canvas(296,184),styles:group(2),models:group(3),measure:group(2),effect:group(3),unit:group(2)};
const document={getElementById:id=>elements[id]??=box(),createElement:t=>t==='canvas'?createCanvas(2,2):box()};
const {code}=require('./page.js');
eval(code+`
clearTimeout(sweepTimer);
{const {density,deflected,absorptance}=panelDefaults,out=[],put=(type,...v)=>out.push(Buffer.from(type.from(v).buffer)),plan=packing.ribbon(density/1000,deflected/100,absorptance/100);
// The areas of the graph in km2 are round numbers, close enough together to show each step of the number of orbits: every row holds the first
// area, the last one and the step. The baseline design and the longest ribbon come on top. Lighter ribbons can be longer than the longest one with the default properties. Their orbits
// are those of the first of these lighter designs, in g/m2 and % of deflected light, that can be so long.
const usual=plan.usual(RIBBON,neededGap(density)),special=[usual,plan.longest],lengths=[...special],lighter=[[200,30],[100,30],[50,30],[50,15]].map(([m,d])=>packing.ribbon(m/1000,d/100,absorptance/100)),end=lighter.at(-1).longest;
for(const [from,to,step] of [[.17,.49,.01],[.5,.975,.025],[1,1.95,.05],[2,4.9,.1],[5,10.4,.2],[10.5,30,.5]])for(let i=0;i<=Math.round((to-from)/step);i++){const S=+(from+i*step).toFixed(3),L=S/RIBBON;if(L<end&&special.every(m=>Math.abs(L/m-1)>.001))lengths.push(L)}
lengths.push(end);
lengths.sort((a,b)=>a-b);
put(Float64Array,density,deflected,absorptance);put(Int32Array,lengths.length);
for(const L of lengths){const gap=neededGap(density),q=(L>plan.longest?lighter.find(p=>p.longest>=L):plan)(L,RIBBON,gap);put(Float64Array,L,gap,q.top);put(Int32Array,q.length);put(Float64Array,...q.map(o=>o.h));put(Float32Array,...q.map(o=>o.e))}
put(Int32Array,plan.beams.length);
for(const b of plan.beams){put(Float64Array,b.h);for(const v of [b.angle,b.part])put(Uint16Array,...Array.from(v,x=>Math.round(x*1e4)))}
put(Float64Array,plan.longest,usual);
process.stdout.write(Buffer.concat(out))}
`);
