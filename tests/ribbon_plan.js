// Writes the orbits of the ribbons for the default density, deflected share and absorptance, for all lengths of the graph.
// Run after a build: node tests/ribbon_plan.js > ribbon_plan.bin && mv ribbon_plan.bin data/   Then run model/ribbon.cpp and build again.
// Little-endian: 3 float64 with the density in g/m2, the deflected share and the absorptance in %; int32 number of lengths, for each
// float64 length in km, float64 gap between neighbours on an orbit in km, float64 highest altitude of BELT, int32 number of orbits, their float64 altitudes and float32 eccentricities;
// int32 number of altitudes for the steering beam, for each the float64 altitude, 64 uint16 directions in 1e-4 radians and
// 64 uint16 shares of the deflected light in 1e-4.
const {createCanvas,Image}=require('@napi-rs/canvas'),window={},devicePixelRatio=1,requestAnimationFrame=f=>queueMicrotask(f);
const box=()=>({dataset:{},style:{setProperty(){}},children:[],classList:{toggle(){}},setAttribute(){},querySelector(){return this},appendChild(a){this.children.push(a)},contains(){return false}});
const canvas=(w,h)=>Object.assign(createCanvas(w,h),{setAttribute(){},style:{},clientWidth:w,clientHeight:h}),group=n=>({children:Array.from({length:n},box)});
const elements={hud:canvas(1,1),sky:canvas(900,700),chart:canvas(300,115),sweep:canvas(296,184),styles:group(2),models:group(3),measure:group(2),effect:group(3),unit:group(2)};
const document={getElementById:id=>elements[id]??=box(),createElement:t=>t==='canvas'?createCanvas(2,2):box()};
const {code}=require('./page.js');
// The lengths for the seven main areas, 8 more for each factor of ten up to 40 km and 28 above, where every length changes the number of orbits.
const main=[10,20,50,100,200,300,500],lengths=[...main];
for(const [from,to,n] of [[10,40,8],[40,500,28]]){const steps=Math.round(n*Math.log10(to/from));for(let i=1;i<steps;i++){const v=+(from*(to/from)**(i/steps)).toPrecision(3);if(main.every(m=>Math.abs(v/m-1)>.03))lengths.push(v)}}
lengths.sort((a,b)=>a-b);
eval(code+`
clearTimeout(sweepTimer);
{const {density,deflected,absorptance}=panelDefaults,out=[],put=(type,...v)=>out.push(Buffer.from(type.from(v).buffer)),plan=packing.ribbon(density/1000,deflected/100,absorptance/100);
put(Float64Array,density,deflected,absorptance);put(Int32Array,lengths.length);
for(const L of lengths){const gap=neededGap(density),q=plan(L,RIBBON,gap);put(Float64Array,L,gap,q.top);put(Int32Array,q.length);put(Float64Array,...q.map(o=>o.h));put(Float32Array,...q.map(o=>o.e))}
put(Int32Array,plan.beams.length);
for(const b of plan.beams){put(Float64Array,b.h);for(const v of [b.angle,b.part])put(Uint16Array,...Array.from(v,x=>Math.round(x*1e4)))}
process.stdout.write(Buffer.concat(out))}
`);
