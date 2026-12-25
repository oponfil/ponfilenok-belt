// Writes the orbits of the default panels for all areas, so that the page does not calculate them whenever it opens.
// Run after a build: node tests/default_plan.js > plan.bin && mv plan.bin data/    Then build again.
// Little-endian: 3 float64 with the density in g/m2, the deflected share and the absorptance in %; uint32 CRC-32 of layout.bin;
// int32 number of areas, for each its float64 km2, int32 number of orbits, then float64 altitudes, int32 panels and float32
// eccentricities of the orbits; int32 number of altitudes for the steering beam, for each the float64 altitude, 64 uint16
// directions in 1e-4 radians and 64 uint16 shares of the deflected light in 1e-4.
const {createCanvas,Image}=require('@napi-rs/canvas'),window={},devicePixelRatio=1,requestAnimationFrame=f=>queueMicrotask(f);
const box=()=>({dataset:{},style:{setProperty(){}},children:[],classList:{toggle(){}},setAttribute(){},querySelector(){return this},appendChild(a){this.children.push(a)},contains(){return false}});
const canvas=(w,h)=>Object.assign(createCanvas(w,h),{setAttribute(){},style:{},clientWidth:w,clientHeight:h}),group=n=>({children:Array.from({length:n},box)});
const elements={hud:canvas(1,1),sky:canvas(900,700),chart:canvas(300,115),sweep:canvas(296,184),styles:group(2),models:group(3),measure:group(2),effect:group(3),unit:group(2)};
const document={getElementById:id=>elements[id]??=box(),createElement:t=>t==='canvas'?createCanvas(2,2):box()};
const crc=require('zlib').crc32(require('fs').readFileSync(require('path').resolve(__dirname,'../data/layout.bin'))),{code}=require('./page.js');
eval(code+`
clearTimeout(sweepTimer);
const {density,deflected,absorptance}=panelDefaults,out=[],put=(type,...v)=>out.push(Buffer.from(type.from(v).buffer));
// Calculated here, not taken from the table of the page.
const plan=packing(density/1000,deflected/100,absorptance/100);setOrbits(plan);
put(Float64Array,density,deflected,absorptance);put(Uint32Array,crc);put(Int32Array,areas.length);
for(const S of areas){const q=layouts[S].orbits;put(Float64Array,S);put(Int32Array,q.length);put(Float64Array,...q.map(o=>o[0]));put(Int32Array,...q.map(o=>o[1]));put(Float32Array,...q.map(o=>o[2]))}
put(Int32Array,plan.beams.length);
for(const b of plan.beams){put(Float64Array,b.h);for(const v of [b.angle,b.part])put(Uint16Array,...Array.from(v,x=>Math.round(x*1e4)))}
process.stdout.write(Buffer.concat(out));
`);
