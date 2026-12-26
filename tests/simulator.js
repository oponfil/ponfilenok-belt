// Model and interface checks. Run: node tests/simulator.js   Snapshots go to an OS temporary directory.
// Independent parts can run in parallel: node tests/simulator.js core | pressure | panels | extremes | interface | bands | ribbon
const only=process.argv[2],part=name=>!only||only===name;
if(only&&!['core','pressure','panels','extremes','interface','bands','ribbon'].includes(only))throw Error('unknown part '+only);
const snapDir=require('fs').mkdtempSync(require('path').join(require('os').tmpdir(),'ponfilenok-'));
const requestAnimationFrame=f=>queueMicrotask(f);
const {createCanvas,Image}=require('@napi-rs/canvas'),fs=require('fs'),window={},devicePixelRatio=2;
const box=()=>({dataset:{},contains(){return false},style:{setProperty(){}},children:[],classList:{toggle(){}},click(){this.onclick?.()},setAttribute(k,v){if(k==='data-tip')this.tip=v},querySelector(){return this},appendChild(a){this.children.push(a)},selectedIndex:0});
const cc=(w,h)=>Object.assign(createCanvas(w,h),{setAttribute(){},style:{},clientWidth:w,clientHeight:h});
const elements={hud:cc(1,1),lens:cc(1,1),sky:cc(1024,861),chart:cc(300,115),styles:{children:[box(),box()]},models:{children:[box(),box(),box()]},measure:{children:[box(),box()]},effect:{children:[box(),box(),box()]},unit:{children:[box(),box()]}},document={getElementById:id=>elements[id]??=box(),createElement:t=>t==='canvas'?createCanvas(2,2):box()};
elements.sweep=cc(296,184);const {html,code,tables}=require('./page.js');
// The page adds one button for each area.
eval(code.replace('tex=a;draw()','tex=a;draw();test()')+require('./frame.js')+`
function test(){
let tc=createCanvas(1024,861);
function snap(label){draw();let ctx=tc.getContext("2d");ctx.drawImage(exportFrame(),0,0,1024,861);fs.writeFileSync(label+'.png',tc.toBuffer('image/png'))}

const assert=(v,str)=>{if(!v)throw Error(str)};
const snapshot=name=>snap(snapDir+'/'+name);
// The panel at the angle u of an orbit for the date "phase": its centre in km, the direction of its base and the one across it.
const tile=(t,u,f=panelFrame(sun))=>{const [x,y]=spin(t,u,f),s=t.a*sin(u);return {q:[t.si*s,t.a*cos(u),t.co*s],e:f[0].map((v,i)=>x*v+y*f[1][i]),f:f[0].map((v,i)=>x*f[1][i]-y*v)}};
// A point of a panel for p and q from -0.5 to 0.5, in km from its centre along these directions, and the reverse question.
const inside=(p,q)=>[panelRoot*(p*panel.base+q*panel.shear),panelRoot*q*panel.height];
const hits=(o,m)=>{const y=dot(m,o.f)/panelRoot,x=dot(m,o.e)/panelRoot-y*panel.shear/panel.height;return abs(y)<panel.height/2&&abs(x)<panel.base/2};
const savedRound=g.roundRect.bind(g);
let previewBox;
g.roundRect=(x,y,w,h,...r)=>{
 if(w===210&&h===264){let m=g.getTransform();previewBox=[m.e,m.f,m.a*w,m.d*h].map(v=>Number((v/devicePixelRatio).toFixed(2))).join(',')}
 return savedRound(x,y,w,h,...r)
};
function sharp(){
 fast=false;draw();
 const w=cv.width;
 const high=hud.toBuffer('image/png');
 assert(hud.width===cv.clientWidth*devicePixelRatio&&hud.height===cv.clientHeight*devicePixelRatio,'display resolution');
 fast=true;draw();
 assert(cv.width<w,'3d quality changed');
 assert(high.equals(hud.toBuffer('image/png')),'identical overlay on drag');
 const power=Buffer.from(g.getImageData(hud.width-440,0,440,300).data);
 az+=.8;el-=.18;draw();
 assert(power.equals(Buffer.from(g.getImageData(hud.width-440,0,440,300).data)),'power unchanged on rotation');
 az-=.8;el+=.18;fast=false;draw();
 console.log('Matched full-resolution UI for mode',mode);
}
function verifyPower(){
 const values=series.map(row=>[0,1,2,3,25,26,27,28].reduce((acc,i)=>acc+row[i],0));
 const annual=values.reduce((x,y)=>x+y,0)/180;
 const peak=Math.max(...year.map(received));
 for (let i=0;i<180;i++){
  let p=powerReadings(i);
  assert(Math.abs(+p.electric-values[i]*.30)<.0050001&&Math.abs(+p.solar-values[i])<.0050001,'selected power');
  assert(Math.abs(+p.electricMean-annual*.30)<.0050001&&Math.abs(+p.solarMean-annual)<.0050001,'annual mean');
  assert(p.share===(peak?(100*Math.min(1,values[i]/peak)).toFixed(2)+'%':'—'),'peak');
  assert(p.shareMean===(peak?(100*annual/peak).toFixed(2)+'%':'—'),'mean vs peak')
 }
}
// The page opens with BELT alone made of ribbons of 28.9 km x 17 m.
assert(mode===2&&mask===1&&design==='ribbon 0.4913'&&activeTracks().length===10&&panelCount()===28868024&&powerReadings(phase).electricMean==='5.44','ribbons at the start '+[design,mode,mask,panelCount(),powerReadings(phase).electricMean]);
snapshot('initial');
if(part('ribbon')){
 // Surface opens straight from Ribbons, before any orbits of Rhombi are laid out.
 buttons('models')[2].click();draw();assert(mode===0&&sum(means)>0,'Surface right after the start');buttons('models')[0].click();assert(mode===2&&panelCount()===28868024,'back to Ribbon');
// The tables are those of the files.
 {const file=name=>fs.readFileSync(__dirname+'/../data/ribbon_'+name+'.bin');for(const [name,key] of [['plan','ribbonPlan'],['bands','ribbonBands'],['heat','ribbonHeat']]){const a=file(name);assert(unpack(tables[key],a.length).every((v,i)=>v===a[i]),'table '+key)}}
 // The ready orbits are those that the page calculates for the default properties.
 {const plan=packing.ribbon(panelDefaults.density/1000,panelDefaults.deflected/100,panelDefaults.absorptance/100);
  for(const L of mainRibbons().map(S=>layouts[ribbonName(S)].long)){const a=plan(L,RIBBON,neededGap(300)),b=ribbonPlan.plan(L);assert(a.length===b.length&&a.top===b.top&&a.every((o,i)=>o.h===b[i].h&&abs(o.e-b[i].e)<1e-9),'ready orbits for '+L+' km')}}
 // Ribbons of one orbit keep their gap even where the orbit is slowest, and the rows of BELT are never closer than a length.
 for(const key of mainRibbons().map(ribbonName)){const o=layouts[key];for(const [h,n,e] of o.orbits){const a=(R+h)*(1-0)-o.long/2,step=T/n;assert(o.wide+.0005<=2*(a+(R+h)*e)*Math.tan(step/2)/(1-2*e)+1e-9&&n*(step*a/(1-2*e))>0,'room on the orbit '+[key,h])}
  const b=o.orbits.filter(([h])=>bandAt(h,o.top)===0);assert(b.every(([h],i)=>!i||h-b[i-1][0]>o.long),'step of the rows '+key)}
 // BELT is sunlit all year. Real rays from the whole solar disk to random points of ribbons meet neither Earth nor a ring of another orbit.
 {let seed=5;const random=()=>(seed=seed*16807%2147483647)/2147483647;let free=0;
  for(const key of mainRibbons().map(ribbonName)){const o=layouts[key],list=o.orbits.filter(([h])=>bandAt(h,o.top)===0).map(([h])=>({h,...circleAt(h)}));
   for(let i=0;i<4000;i++){const k=180*random(),S=season(k),f=panelFrame(S),w=T*random(),q=.26656*D/(1-.0167*cos(T*k/180)),v=S.map((s,c)=>s+q*(cos(w)*f[0][c]+sin(w)*f[1][c])),at=floor(list.length*random()),g=list[at],r=g.a+o.long*(random()-.5),u=T*random(),x=[r*g.si*sin(u),r*cos(u),r*g.co*sin(u)];
    const l=Math.hypot(...v),b=dot(x,v)/l;assert(b>=0||dot(x,x)-b*b>R*R,'shadow of Earth '+[key,g.h,k]);
    list.forEach((p,j)=>{if(j===at)return;const t=-(p.co*x[0]-p.si*x[2])/(p.co*v[0]-p.si*v[2]);if(t<=0)return;const d=Math.hypot(...x.map((c,i)=>c+t*v[i]));assert(d<p.a-o.long/2||d>p.a+o.long/2,'shade '+[key,g.h,p.h,k]);free++})}}
  assert(free>1000,'rays past other orbits '+free)}
 // Light: area times the cosine of the angle to the Sun, summed over the orbits.
 {const o=layouts[ribbonName(.4913)];for(const k of [0,40,83,150]){const S=season(k);let p=0;for(const [h,n] of o.orbits)if(bandAt(h,o.top)===0){const {si,co}=circleAt(h);p+=n*o.area*1.361e-6*fluxAt(k)*abs(co*S[0]-si*S[2])}assert(abs(bandPower(ribbonName(.4913),0,1,k)/p-1)<1e-4,'light on the date '+k)}
  assert(abs(sum(means)-17.954)<.002&&abs(received(means)-18.119)<.002,'annual mean '+[sum(means),received(means)]);assert(means[4]===0&&!selfShadow(0)&&!earthShadow(0),'no shade')}
 // Every design works alone and with all belts. The balance of heat closes: Earth and open space get what the belts absorb.
 for(const S of mainRibbons())for(const m of [1,15]){ribbonArea=S;mask=m;update();const all=sum(means);assert(all>9&&all<130&&balance.temperature.every((t,c)=>t===null||t>-30&&t<70)&&balance.toEarth>.5&&balance.toEarth<9,'design '+[S,m,all,balance.toEarth])}
 // The search from the top down finds the tenth orbit of BELT, although it fits only into a few hundred metres of altitude. 29.07 km is
 // the longest ribbon for ten orbits.
 {const plan=packing.ribbon(.3,.3,.9),rows=L=>{const q=plan(L,RIBBON,neededGap(300));return q.filter(o=>bandAt(o.h,q.top)===0)};assert(rows(29).length===10&&rows(29.05).length===10&&rows(29.1).length===9,'ten orbits up to 29.07 km');
  for(const L of [28.7,28.8,28.9,29,29.05]){const b=rows(L);assert(b.length===10&&b[0].h>=1442,'ten orbits for '+L+' km')}}
 // The baseline design has the longest ribbon with ten orbits for every density. These lengths passed the flight of pressure_check.cpp.
 {for(const [m,d,L] of [[1e9,0,28.4],[500,30,28.7],[300,30,28.9],[200,30,28.6],[100,30,26.9],[100,0,0]]){const plan=packing.ribbon(m/1000,d/100,.9),u=plan.usual(RIBBON,neededGap(m));assert(u===L,'length of the baseline design '+[m,d,u])}
  assert(ribbonPlan.plan.usual()===28.9,'ready length');
  const first=buttons('ribbonLabels')[0],set=density=>{Object.assign(panelNow,panelDefaults,{density});update()},chosen=()=>[ribbonArea,+first.dataset.area,$('ribbonSize').textContent].join();mask=1;first.click();
  set(100);assert(chosen()==='0.4573,0.4573,0.457 km² · 26.9 km × 17 m'&&activeTracks().length===10&&!layouts[ribbonName(.4879)],'the length follows the density '+chosen());
  buttons('ribbonLabels')[1].click();set(500);assert(ribbonArea===1&&+first.dataset.area===.4879&&!layouts[ribbonName(.4573)],'a chosen area stays');first.click();
  set(300);assert(chosen()==='0.4913,0.4913,0.491 km² · 28.9 km × 17 m','the default again '+chosen());assert(ribbonList().every((S,i,a)=>!i||S>a[i-1]),'order of the areas')}
 // Other properties: with lighter ribbons and without the deflected light fewer ribbons fit.
 {buttons('ribbonLabels')[0].click();mask=1;const at=q=>{Object.assign(panelNow,panelDefaults,q);update();return [panelCount(),sum(means)]},a=at({}),b=at({density:500}),c=at({density:100});assert(c[0]<a[0]&&a[0]<b[0]&&abs(c[1]-15.308)<.02&&abs(b[1]-18.167)<.02,'density '+[a,b,c]);
  mask=8;const d=at({density:100});assert(abs(d[1]/31.487-1)<.02,'belt D at 100 g/m2 '+d[1]);mask=1;const e=at({deflected:0});assert(abs(e[1]-10.935)<.02,'without deflected light '+e[1]);at({})}
 // The gap follows the density, and the hint shows it in metres.
 {const tip=()=>/([\\d.]+) m apart/.exec($('ribbonRow').tip)[1];ribbonArea=.4913;mask=1;update();assert(tip()==='0.74','gap '+tip());panelNow.density=100;update();assert(tip()==='2.25','gap at 100 g/m2 '+tip());Object.assign(panelNow,panelDefaults);update()}
 // The longest ribbon: a direct search over dates and places of its lower end finds the same length within 1 km, without light pressure
 // and with it. The angle of the half-shadow follows the distance to the Sun.
 for(const [m,d] of [[1e9,0],[300,30],[100,30]]){const plan=packing.ribbon(m/1000,d/100,.9),half=plan.longest/2,q=plan(plan.longest,RIBBON,neededGap(m)),o=q.find(o=>bandAt(o.h,q.top)===0),at=(v,j)=>{const i=floor(j),w=j-i;return v[i%64]*(1-w)+v[(i+1)%64]*w};let clear=1e9;
  for(let i=0;i<720;i++){const s=season(i/4),t=Math.tan(.26656*D/(1-.0167*cos(T*i/720))),x=at(o.x,i*64/720),y=at(o.y,i*64/720);for(let j=0;j<720;j++){const c=cos(T*j/720),u=sin(T*j/720),r=o.a*(1-x*x-y*y)/(1+x*c+y*u)-half,g=r*(c*s[1]+u*(o.si*s[0]+o.co*s[2]));if(g<0)clear=min(clear,sqrt(r*r-g*g)+g*t-R)}}
  assert(clear>-.1&&clear<.6,'the longest ribbon and the half-shadow '+[m,d,2*half,clear])}
 // Controls and the graph.
 {const click=i=>buttons('ribbonLabels')[i].click();click(2);assert(ribbonArea===2&&$('ribbonSize').textContent==='2 km² · 118 km × 17 m'&&$('counts').textContent==='5,954,340 ribbons · 2 orbits','length button '+[$('ribbonSize').textContent,$('counts').textContent]);
  const list=sizeTotals(1);assert(list.length===ribbonList().length&&list.every(p=>p>9&&p<42)&&abs(list[ribbonList().indexOf(2)]-received(means))<1e-6,'graph by area');
  assert(ribbonSizes[0]===.17&&ribbonEnd===10.591&&ribbonBase===.4913&&mainRibbons().join()==='0.4913,1,2,5,10.591'&&mainRibbons().every(S=>ribbonSizes.includes(S)),'areas of ribbons');
  sweep.getBoundingClientRect=()=>({left:0,top:0,width:296,height:184});sweep.setPointerCapture=()=>{};resizePanel({clientX:28});assert(ribbonArea===.17,'left end of the graph');resizePanel({clientX:274});assert(ribbonArea===10.591,'right end of the graph');
  // The arrow keys go to the next area and stop at the ends. The areas are close enough to show each step of the number of orbits.
  sweep.focus=()=>{};const key=(key,more)=>$('packedBox').onkeydown({key,preventDefault(){},...more});key('ArrowRight');assert(ribbonArea===10.591,'the last area');key('ArrowLeft');assert(ribbonArea===10.4,'one area back '+ribbonArea);key('ArrowLeft',{metaKey:true});assert(ribbonArea===10.4,'a key of the browser');
  click(0);key('ArrowRight');assert(ribbonArea===.5&&$('counts').textContent.endsWith('9 orbits'),'the next area');key('ArrowDown');assert(ribbonArea===.4913&&ribbonWish===0,'back to the baseline design');
  {const all=ribbonList(),n=all.map(S=>layouts[ribbonName(S)].orbits.filter(([h])=>bandAt(h,layouts[ribbonName(S)].top)===0).length);assert(all.length>125&&all.every((S,i)=>!i||S/all[i-1]<1.065)&&n.every((v,i)=>!i||all[i]<.3||v<=n[i-1]&&v>=n[i-1]-1),'steps of the area '+n)}resizePanel({clientX:274});
  assert(!$('ribbonRow').hidden&&$('areaRow').hidden&&$('sizeLabels').hidden&&!$('ribbonLabels').hidden,'controls of the tab');
  buttons('models')[1].click();assert(mode===1&&$('ribbonRow').hidden&&!$('areaRow').hidden,'controls of Rhombi');buttons('models')[0].click();assert(mode===2&&ribbonArea===10.591,'the ribbon stays chosen')}
 // 5 km2 is the last button with all four belts. The empty belts of longer ribbons change nothing, and one flat ring never shades itself.
 {ribbonArea=5;mask=15;update();assert(layouts[design].panels.every(n=>n>0),'four belts');ribbonArea=10.591;mask=3;update();assert(clearCore()&&activeTracks().length===1,'an empty belt casts no shadow');
  for(const [S,m] of [[7.6,3],[10.591,9]]){ribbonArea=S;mask=m;phase=168;update();sun=season(phase);const lf=setupLight(sun),t=activeTracks().find(t=>t.band===0),long=layouts[design].long;let dark=0;
   for(let i=0;i<200;i++)for(const k of [-.45,0,.45]){const u=T*i/200,a=(t.a+k*long)/R,p=[a*t.si*sin(u),a*cos(u),a*t.co*sin(u)];dark+=cast(...p,dot(sun,p),lf,false,abs(t.co*sun[0]-t.si*sun[2]))}assert(dark<60,'a ring shades itself '+[S,m,dark])}}
 // The longest ribbon follows the properties. The last button and the end of the graph move with it, and a chosen area that gets too
 // large comes back when it fits again.
 {const last=buttons('ribbonLabels')[4],set=(density,deflected)=>{Object.assign(panelNow,panelDefaults,{density,deflected});update()};mask=1;last.click();
  for(const [density,deflected,S,light] of [[500,30,10.285,39.174],[100,30,12.155,41.298],[300,0,8.109,30.180]]){set(density,deflected);
   assert(ribbonEnd===S&&ribbonArea===S&&+last.dataset.area===S&&abs(sum(means)-light)<.002&&sizeTotals(1).length===ribbonList().length&&abs(sizeAt(274,296)-S)<1e-9,'longest ribbon '+[density,deflected,ribbonEnd,ribbonArea,sum(means)]);
   mask=15;update();assert(sum(means)>light&&balance.temperature[0]<70,'all belts with the longest ribbon');mask=1}
  // ribbon.cpp for the orbits of this design gives 39.17 PW in B and 54.26 PW in D when both are on.
  set(100,30);mask=9;update();assert(abs(means[0]/39.17-1)<.03&&abs(means[3]/54.26-1)<.04,'tables between two lengths '+[means[0],means[3]]);mask=1;
  set(300,30);buttons('ribbonLabels')[3].click();set(100,0);assert(ribbonArea===2.737&&buttons('ribbonLabels')[3].hidden&&+last.dataset.area===2.737,'a smaller limit '+ribbonArea);
  set(300,30);assert(ribbonArea===5&&!buttons('ribbonLabels')[3].hidden&&!Object.keys(layouts).includes(ribbonName(2.737)),'the chosen area comes back')}
 // Drawing: the ribbons lie in the plane of their orbit and cover the right area on the screen, seen along the normal. The gaps are less than a pixel wide.
 {ribbonArea=5;mask=1;update();const t=activeTracks()[0],N=[t.co,0,-t.si].map(v=>-v);phase=0;sun=season(0);const F=dot(N,sun)<0?N.map(v=>-v):N,f=frame(atan2(F[1],F[0]),asin(F[2])),b=target(900,900),r=200;b.ribbons=false;mesh(b,f,r);
  let some=0;for(let i=0;i<b.z.length;i++)if(b.z[i]>-9)some++;const want=T*t.a*layouts[design].long*(r/R)**2;assert(abs(some/want-1)<.03,'area on the screen '+[some,want]);
  for(const [S,m] of [[.4913,1],[.4913,15],[2,15],[10.591,9]]){ribbonArea=S;mask=m;phase=83;az=1.6;el=.5;update();snapshot('ribbon-'+[S,m].join('-'))}}
 // The deflected light: the brightest direction is near the line of the nodes, in the fans of all orbits. Behind the ribbons there is none.
 {ribbonArea=.4913;mask=1;phase=60;update();$('sideView').onclick();for(let i=0;i<60&&abs(sideGoal-sideTo)>.01;i++)draw();const level=view.flash.level,rose=beamRose(lightFrame());assert(level>20&&abs(sum(rose.map((_,i)=>0)))===0&&abs(rose.reduce((a,b)=>a+b)-1)<1e-9,'flash '+level);snapshot('ribbon-side');
  assert(!flashes(view&&frame(az,el)[2].map(v=>-v),panelFrame(sun)),'no flash from behind');setSunView(false)}
 // The lens shows the whole length of a ribbon. Neighbours merge there, because a single one is less than a pixel wide.
 {az=1.19;el=.32;lensOn=true;lensAt=null;draw();const high=layouts[design].long/R*shot.r*lensZoom(shot.r);assert(lensView.ribbons&&abs(high-200)<1,'ribbons in the lens '+high);snapshot('ribbon-lens');lensOn=false}
 phase=83;console.log('Checked ribbons');
 mask=1;ribbonArea=.4913;phase=83;setSunView(false);az=1.19;el=.32;update()
}
// The tab Rhombi opens with the design of the paper: BELT alone, panels of 1 km2. The other checks start from three bands.
buttons('models')[1].click();
assert(panelArea===1&&mode===1&&mask===1&&activeTracks().every(t=>t.band===0)&&activeTracks().reduce((a,t)=>a+t.n,0)===layouts[1].panels[0]&&powerReadings(phase).electricMean==='4.01','start '+[panelArea,mode,mask,powerReadings(phase).electricMean]);
// The rest starts from the layout without light pressure and from panels that deflect nothing.
const defaults={...panelDefaults};
const usePressure=on=>{Object.assign(panelDefaults,on?defaults:{...defaults,deflected:0});Object.assign(panelNow,panelDefaults);efficiency=.3;layoutKey='';layOut();if(!on)setOrbits(null);update()};
assert($('size').textContent==='1 km²','area at the start '+$('size').textContent);
snapshot('satellites');usePressure(false);assert(panelCount()===10708326,'belt without light pressure '+panelCount());mask=7;chooseArea(10000);
if(part('core')){
// The embedded tables unpack to the exact calculated files.
{const file=name=>fs.readFileSync(__dirname+'/../data/'+name+'.bin'),plan=file('layout'),light=file('bands');let p=20,q=0;
 assert(unpack(tables.layout,plan.length).every((v,i)=>v===plan[i])&&unpack(tables.bands,light.length).every((v,i)=>v===light[i]),'tables of the orbits and of the light');
 assert(areas.length===229&&areas.every((S,i)=>!i||S>areas[i-1]&&S<areas[i-1]*3.2)&&mainAreas.every(S=>areas.includes(S)),'areas of the graph '+areas.length);assert(mainAreas.join()==='1,10,100,1000,10000,241000,11750000'&&panelAngle===plan.readDoubleLE(0)&&panelAngle===50&&abs(orbitStep-2.242)<.001&&litMax===241000&&largest===11750000,'seven areas '+mainAreas);
 for(const S of areas){const o=layouts[S],n=plan.readInt32LE(p+16);assert(plan.readDoubleLE(p)===S&&o.root===sqrt(S)&&o.floor===plan.readDoubleLE(p+8)&&o.first.orbits.length===n,'area '+S);
  o.first.orbits.forEach(([h,m],i)=>assert(plan.readDoubleLE(p+20+12*i)===h&&plan.readInt32LE(p+28+12*i)===m,'orbit '+[S,i]));p+=20+12*n;const dates=plan.readInt32LE(p);p+=4+12*dates;
  assert(dates===(o.first.orbits.filter(([h])=>bandAt(h)===0).length===1?180:0)&&!o.days===!dates,'dates of a single orbit '+S);if(S===litMax)assert(o.days.every((v,i)=>i%3===0||!v),'BELT is sunlit all year')
  assert(abs(light.readFloatLE(q)-o.eclipse[0])<1e-12&&abs(light.readFloatLE(q+16)-o.night[0])<1e-12&&abs(light.readFloatLE(q+112)-o.own[0])<1e-12&&o.table[1]===light.readUInt16LE(q+208+2),'light '+S);q+=208+90*39}
 assert(p===plan.length&&q===light.length,'whole tables')}
// The rhombus: area 1, all four sides equal, and the angle of the table.
{const {base,height,shear,side,lean,wide,radius}=panel;assert(abs(base*height-1)<1e-12&&base===side&&abs(Math.hypot(shear,height)-side)<1e-12&&abs(atan2(height,shear)/D-50)<1e-9&&abs(wide*side-1)<1e-12&&abs(2*radius-2*side*cos(50*D/2))<1e-9,'rhombus '+[side,lean])}
// Sunlight: textbook extremes 1/(1-e)^2 and 1/(1+e)^2, mean 1/sqrt(1-e^2), and the annual weights.
assert(abs(flux[0]-(1-.0167)**-2)<1e-12&&abs(flux[90]-(1+.0167)**-2)<1e-12&&abs(meanFlux-(1-.0167**2)**-.5)<1e-9,'sunlight');
assert(dateWeight.length===45&&abs(dateWeight.reduce((a,b)=>a+b)-meanFlux)<1e-12,'date weights');
// Panel properties, temperature and heating of Earth.
{const save=[mask,mode,panelArea],at=(d,m)=>{mask=m;mode=1;panelArea=d;update();return heatBalance(d,m,means)},flat=(d,m,c)=>{const s=heatShares(d,m,c);return [...s.to,s.lit]};
 assert(Buffer.from(heatBytes).equals(fs.readFileSync(__dirname+'/../data/heat.bin')),'heat table');
 // Shares are a valid split, and the exchange between two bands is the same both ways.
 for(const d of mainAreas.slice(0,5))for(const m of [3,7,15])for(let c=0;c<4;c++)if(m>>c&1){
  const s=flat(d,m,c),n=layouts[d].panels;assert(s.slice(0,5).reduce((a,b)=>a+b)<.6&&s[4]>.05&&s[4]<.25&&s[5]<s[4],'shares '+d);
  for(let b=0;b<c;b++)if(m>>b&1){const x=n[c]*s[b],y=n[b]*flat(d,m,b)[c];assert(abs(x-y)<.08*(x+y)/2+.0005*n[c],'reciprocity '+[d,m,b,c,x,y])}}
 // Rays traced here through every single panel of 10,000 km2 give the same shares.
 {const d=10000,rays=6000,seen=[0,1,2].map(()=>Array(5).fill(0));let seed=5;const rnd=()=>(seed=(seed*16807)%2147483647)/2147483647;
  panelArea=d;setGeometry();const when=phase;
  for(let day=0;day<12;day++){phase=day*15+7;sun=season(phase);const s=sun,list=[];
   for(const [h,n] of layouts[d].orbits){if(h>=3272)continue;const t=makeTrack(h,0,n),u0=T*rnd();
    for(let i=0;i<n;i++){const o=tile(t,u0+T*i/n);list.push({...o,band:bandAt(h),z:dot(s,o.q)})}}
   for(let c=0;c<3;c++){const own=list.filter(p=>p.band===c);
    for(let r=0;r<rays/12;r++){const p=own[floor(rnd()*own.length)],[a,b]=inside(rnd()-.5,rnd()-.5),x=p.q.map((v,i)=>v+a*p.e[i]+b*p.f[i]),q=rnd(),w=T*rnd(),z=sqrt(1-q)*(r%2?1:-1),v=s.map((k,i)=>k*z+sqrt(q)*(cos(w)*p.e[i]+sin(w)*p.f[i]));
     const B=dot(x,v),C=dot(x,x)-R*R,sx=dot(s,x);let best=1e18,to=5;if(B<0&&B*B>C){best=-B-sqrt(B*B-C);to=4}
     for(const o of list)if(o!==p){const t=(o.z-sx)/z;if(t>0&&t<best){const m=x.map((k,i)=>k+t*v[i]-o.q[i]);if(hits(o,m)){best=t;to=o.band}}}
     if(to<5)seen[c][to]+=1/rays}}}
  phase=when;sun=season(phase);for(let c=0;c<3;c++){const s=flat(d,7,c);for(let i=0;i<5;i++)assert(abs(s[i]-seen[c][i])<4.5*sqrt(max(s[i],.002)/rays),'heat rays '+[c,i,s[i],seen[c][i]])}}
 // Everything the panels take in leaves to Earth or to space.
 for(const [d,m] of [[1,1],[10000,7],[100,15],[largest,1]]){const h=at(d,m),t0=h.temperature.filter(t=>t!=null);assert(t0.every(t=>t>40&&t<85),'temperatures '+t0);
  assert(h.toEarth>.05*sum(means)&&h.toEarth<.2*sum(means),'heat to Earth');
  // Emissivity changes only the temperature.
  panelNow.emissivity=100;const cold=heatBalance(d,m,means);assert(abs(cold.toEarth-h.toEarth)<1e-12&&cold.temperature.every((t,c)=>t==null||t<h.temperature[c]-5),'emissivity');panelNow.emissivity=85;
  panelNow.onboard=0;const sent=heatBalance(d,m,means);assert(sent.toEarth<h.toEarth*.75&&sent.temperature.every((t,c)=>t==null||t<h.temperature[c]-20),'power sent away');panelNow.onboard=100}
 // A panel far from everything: 0.9 * 1361 = 2 * 0.85 * sigma * T^4 gives 62.7 C. Its neighbours and Earth add a little.
 const alone=(.9*1361*meanFlux/(2*.85*sigma))**.25-273.15;assert(abs(alone-62.6)<.2,'single panel');
 for(const d of [1,litMax,largest]){const t=at(d,1).temperature[0];assert(t>alone+2&&t<alone+14,'BELT temperature '+t)}
 // The fields: limits, electric power, defaults.
 at(10000,7);const before=received(means)*efficiency,line=sizeTotals(7)[areas.indexOf(10000)];setPanel('efficiency',20);
 assert(efficiency===.2&&abs(received(means)*efficiency/before-2/3)<1e-9&&sizeTotals(7)[areas.indexOf(10000)]===line&&abs(line-received(means))<1e-8&&!$('panelReset').hidden,'efficiency');
 setPanel('absorptance',5);assert(panelNow.absorptance===20,'absorptance stays above efficiency');setPanel('efficiency',95);assert(panelNow.efficiency===20,'efficiency stays below absorptance');
 setPanel('onboard',NaN);assert(panelNow.onboard===100,'empty field');
 draw();assert(!$('panelToggle').hidden&&$('panelBox').hidden,'gear');$('panelToggle').onclick();assert(!$('panelBox').hidden,'gear opens');const w0=cv.clientWidth;for(const w of [390,w0]){cv.clientWidth=w;draw();assert(($('panelBox').style.left==='14px')===(w<930),'place of the properties '+w)}$('panelToggle').onclick();assert($('panelBox').hidden,'gear closes');panelOpen=true;
 $('panelReset').onclick();assert(efficiency===.3&&panelNow.absorptance===90&&$('panelReset').hidden,'defaults');usePressure(false);
 mode=0;update();assert($('matrix').innerHTML.includes('°C')&&balance.toEarth>0&&sunlitNow().every(t=>t===null)&&backColors().every((q,c)=>!q===!(mask>>c&1)),'Surface has a heat balance without a single temperature');draw();assert($('panelToggle').hidden&&$('panelBox').hidden,'no panel properties in Surface');panelOpen=false;
 mode=1;mask=0;update();assert(sunlitNow().every(t=>t===null)&&!$('matrix').innerHTML,'no bands');mask=2;panelArea=litMax;update();assert(sunlitNow().every(t=>t===null)&&!$('matrix').innerHTML,'empty band');
 [mask,mode,panelArea]=save;update()}
}
if(part('pressure')){
// Light pressure and deflected light.
{const save=[mask,mode,panelArea],put=q=>{Object.assign(panelNow,panelDefaults,q);efficiency=panelNow.efficiency/100;update()},near=(a,b,what,e=.01)=>assert(abs(a-b)<e,what+' '+a);
 // Without light pressure every area has the orbits of layout.bin in all bands.
 const far=packing(1e9,0,.9);for(const d of areas){const o=layouts[d],a=far(o.root,o.days?o.first.panels[0]:0,o.floor),b=o.first.orbits;assert(a.length===b.length&&a.every((o,i)=>abs(o.h-b[i][0])<.01&&abs(o.n-b[i][1])<=1),'no pressure '+d)}
 usePressure(true);mask=1;mode=1;panelArea=1;update();const o=layouts[1];
 assert(activeTracks().length===221&&panelCount()===9759280&&abs(o.ratio[0]-9759280/10708326)<1e-12&&o.swing[0]>60&&o.swing[0]<67,'orbits of the default design '+[activeTracks().length,panelCount(),o.swing]);
 [.911,.884,.597,.680].forEach((v,c)=>near(o.ratio[c],v,'panels of band '+codes[c],.002));
 assert(abs(sizeTotals(1)[0]-received(means))<1e-3,'power by size');
 // All neighbouring orbits, drawn point by point as ellipses on dates between those of the calculation and seen from the
 // middle and both edges of the solar disk. A and B stay nested, and B stays out of the shadow of Earth. Orbits of C and D
 // keep their distance along the radius. The free gap is what remains between the corners of the panels. The motion is tested in motion.js.
 for(const density of [100,300]){const lay=packing(density/1000,.3,.9)(1),of=c=>lay.filter(o=>bandAt(o.h)===c),at=(v,q)=>{const i=floor(q),w=q-i;return v[i%64]*(1-w)+v[(i+1)%64]*w},STEPS=360;let least=1e9,where=0,shadow=1e9,apart=1e9,pairs=0;
  for(let day=0;day<10;day++){const q=(6.4*day+30.5)%64,s=season(180*q/64),l=sqrt(s[0]**2+s[1]**2),X=[-s[1]/l,s[0]/l,0],Y=[-s[2]*X[1],s[2]*X[0],l];
   for(const c of [0,1]){let last=null;for(const o of of(c)){
    const ex=at(o.x,q),ey=at(o.y,q),ring=Array.from({length:STEPS},(_,n)=>{const c=cos(T*n/STEPS),k=sin(T*n/STEPS),r=o.a*(1-ex*ex-ey*ey)/(1+ex*c+ey*k),p=[r*k*o.si,r*c,r*k*o.co];return [dot(p,X),dot(p,Y),dot(p,s)]}),outer=[],inner=[];
    const s2=1-(o.co*s[0]-o.si*s[2])**2,turn=panel.turn(o.spacing,asin(o.spacing/2/o.a),s2);
    for(const ray of [-.272*D,0,.272*D])for(let n=0;n<24;n++){
     const w=[cos(T*n/24)*cos(ray),sin(T*n/24)*cos(ray),sin(ray)];let top=0,most=-1e9;for(let i=0;i<STEPS;i++){const y=dot(ring[i],w);if(y>most){most=y;top=i}}
     const next=ring[(top+1)%STEPS],back=ring[(top+STEPS-1)%STEPS],a=dot(next,w),b=dot(back,w),bend=a-2*most+b,edge=most-(a-b)**2/(8*bend);
     // The panel at this place, turned by turn * cos^2 u.
     const v=next.map((x,i)=>(x-back[i])/2-(a-b)/(2*bend)*(x+back[i]-2*ring[top][i])),len=sqrt(dot(v,v)),[vx,vy,vz]=v.map(x=>x/len),f=turn*vz*vz/s2,l=sqrt(1-vz*vz),e=(vx*cos(f)-vy*sin(f))/l,g=(vy*cos(f)+vx*sin(f))/l;
     const sides=[[-1,-1],[1,-1],[1,1],[-1,1]].map(([p,q])=>{const x=(p*panel.base+q*panel.shear)/2,y=q*panel.height/2;return (x*e-y*g)*w[0]+(x*g+y*e)*w[1]});outer.push(edge+max(...sides));inner.push(edge+min(...sides))
    }
    if(last){if(!day)pairs++;inner.forEach((v,i)=>{if(v-last[i]<least){least=v-last[i];where=o.h}})}else if(!c)for(const p of ring)if(p[2]<0)shadow=min(shadow,sqrt(p[0]**2+p[1]**2)-R+p[2]*sin(.272*D));
    last=outer}}
   for(const c of [2,3]){const own=of(c);for(let i=0;i+1<own.length;i++){const [a,b]=[own[i],own[i+1]];apart=min(apart,b.h-a.h-sqrt((at(b.x,q)*b.a-at(a.x,q)*a.a)**2+(at(b.y,q)*b.a-at(a.y,q)*a.a)**2))}}}
  assert(least>.005&&shadow>1,'orbits stay nested '+[density,least,where,shadow]);assert(apart>orbitStep-1e-3,'orbits of C and D stay apart '+apart);console.log('light pressure,',density,'g/m2:',pairs,'pairs of A and B, smallest free gap',least.toFixed(4),'km, Earth shadow',shadow.toFixed(1),'km away, C and D',apart.toFixed(3),'km apart')}
 // The deflected light seen from the side on 21 June: nothing outside the fan of 0 to 7 degrees above the panels, the two
 // ends of the ring from most directions, and the whole ring from the side to which the steering beams point.
 {const was=[az,el,phase,mask,mode,panelArea];mode=1;mask=1;panelArea=1;phase=84;sun=season(phase);update();
  const lit=(g,to)=>{setSunView(false);const lf=panelFrame(sun),F=sun.map((v,c)=>v*sin(g*D)+cos(g*D)*(cos(to*D)*lf[0][c]+sin(to*D)*lf[1][c]));az=atan2(F[1],F[0]);el=asin(F[2]);draw();
   if(!view.flash)return null;let on=0,all=0;const X=[];for(let k=0;k<view.z.length;k++)if(view.z[k]>-9)all++;view.flash.glare.forEach((v,i)=>{on+=v*glareStep**2;if(v>.2)X.push(i%view.flash.gw*glareStep-view.ox)});return {share:on/all,X}};
  assert(lit(-1,90)===null&&lit(8,90)===null&&lit(60,90)===null,'no deflected light outside the fan');
  const side=lit(3,90);assert(side.share>.02&&side.share<.3&&side.X.every(x=>abs(x)>shot.r*cv.width/shot.W*1.1)&&side.X.some(x=>x>0)&&side.X.some(x=>x<0),'flashes at both ends '+side.share);snapshot('flashEnds');
  assert(lit(3,270).share>.85,'the whole ring flashes') // the rest is behind Earth
  snapshot('flashRing');
  // The brightness against Earth, as in the paper: for observers far away in the plane of Earth's orbit and 60 degrees from it.
  for(const [lat,low,high,days] of [[0,1.4,2,14],[60,4.4,6.1,28]]){let bright=0,on=0,all=0;
   for(const s of [1,-1])for(let l=0;l<360;l+=20)for(let k=0;k<180;k+=.6){
    const L=T*k/180+282.9*D+.0334*sin(T*k/180),e=23.4393*D,far=[cos(lat*D)*cos(l*D),cos(lat*D)*sin(l*D)*cos(e)-s*sin(lat*D)*sin(e),cos(lat*D)*sin(l*D)*sin(e)+s*sin(lat*D)*cos(e)];
    phase=k;sun=season(k);const w=atan2(sun[1],sun[0])-atan2(cos(e)*sin(L),cos(L)),F=[far[0]*cos(w)-far[1]*sin(w),far[0]*sin(w)+far[1]*cos(w),far[2]],up=dot(F,sun);all++;
    if(up>0&&up<sin(fan.most)){on++;bright+=flashes(F,panelFrame(sun)).level}}
   assert(bright/on>low&&bright/on<high&&abs(on/all*365-days)<2,'brightness of the flash '+[lat,bright/on,on/all*365])}
  // Side view looks into the brightest beam on any date.
  for(const k of [0,84,130]){phase=k;zoom=3;$('sideView').onclick();const up=asin(dot(frame(az,el)[2],sun))/D;assert(!fromSun&&zoom===1&&up>4&&up<5.2&&view.flash.level>10,'side view '+[k,up,view.flash?.level])}
  // The rays of the panel view: shares of all the deflected light. Most of it goes where Side view looks from, some goes everywhere.
  for(const m of [1,15])for(const k of [0,45,83,135]){
   mask=m;phase=k;update();sun=season(k);const lf=panelFrame(sun),rose=beamRose(lf),top=rose.indexOf(max(...rose)),near=rose.reduce((q,v,i)=>q+(min((i-top+ROSE)%ROSE,(top-i+ROSE)%ROSE)<=3?v:0),0);
   assert(rose.length===ROSE&&abs(rose.reduce((a,b)=>a+b)-1)<1e-9&&min(...rose)>1e-4&&near>(m===1?.4:.15),'directions of the deflected light '+[m,k,near,min(...rose)]);
   if(m===1){$('sideView').onclick();const F=frame(az,el)[2],from=atan2(dot(F,lf[1]),dot(F,lf[0])),off=from-T*top/ROSE;assert(abs(off-T*Math.round(off/T))<9*D,'main ray towards Side view '+[k,off/D])}
  }
  // The Surface deflects too: both ends flash, and only on the side that the Sun meets.
  mode=0;mask=1;update();phase=84;
  $('sideView').onclick();assert(view.flash.level>30&&view.flash.level<90&&view.flash.glare.some(v=>v>0),'flash of the Surface '+view.flash.level);snapshot('flashSurface');
  {const lf=panelFrame(sun),around=[];for(let i=0;i<72;i++){const v=T*i/72,F=sun.map((q,c)=>q*sin(fan.lean)+cos(fan.lean)*(cos(v)*lf[0][c]+sin(v)*lf[1][c]));around.push(flashes(F,lf).level)}
   // All light that is not caught again leaves into the ring of directions: power over that of Earth lit by half.
   const mean=around.reduce((a,b)=>a+b)/72,all=received(powerRow(phase))/fluxAt(phase)/(1.361e-6*R*R)/T*2*sin(fan.lean)/sin(fan.most)**2*PI/.25;
   assert(mean>.75*all&&mean<all&&around.some(v=>!v),'light of the Surface '+[mean,all])}
  panelNow.deflected=0;assert(!flashes(frame(az,el)[2],panelFrame(sun)),'no flash of the Surface without deflected light');panelNow.deflected=30;mode=1;update();
  panelNow.deflected=0;layOut();assert(lit(3,270)===null,'nothing deflected');panelNow.deflected=30;layOut();[az,el,phase,mask,mode,panelArea]=was;update()}
 // The controls use altitude order, while the model puts BELT first.
 {const hex=q=>q.map(v=>Math.round(v).toString(16).padStart(2,'0')).join('');
  assert(order.map(c=>hex(bandTones[c])).join() === '276583,938b69,535c70,31275b','blue, cool gold, silver, indigo');
  assert(order.map(c=>hex(sheenColors[c])).join() === '4cc5ff,fff1b6,bdd1ff,896dff','coloured sheen');
  assert(hex(imageColors[0])==='f6faff','cool white solar disk on BELT');
  // The reflection of the Sun: a disk opposite to the Sun in the sky, as large as the Sun and only where there are panels.
  const was=[az,el,phase,mask,mode,panelArea,fromSun];mask=1;mode=1;panelArea=1;phase=83;sun=season(phase);update();fromSun=false;
  const from=angle=>{const lf=panelFrame(sun),F=sun.map((v,c)=>v*cos(angle*D)+lf[0][c]*sin(angle*D));az=atan2(F[1],F[0]);el=asin(F[2]);draw();
   let n=0,x=0,y=0;view.glint?.glare.forEach((v,i)=>{n+=v;x+=v*(i%view.glint.gw+.5);y+=v*(floor(i/view.glint.gw)+.5)});return {share:view.glint?.share??0,x:x/n*glareStep-view.ox,y:view.oy-y/n*glareStep}};
  const colour=()=>{const p=scene.getImageData(0,0,cv.width,cv.height).data,sum=[0,0,0];let n=0;
   for(let k=0;k<view.z.length;k++)if(view.z[k]>-9&&Math.hypot(k%view.w-view.ox,floor(k/view.w)-view.oy)>shot.r*cv.width/shot.W*1.06){n++;for(let i=0;i<3;i++)sum[i]+=p[4*k+i]}
   assert(n>200,'BELT beside Earth '+n);return sum.map(v=>v/n)};
  assert(!from(0).share&&!from(60).share,'no image of the Sun on BELT in Sun view and from the side');
  const off=colour();assert(off[0]>off[1]&&off[0]<1.12*off[1]&&off[1]>1.2*off[2]&&off[1]<1.45*off[2]&&max(...off)<165,'BELT is cool gold '+off);
  const image=from(19),f=shot.f,place=-sunFocus*min(view.w,view.h)/dot(sun,f[2]);snapshot('reflection');
  assert(image.share>.6&&Math.hypot(image.x-place*dot(sun,f[0]),image.y-place*dot(sun,f[1]))<8,'the image is opposite to the Sun '+JSON.stringify([image,place*dot(sun,f[0]),place*dot(sun,f[1])]));
  panelNow.absorptance=99;assert(mirrorStrength()>.3&&mirrorStrength()<.33,'weaker image');panelNow.absorptance=100;assert(!from(19).share,'no image without reflection');panelNow.absorptance=90;
  // On the Surface: a small spot, at the point whose mirror direction leads from the camera to the Sun.
  mode=0;mask=15;update();const spot=from(30),all=view.z.reduce((n,z)=>n+(z>-9),0),lit=view.glint.glare.reduce((n,v)=>n+v,0)*glareStep**2/all;assert(spot.share>.7&&lit>0&&lit<.01,'image of the Sun on the Surface '+[spot.share,lit]);snapshot('reflectionSurface');
  [az,el,phase,mask,mode,panelArea,fromSun]=was;update()}
 usePressure(false);[mask,mode,panelArea]=save;update()}
}
if(part('panels')){
// Panel properties under light pressure.
{const save=[mask,mode,panelArea],put=q=>{Object.assign(panelNow,panelDefaults,q);efficiency=panelNow.efficiency/100;update()},near=(a,b,what,e=.01)=>assert(abs(a-b)<e,what+' '+a);
 usePressure(true);mask=1;mode=1;panelArea=1;update();const o=layouts[1];
 // Every size: whole panels, the bands in order, no edge below 800 km.
 for(const d of areas){const {orbits,panels,root,days}=layouts[d];assert(orbits.every(([h,n],i)=>n>=4&&Number.isInteger(n)&&h>=800+.44*root&&h<TOP-R&&(!i||h-orbits[i-1][0]>orbitStep*root-1e-3)),'orbits '+d);if(days)assert(panels[0]===layouts[d].first.panels[0],'one orbit '+d)}
 // Heavier panels and more deflected light leave more orbits.
 const count=q=>{put(q);return o.ratio[0]};
 near(count({density:100}),.725,'100 g/m2');near(count({density:1000}),.977,'1000 g/m2');near(count({deflected:0}),.39,'nothing deflected',.03);near(count({density:100,deflected:0}),.04,'100 g/m2, nothing deflected',.02);
 // The deflected light does not heat its own panel: 63% of the light is absorbed instead of 90%.
 put({});assert(abs(balance.kept-.63)<1e-12,'heat');
 {const h=balance,single=(.63*1361*meanFlux/(2*.85*sigma))**.25-273.15;assert(h.temperature[0]>single+2&&h.temperature[0]<single+17,'cooler panels '+[h.temperature[0],single]);
  const heat=h.load[0],lost=.85*sigma*(h.temperature[0]+273.15)**4*h.faces[0];assert(abs(heat/lost-1)<.01,'balance '+[heat,lost])}
 // The deflected light leaves as a fan from 90 to 97 degrees: not brighter than the Sun, with sin^2 most = pi sin^2 rho / rho.
 {let solid=0,power=0,lean=0,flat=0;const N=2000,rho=.26656*D;for(let i=0;i<N;i++){const g=fan.most*(i+.5)/N,w=sin(g)*cos(g);solid+=w*fan.most/N*2*rho;power+=w;lean+=w*sin(g);flat+=w*cos(g)}assert(abs(solid/(PI*sin(rho)**2)-1)<1e-4&&abs(fan.most/D-6.94)<.01&&abs(lean/power-fan.lean)<1e-5&&abs(flat/power-fan.flat)<1e-5,'fan '+[solid,fan.most,fan.lean,fan.flat])}
 // Part of it meets other panels and heats them, but not in Surface mode. Its share follows the area of the panels.
 {mask=1;put({});const met=balance.flow[0][0],share=fanShare(1,0,0);assert(share>.088&&share<.097,'fan on BELT '+share);const pure=balance.load[0];panelNow.deflected=0;const without=heatBalance(1,1,means).flow[0][0];panelNow.deflected=30;assert(abs(balance.load[0]-pure)<1e-12&&met>without*.6,'heat of the fan '+[met,without]);
  const total=c=>[0,1,2,3].reduce((s,b)=>s+fanShare(1,c,b),0);[.107,.107,.071,.031].forEach((v,c)=>{near(total(c),v,'light of '+codes[c]+' on panels',.002);near(total(c),fanLost[c],'the same in the layout',.004)});
  for(const d of areas)for(let c=0;c<4;c++)for(let b=0;b<4;b++){const v=fanShare(d,c,b);assert(v>=0&&v<.12,'fan '+[d,c,b,v])}}
 // The table of sparse.cpp for the full bands agrees with heat.cpp.
 for(let c=0;c<4;c++){const a=heatShares(1,1<<c,c);[a.to[c],a.earth,a.lit].forEach((v,i)=>assert(abs(v-atSparse[12*c+8+i])<.004,'heat of a full band '+[c,i,v,atSparse[12*c+8+i]]));const s=sharesOf(1,1<<c,c);assert(s.earth>a.earth&&s.earth<atSparse[12*c+1]*1.02&&s.to[c]<a.to[c],'a sparser band sees more of Earth')}
 // Light against the real orbits of the default design, from "bands orbits".
 for(const [m,want,earth] of [[2,{1:.9893},.00087],[4,{2:.9118},0],[8,{3:.7117},.02161],[7,{0:.9951,1:.9893,2:.9074},.00087],[15,{0:.9441,1:.9456,2:.8352,3:.6762},.02240]]){let e=0;for(let k=0;k<180;k++)e+=takenFromEarth(1,m,k)/ref/180;near(e,earth,'light of Earth '+m,.0004);
  for(const c in want){let v=0;for(let k=0;k<180;k++)v+=flux[k]/180*shareOf(o,+c,m,k);near(v,want[c],'light of '+codes[c]+' in '+m)}}
 // Bands gain light when the others are sparser, but not more than without them.
 {mask=15;put({density:100,deflected:0});const thin=means.slice(0,4).map((v,c)=>v/max(1,o.panels[c])),there=o.panels.slice();usePressure(false);mask=15;update();const full=means.slice(0,4).map((v,c)=>v/layouts[1].panels[c]);for(let c=0;c<4;c++)if(there[c])assert(thin[c]>=full[c]-1e-12&&thin[c]<=1.361e-6*meanFlux+1e-12,'light of a panel '+[c,full[c],thin[c]]);usePressure(true);mask=1;update()}
 usePressure(false);[mask,mode,panelArea]=save;update()}
}
if(part('extremes')){
// Extreme and changed properties of the panels.
{const save=[mask,mode,panelArea],put=q=>{Object.assign(panelNow,panelDefaults,q);efficiency=panelNow.efficiency/100;update()},near=(a,b,what,e=.01)=>assert(abs(a-b)<e,what+' '+a);
 usePressure(true);mask=1;mode=1;panelArea=1;update();const o=layouts[1];
 // Extreme panels: nothing breaks when a band is empty.
 for(const q of [{density:10,deflected:0},{density:10},{density:100000}])for(const m of [1,15]){mask=m;put(q);assert([...means,...sizeTotals(m)].every(v=>Number.isFinite(v)&&v>=0)&&!/NaN|undefined/.test($('matrix').innerHTML),'extreme panels '+JSON.stringify(q))}
 mask=1;put({});
 // Electricity comes only from absorbed light.
 setPanel('efficiency',80);assert(panelNow.efficiency===63,'efficiency limit');setPanel('efficiency',30);
 setPanel('deflected',90);assert(panelNow.deflected===66,'deflection limit');$('panelReset').onclick();assert(panelNow.deflected===30,'defaults');
 setPanel('absorptance',10);assert(panelNow.absorptance===43,'absorptance limit');setPanel('density',1);assert(panelNow.density===50,'density limit');setPanel('density',9999);assert(panelNow.density===5000,'largest density');$('panelReset').onclick();
 // The box holds only the fields. Each row explains itself on hover.
 {const part=html.split('id="panelBox"')[1].split('class="viewTools"')[0];assert((part.match(/<div class="pair"[^>]* data-tip="/g)||[]).length===6&&(part.match(/<input type="number"/g)||[]).length===6&&(part.match(/<input type="range"/g)||[]).length===6&&!/<small (?!>)/.test(part),'panel box')}
 // Sliders: heat follows at once, orbits after the release. The number beside the slider changes at once.
 {const slide=(key,x)=>{$(key+'Range').value=String(x);$(key+'Range').oninput()};
  slide('emissivity',70);assert(panelNow.emissivity===70&&$('emissivity').value===70,'emissivity slider');
  slide('deflected',95);assert(panelNow.deflected===30&&$('deflected').value===66,'deflection slider waits');
  for(const [x,v] of [[0,50],[50,500],[100,5000]]){slide('density',x);assert(panelNow.density===300&&$('density').value===v,'density slider '+x)}
  assert($('deflectedMax').textContent==='66'&&$('deflectedRange').max===66&&$('efficiencyMax').textContent==='63'&&$('absorptanceMin').textContent==='43'&&$('densityMax').textContent==='5,000','ends of the sliders');
  setPanel('efficiency',45);assert($('deflectedMax').textContent==='50'&&$('absorptanceMin').textContent==='65','ends follow the other properties');setPanel('efficiency',30);
  setPanel('density',500);assert(abs($('densityRange').value-50)<1e-9,'slider follows the number');$('panelReset').onclick();assert($('emissivityRange').value===85&&abs(fromSlider('density',$('densityRange').value)-300)<1e-9,'sliders reset')}
 // The curve is calculated one area at a time and then equals the direct one.
 // The orbits of the default panels are ready in data/plan.bin. The page would calculate the same.
 {const was={...panelNow},{density,deflected,absorptance}=panelDefaults;Object.assign(panelNow,panelDefaults);layoutKey='';layOut();assert(lay===prebuilt.plan,'orbits ready');
  const fresh=packing(density/1000,deflected/100,absorptance/100),old='data/plan.bin is out of date ';
  for(const S of areas){const o=layouts[S],a=o.orbits,b=fresh(o.root,o.days?o.first.panels[0]:0,o.floor);assert(a.length===b.length&&b.every((q,i)=>abs(q.h-a[i][0])<1e-6&&q.n===a[i][1]&&abs(q.e-a[i][2])<1e-7),old+S)}
  assert(lay.beams.length===fresh.beams.length&&fresh.beams.every((q,i)=>{const p=lay.beams[i];return p.h===q.h&&q.angle.every((v,j)=>abs(v-p.angle[j])<1e-4&&abs(q.part[j]-p.part[j])<1e-4)}),old+'beams');Object.assign(panelNow,was);layoutKey='';layOut()}
 {setOrbits(lay);const direct=sizeTotals(1).slice();setOrbits(lay);let steps=1;while(!sizeTotals(1,0))steps++;assert(steps>3&&totalsOf[1].every((v,i)=>v===direct[i]),'curve in steps '+steps)}
 // The largest area with an orbit in every band.
 assert(mainAreas.filter(d=>!layouts[d].panels.includes(0)).at(-1)===10000,'10,000 km2 is the largest');
 usePressure(false);[mask,mode,panelArea]=save;update()}
}
if(part('core')){
// Sunlight reflected by Earth.
{const save=[mask,mode,panelArea];
 // Rays traced here through every single panel of BELT at 241,000 km2. Those that reach daylight on Earth
 // give the light on the front side and its change over the year.
 {const d=litMax,rays=60000,got=[0,0],square=[0,0],when=phase;panelArea=d;setGeometry();let seed=11;const rnd=()=>(seed=(seed*16807)%2147483647)/2147483647;
  for(let r=0;r<rays;r++){phase=180*rnd();sun=season(phase);const k=phase,s=sun,[h,n]=layouts[d].orbits.filter(([h])=>bandAt(h)===0)[0];assert(layouts[d].panels[0]===n,'one orbit');
   const t=makeTrack(h,0,n),u0=T*rnd(),place=i=>tile(t,u0+T*i/n);
   const p=place(0),[a,b]=inside(rnd()-.5,rnd()-.5),x=p.q.map((v,i)=>v+a*p.e[i]+b*p.f[i]),q=rnd(),w=T*rnd(),z=sqrt(1-q),v=s.map((k,i)=>k*z+sqrt(q)*(cos(w)*p.e[i]+sin(w)*p.f[i]));
   const B=dot(x,v),C=dot(x,x)-R*R;if(B>=0||B*B<=C)continue;const best=-B-sqrt(B*B-C),day=dot(x.map((c,i)=>c+best*v[i]),s)/R;if(day<=0)continue;
   let free=true;for(let i=1;i<n&&free;i++){const o=place(i),g=dot(s,o.q.map((c,j)=>c-x[j]))/z;if(g>0&&g<best){const m=x.map((c,j)=>c+g*v[j]-o.q[j]);free=!hits(o,m)}}
   if(free)[1,2*cos(T*k/180)].forEach((c,i)=>{got[i]+=day*c/rays;square[i]+=(day*c)**2/rays})}
  phase=when;sun=season(phase);const f=heatShares(d,1,0).front;[0,1].forEach(i=>assert(abs(f[i]-got[i])<4.5*sqrt(square[i]/rays),'reflected light '+[i,f[i],got[i]]));console.log('reflected rays',f.slice(0,2),got)}
 // Size and season: BELT gains more in winter. The front side never sees more than both sides together.
 for(const [m,d] of [[1,1],[7,10000],[15,1],[15,100],[1,largest]]){mask=m;mode=1;panelArea=d;update();for(let c=0;c<4;c++)if(m>>c&1){const part=means[25+c]/means[c],s=heatShares(d,m,c);assert(part>.001&&part<.012,'reflected part '+[m,d,c,part]);assert(s.front[0]<=2*s.lit*1.08+.0005,'both sides '+[m,d,c,s.front[0],s.lit]);assert(series.every(q=>q[25+c]>=0),'never negative')}}
 mask=1;panelArea=1;update();const month=[0,41,83,131].map(k=>series[k][25]/series[k][0]);assert(month[0]>.006&&month[0]<.008&&month[2]>.003&&month[2]<.0045&&month[1]<month[0]&&month[3]>month[2],'season '+month);console.log('reflected by date',month,'mean',means[25]/means[0]);
 // It becomes electricity on the panels, and none of it counts as light lost to shade.
 assert(abs(cycleMetric(series,0,steps).raw[5]-efficiency*(series[5][0]+series[5][25]))<1e-12&&cycleMetric(series,1,steps).peak===0,'power and shading');
 {const all=balance.flow[4][0];panelNow.onboard=0;updateHeat();assert(abs(all-balance.flow[4][0]-efficiency*means[25])<1e-12,'its electricity is not heat when sent away');panelNow.onboard=100;updateHeat()}
 // Surface: heat for every band. BELT warms Earth without shading it.
 mode=0;for(let m=1;m<16;m++){mask=m;update();for(let c=0;c<4;c++)if(m>>c&1){const s=surfaceShares(m,c);assert([...s.to,s.earth,s.lit].every(v=>v>=0)&&sum(s.to)+s.to[4]<.7&&s.earth>.1&&s.earth<.25,'surface shares '+[m,c]);for(let b=0;b<4;b++)assert(m>>b&1||s.to[b]===0,'band off');
   assert(influence(2,0)[c][4]>0&&influence(2,0)[4][c]>0&&means[25+c]>.002*means[c],'heat between Earth and '+codes[c])}
  assert(balance.temperature.every(t=>t===null)&&abs(influence(2,0).reduce((s,r)=>s+(r[4]??0),0)-balance.toEarth)<1e-9,'heat to Earth')}
 mask=1;update();assert(influence(1,0)[0][4]===0&&influence(0,0)[0][4]>5&&influence(0,0)[0][4]===influence(2,0)[0][4],'surface B heats Earth');
 // Its area faces the Sun with the known power: both come from the same surface.
 for(let c=0;c<4;c++)assert(surfacePower(c,83)<areaOf(1,c)*1.361e-6,'surface area');
 [mask,mode,panelArea]=save;update()}
// Panel shading on the annual graph.
{const save=[mask,mode,panelArea],shade=(m,d,s=1)=>{mask=m;mode=s;panelArea=d;update();return cycleMetric(series,1,steps)};
 for(const d of mainAreas.slice(0,6))assert(shade(1,d).peak===0,'BELT is free of shade '+d);
 {const d=largest,q=shade(1,d);assert(q.low===0&&q.peak>0&&q.raw.indexOf(q.peak)>=80&&q.raw.indexOf(q.peak)<=87,'Earth shadow around June '+d);
  // For BELT alone the loss is Earth's shadow only.
  const k=83,part=100*layouts[d].days[3*k+1]/(layouts[d].panels[0]*d);assert(abs(q.raw[k]-part)<1e-4,'loss equals the shadow')}
 for(const m of [2,4,7,15]){const q=shade(m,10000);q.raw.forEach((v,k)=>{let got=0,all=0;for(let c=0;c<4;c++)if(m>>c&1){const n=layouts[10000].panels[c];got+=n*shareOf(layouts[10000],c,m,k);all+=n}assert(abs(v-100*(1-got/all))<.0011,'shading '+m)})}
 // Surface: BELT alone never overlaps itself, A alone loses light only in the season of Earth's shadow.
 assert(shade(1,1,0).peak===0,'surface B');const b=shade(2,1,0);assert(b.low===0&&b.peak>6.5&&b.peak<8,'surface A');assert(shade(15,1,0).low>20,'surface all');
 [mask,mode,panelArea]=save;update()}
// Mutual shading with Earth.
{const near=(a,b,e,name)=>assert(abs(a-b)<=e,name+" "+a+" "+b);const save=[mask,mode,panelArea],set=(m,d,s=1)=>{mask=m;mode=s;panelArea=d;update()},full=c=>layouts[panelArea].panels[c]*panelArea*1.361e-6;
 for(const o of areas.map(S=>layouts[S]))for(let c=0;c<4;c++)slots[c].forEach((s,i)=>{assert(o.night[s]>=0&&o.night[s]<=o.eclipse[c]+1e-6,'never above the time in shadow');for(const [j,t] of slots[c].entries())if((keep[c][i]&keep[c][j])===keep[c][i])assert(o.night[t]<=o.night[s]+1e-6,'more bands leave less to regain')});
 for(const d of mainAreas.slice(0,5)){set(2,d);near(earthShadow(1)+means[1],full(1)*meanFlux,2e-4*full(1),'A loses light to Earth only')}
 set(1,largest);near(earthShadow(0)+means[0],full(0)*meanFlux,1e-3*full(0),'BELT loses light to Earth only');near(means[21],means[4],1e-9,'one band takes all');
 set(1,litMax);assert(!earthShadow(0)&&!means[21],'BELT without shade');
 for(const s of [0,1])for(const m of [3,7,15]){set(m,10000,s);const lone=[0,1,2,3].map(i=>means[21+i]);assert(lone.every(v=>v>=0)&&sum(lone)<=means[4]+.01,'light kept from Earth '+m);assert((m!==15)===!(lone[3]>1),'Outer shades Earth most');const cells=$('matrix').innerHTML.match(/<td/g).length;assert(cells===30,'5 x 5 and the total')}
 // A band alone: Earth's shadow, its own shading and the rest make up the full sunlight.
 for(const [m,c] of [[4,2],[8,3]])for(const d of [1,1000,10000]){set(m,d);near(selfShadow(c)+layouts[d].eclipse[c]*full(c)+means[c],full(c)*meanFlux,4e-4*full(c),'self-shading')}
 for(const o of areas.map(S=>layouts[S]))for(const c of [0,1])assert(slots[c].every(s=>o.own[s]===0),'A and B never shade themselves');
 // Heating: columns add up to all the radiation that arrives. Net combines both effects.
 for(const [m,d] of [[1,1],[7,10000],[15,100]]){set(m,d);const h=balance,heat=influence(2,0),shade=influence(1,0),net=influence(0,0),col=j=>heat.reduce((s,r)=>s+(r[j]??0),0);
  near(col(4),h.toEarth,1e-9,'heat to Earth');for(let c=0;c<4;c++)if(m>>c&1){near(col(c),h.load[c]-means[c]*h.kept,1e-9,'heat to band '+c);assert(heat[c][c]>0&&heat[4][c]>0,'every band receives heat')}
  for(let i=0;i<5;i++)for(let j=0;j<5;j++)if(net[i][j]!==null){near(net[i][j],heat[i][j]+shade[i][j]*(j<4?h.kept:.71),1e-9,'net');const t=influence(0,1)[i][j];assert(abs(t)<1e-9||t>0===net[i][j]>0,'sign')}
  // Degrees: without Earth's radiation the panels would be colder by this amount.
  const e=.85,c=0,T4=q=>(q/(e*sigma))**.25;near(influence(2,1)[4][0],T4(h.load[0]/h.faces[0])-T4((h.load[0]-heat[4][0])/h.faces[0]),1e-9,'degrees')}
 // Totals: heat adds up, shade is the whole difference from full sunlight, net is both.
 for(const [m,d] of [[1,1],[7,10000],[8,1000],[15,100],[1,largest]]){set(m,d);const h=balance,[net,shade,heat]=[0,1,2].map(i=>influenceTotal(i,0)),cells=influence(1,0);
  near(shade[4],-means[4],1e-9,'light lost by Earth');near(net[4],h.toEarth-.71*means[4],1e-9,'net for Earth');
  for(let c=0;c<4;c++){if(!(m>>c&1)){assert(heat[c]===null,'band off');continue}
   const sum=cells.reduce((s,r)=>s+(r[c]??0),0);assert(shade[c]<=sum+1e-9,'the total includes every cell');near(-shade[c],full(c)*meanFlux-means[c],1.01e-4*full(c),'light lost by '+c);
   near(net[c],heat[c]+shade[c]*h.kept,1e-9,'net total');near(heat[c],h.load[c]-means[c]*h.kept,1e-9,'heat total');
   console.log('total',m,d,codes[c],'cells',sum.toFixed(4),'full difference',(means[c]-full(c)*meanFlux).toFixed(4))}}
 for(const m of [7,15]){set(m,1,0);const t=influenceTotal(1,0);for(let c=0;c<4;c++)if(m>>c&1){let open=0;for(let k=0;k<180;k++)open+=openLight(k,1<<c)/180;near(-t[c],open-means[c],1.01e-3*open,'surface total');console.log('surface',m,codes[c],t[c].toFixed(4),(means[c]-open).toFixed(4))}assert(t[4]===-means[4],'surface Earth')}
 for(const i of [0,1,2])for(const j of [0,1]){buttons('effect')[i].click();buttons('unit')[j].click();assert($('matrix').innerHTML.match(/<td/g).length===30&&!/NaN|undefined/.test($('matrix').innerHTML),'table')}
 buttons('effect')[0].click();buttons('unit')[0].click();
 // Surface A never overlaps itself.
 set(2,1,0);let open=0;for(let k=0;k<180;k++)open+=openLight(k)/180;near(earthShadow(1)+means[1],open,1e-3*open,'surface A');
 [mask,mode,panelArea]=save;update()}
// Degrees: 0.8 °C (0.6 to 1.0) for each W/m2, as in the paper.
{const read=()=>totalDetails(4),has=(...a)=>a.forEach(x=>assert(read().includes(x),x+' in '+read()));has('Net: +5.78 PW, +11.30 W/m²','Heating: +5.86 PW, +11.46 W/m²','0.07% of its sunlight','≈ +9.0 °C, likely +6.8 to +11.3','Rough estimate: at such fluxes','counts as 71%');
 assert(totalDetails(0).startsWith('All effects on belt B\\nHeating: +')&&totalDetails(0).includes('counts as 90%')&&$('matrix').innerHTML.includes('data-tip="'+totalDetails(0)),'band details '+totalDetails(0));
 assert(abs(influenceTotal(0,1)[4]-influenceTotal(0,0)[4]*1e15/earthArea*.8)<1e-9,'degrees of Earth');
 const save=[mask,panelArea];mask=1;panelArea=1;update();has('+3.58 W/m²','≈ +2.9 °C, likely +2.1 to +3.6');assert(!read().includes('Rough'),'BELT');[mask,panelArea]=save;update()}
// The Sun behind Earth and next to it.
{const was=[az,el,phase,mask];mask=0;phase=83;sun=season(phase);const lon=atan2(sun[1],sun[0]),lat=asin(sun[2]);
 const look=(da,name)=>{az=lon+PI+da;el=-lat;update();draw();const W=cv.width,H=cv.height,p=sunPoint(W,H,frame(az,el));snapshot(name);return p&&scene.getImageData(Math.round(p[0]),Math.round(p[1]),1,1).data};
 const hidden=look(0,'sunBehind'),seen=look(.4,'sunSeen');assert(seen[0]>245&&seen[1]>235&&seen[2]>200,'the Sun is visible '+seen);assert(hidden[0]<200,'Earth hides the Sun '+hidden);assert(look(PI,'sunNear')===null,'the Sun is behind the camera');
 [az,el,phase,mask]=was;update();draw()}
// The temperatures in Panel view follow the date, with the annual mean between the extremes.
{const was=phase,on=k=>{phase=k;return sunlitNow()};const jan=on(0),jul=on(91);balance.temperature.forEach((t,c)=>{assert((t===null)===(jan[c]===null),'bands with a temperature');if(t!==null)assert(jan[c]>t+2&&jul[c]<t-2&&jan[c]-jul[c]<7,'season '+[jan[c],t,jul[c]])});phase=was}
assert(countBrief(9999)==='9,999'&&countBrief(40259)==='40.3K'&&countBrief(999900)==='1M'&&countBrief(15164219)==='15.2M','short numbers');
// Dark side: hotter panels are brighter and more orange, and with the default panels the scene shows red there.
{for(let t=-200;t<400;t+=5){const a=infraredColor(t),b=infraredColor(t+5);assert(a.every((v,i)=>b[i]>=v-1e-9)&&a[0]>a[1]&&a[0]<=255,'infrared scale '+t)}
 for(let t=36;t<53;t++){const a=infraredColor(t),b=infraredColor(t+1);assert(abs(b[0]-a[0])+abs(b[1]-a[1])>14,'one degree is visible at '+t)}
 usePressure(true);const was=[az,el,phase];sun=season(phase);const lon=atan2(sun[1],sun[0]),hue=()=>{update();draw();const im=scene.getImageData(0,0,cv.width,cv.height).data;let red=0,other=0;for(let k=0;k<view.z.length;k+=7){const x=k%view.w-view.ox,y=(k/view.w|0)-view.oy,q=view.z[k];if(q===-9||Math.hypot(x,y)<view.r)continue;const o=4*k;if(im[o]>1.6*im[o+1]&&im[o]>2.5*im[o+2])red++;else other++}return red/(red+other)};
 az=lon+PI-.5;el=.2;const behind=hue();snapshot('backSide');az=lon+.5;const front=hue();assert(behind>.7&&front<.05,'back '+behind+' front '+front);[az,el,phase]=was;usePressure(false);draw()}
// Surface: the unlit side is red, the lit side is not. The normal comes from the depth of neighbouring pixels.
{const was=[mask,mode,az,el,phase];mask=1;mode=0;
 for(const p of [2,83,140])for(const turn of [0,.8,1.6,2.4,PI,4,5]){
  phase=p;sun=season(p);az=atan2(sun[1],sun[0])+turn;el=turn===0?asin(sun[2]):turn===PI?-asin(sun[2]):.3;update();draw();
  const [U,V,F]=frame(az,el),im=scene.getImageData(0,0,cv.width,cv.height).data,S=[dot(sun,U),dot(sun,V),dot(sun,F)],w=view.w;let right=0,wrong=0,red=0;
  for(let k=w+1;k<view.z.length-w-1;k+=5){
   if(![k,k-1,k+1,k-w,k+w].every(q=>view.z[q]!==-9&&view.id[q]===view.id[k])||Math.hypot(k%w-view.ox,(k/w|0)-view.oy)<view.r*1.01)continue;
   const zx=(view.z[k+1]-view.z[k-1])/2*view.r,zy=-(view.z[k+w]-view.z[k-w])/2*view.r;if(max(abs(zx),abs(zy))>20)continue;
   const facing=(S[2]-zx*S[0]-zy*S[1])/Math.hypot(1,zx,zy);if(abs(facing)<.06)continue;
   const o=4*k,hot=im[o]>1.3*im[o+1];if(hot)red++;if(hot===(facing<0))right++;else wrong++
  }
  const all=right+wrong;assert(all>300&&wrong<.02*all,'sides of the Surface '+[p,turn,right,wrong]);if(turn===0)assert(!red,'from the Sun');if(turn===PI)assert(red===all,'from behind '+[red,all])
 }
 az=atan2(sun[1],sun[0])+2.4;draw();snapshot('surfaceBack');[mask,mode,az,el,phase]=was;sun=season(phase);update();draw()}
// The colour scale runs from the lowest to the highest temperature that the bands really have within the year.
{const was=[mask,mode,panelArea,phase],year=()=>{const all=[];for(let k=0;k<180;k++){phase=k;all.push(...sunlitNow().filter(t=>t!==null))}return [min(...all),max(...all)]},set=(...q)=>{[mode,mask,panelArea]=q;update();return heatRange()};
 usePressure(true);for(const d of [1,litMax]){const q=set(1,1,d),y=year();assert(abs(q[0]-y[0])<.01&&abs(q[1]-y[1])<.01,'scale of the sunlit BELT '+[q,y])}
 for(const [m,d] of [[1,largest],[2,1],[4,1],[8,1],[15,1]]){const q=set(1,m,d),y=year();assert(abs(q[1]-y[1])<.01&&q[0]<-50&&q[0]>-130,'scale with shade '+[m,d,q])}
 for(const m of [1,2,4,8,15]){const q=set(0,m,1);assert(q[0]<-50&&q[0]>-130&&q[1]>40&&q[1]<60,'scale of the Surface '+[m,q])}
 for(const [md,m,d] of [[1,1,1],[1,15,1],[1,1,largest],[0,1,1],[0,15,1]]){const q=set(md,m,d),{place,ticks}=heatTicks(q);assert(ticks.length===4&&ticks.every((t,i)=>!i||t>ticks[i-1]&&place(t)-place(ticks[i-1])>.15)&&place(q[0])===0&&place(q[1])===1,'marks of the scale '+ticks)}
 assert(set(1,0,1)===null,'no scale without bands');[mask,mode,panelArea,phase]=was;usePressure(false);update()}
}
if(part('interface')){
// Three bands with the largest panels that leave no band empty.
assert(panelArea===10000&&mode===1&&mask===7&&new Set(activeTracks().map(t=>t.band)).size===3,'three bands');
snapshot('threeBands');mask=1;chooseArea(litMax);
assert(panelArea===litMax&&activeTracks().length===1&&activeTracks()[0].n===94&&activeTracks()[0].h===2429,'BELT');
assert(!html.includes('Layout')&&!html.includes('Grid ·'),'no layout selector');
assert(influenceTotal(1,0)[4]===-means[4]&&means[4]===0&&influenceTotal(1,0)[0]===0,'packed totals');
assert(influence(1,0)[0][0]===0&&influence(1,0)[0][4]===0&&influence(1,0)[4][0]===0,'BELT has no shading');
console.log($('counts').textContent,$('current').textContent,cycleText, $('powerText').textContent);
snapshot('start');
sizeTotals(1);update();
for(const w of [236,296,340,400]){
 sweep.clientWidth=w;
 sweep.getBoundingClientRect=()=>({left:5.5,width:w-.25});
 areas.forEach((S,i)=>{
  const x=sweepX(S,w);assert(sizeAt(x,w)===S&&(!i||sizeAt((x+sweepX(areas[i-1],w))/2+.01,w)===S),'the nearest area');
  assert(abs(x-(28+(w-50)*Math.log(S)/Math.log(largest)))<1e-8,'x');
  const p=totals[i];if(p)assert(sweepY(p,184)<=161&&sweepY(p,184)>=32,'y inside the plot')
 });
}
sweep.clientWidth=296;
assert(buttons('sizeLabels').map(b=>b.textContent).join('|')==='1|10|100|1K|10K|241K|11.8M','seven areas '+buttons('sizeLabels').map(b=>b.textContent));
// The power axis fits the curve: it fills most of the height, with a margin. All bands together hardly change with the area.
for(const m of [1,3,7,15]){mask=m;sizeTotals(m);update();const some=totals.filter(p=>p>0),hi=sweepY(max(...some),184),lo=sweepY(min(...some),184);assert(hi>32&&lo<161&&(lo-hi)/129>(m===15?.4:.85),'fit '+m+' '+[lo,hi]);assert(powerTicks(184).length>=4,'ticks '+m)}
// Above the power of the smallest panels every doubling takes half the room of the one before.
mask=1;update();{const at=k=>sweepY(powerBase*k,184);assert(powerBase===totals[0]&&abs((at(1)-at(2))/(at(2)-at(4))-2)<1e-9&&at(2)<at(1),'compressed scale')}
// The wheel turns until the curve is ready.
{const kept=totalsOf[1],time=sweepTime;totalsOf[1]=[];sweepTime=-1;drawSweep();assert(!$('sweepSpin').hidden,'wheel');totalsOf[1]=kept;sweepTime=time;drawSweep();assert($('sweepSpin').hidden,'no wheel')}
mask=1;update();
for(let b of buttons('sizeLabels')){
 {const d=+b.dataset.area,own=layouts[d].orbits.filter(([h])=>bandAt(h)===0);assert(b.tip.includes('Belt B holds '+fmt(own.reduce((a,o)=>a+o[1],0))+' of them on '+own.length+' orbit')&&b.tip.includes('A rhombus of '+fmt(d)+' km²'),'preset tip '+d)}
 b.click();assert(panelArea===+b.dataset.area&&$('size').textContent===fmt(panelArea)+' km²','area '+$('size').textContent);
 console.log('Preset',panelArea,$('counts').textContent)
}
chooseArea(litMax);assert(clearCore()&&activeTracks()[0].n===94&&series.every((q,k)=>q[4]===0&&abs(q[0]/flux[k]-94*litMax*1.361e-6)<1e-9),'unshaded limit');
sweep.getBoundingClientRect=()=>({left:5.5,width:295.75});
for(const S of [largest,1000,1]){resizePanel({clientX:5.5+295.75*(sweepX(S,296)+.3)/296});assert(panelArea===S&&clearCore()===(S<=litMax),'drag along the axis '+S)}
for(const wrong of [333,0,NaN,undefined])chooseArea(wrong);assert(panelArea===1,'only the calculated areas');
// Any place of the graph selects the area under it, not only the main ones.
for(const S of [2e4,5.01e5,3.98e6]){resizePanel({clientX:5.5+295.75*sweepX(S,296)/296});assert(abs(Math.log(panelArea/S))<.05&&!mainAreas.includes(panelArea)&&$('size').textContent===fmt(panelArea)+' km²','an area between the buttons '+panelArea)}
chooseArea(litMax);
const before=previewBox;
sharp();
assert($('current').textContent==='20 June'&&cycleText==='Max 9.63 PW on 3 Jan  ·  Min 8.97 PW on 4 Jul'&&cycleMarks.length===2,'date, power follows the distance to the Sun '+cycleText);
verifyPower();

cv.setPointerCapture=chart.setPointerCapture=()=>{};
chart.getBoundingClientRect=()=>({left:0});
let lastCamera;
const originalMesh=mesh;
mesh=(buffer,f,r)=>{if(buffer===view)lastCamera=f;return originalMesh(buffer,f,r)};
$('reset').click();
assert(fromSun&&zoom===1,'sun button');
snapshot('solar');assert(before===previewBox,'Reset resized preview');console.log('Free and Reset x,y,w,h',before,previewBox);
for(let k of [0,39,83,129,174]){
 phase=k;draw();assert(before===previewBox,'season resized preview');
 assert(abs(dot(lastCamera[2],season(k))-1)<1e-12,'camera aligned');
}
cv.onpointerdown({pointerId:1,clientX:100,clientY:100});
cv.onpointermove({clientX:101,clientY:100});cv.onlostpointercapture();
draw();assert(before===previewBox,'drag resized preview');console.log('After rotation',previewBox);assert(!fromSun&&dot(frame(az,el)[2],season(phase))>.9999,'seamless unlock');

assert(!fromSun,'free orbit restored');
phase=83;
cv.onwheel({preventDefault(){},deltaMode:0,deltaY:-100});
assert(zoom>1,'zoom');
$('reset').click();assert(fromSun&&zoom===1,'reset to sun');
console.log('Solar camera passed');
cv.onpointerdown({pointerId:1,clientX:100,clientY:100});
cv.onpointermove({clientX:180,clientY:75});cv.onlostpointercapture();
assert(!fromSun,'drag unlock');
// Side view holds too: it turns with the date to the bright side and lets go when the camera is dragged.
{const was=[phase,mask,mode,panelArea];let lamp=null;$('sideView').classList.toggle=(name,on)=>{if(name==='active')lamp=on};
 const settle=()=>{let n=0;do{draw();n++}while((abs(sin((sideGoal-sideTo)/2))>1e-9||fast)&&n<200);assert(n<200&&!fast,'Side view settles '+n);return n};
 usePressure(true);mode=1;mask=1;panelArea=1;phase=60;update();$('sideView').onclick();assert(onSide&&lamp===true&&!fromSun,'Side view is on');
 for(const k of [84,120,150,156,10,30]){phase=k;settle();const up=asin(dot(frame(az,el)[2],season(k)))/D;assert(up>4&&up<5.2&&view.flash.level>10,'Side view follows the date '+[k,up,view.flash?.level])}
 // A long way takes several frames. A small step is followed at once.
 phase=84;settle();const before=sideTo;phase=84.5;draw();assert(abs(sideTo-before)<12*D,'small step');phase=150;draw();assert(sideTo!==sideGoal&&fast,'no jump');settle();
 mode=0;update();settle();assert(view.flash.level>20,'Side view of the Surface');mode=1;update();settle();
 const seen=[az,el];cv.onpointerdown({pointerId:1,clientX:100,clientY:100});cv.onpointermove({clientX:104,clientY:100});cv.onlostpointercapture();
 assert(!onSide&&lamp===false&&abs(az-seen[0])<.05,'a drag releases Side view');const free=az;phase=60;draw();assert(az===free,'free camera stays');
 $('sideView').onclick();$('reset').click();assert(fromSun&&!onSide&&lamp===false,'Sun view replaces Side view');setSunView(false);
 [phase,mask,mode,panelArea]=was;usePressure(false)}
chart.onpointerdown({pointerId:2,clientX:166.5});chart.onlostpointercapture();
assert(dayAt(yearShare(phase))===floor((166.5-43)/(300-10-43)*yearLength),'scrub');
assert(!html.includes('Play year'),'no playback');
for(let width of [256,300,350,400]){
 chart.clientWidth=width;
 for(let metric of [0,1]){buttons('measure')[metric].click();curve();assert(chart.width===width*devicePixelRatio,'chart sizing')}
}
chart.clientWidth=300;

fs.writeFileSync(snapDir+'/sweep.png',sweep.toBuffer('image/png'));
mainAreas.forEach(d=>{
 const i=areas.indexOf(d);chooseArea(d);phase=83;verifyPower();
 console.log(d,$('counts').textContent,$('current').textContent,$('powerText').textContent,means[4]);
 const n=layouts[d].panels[0],rows=swarmSeries(d,1),avg=rows.reduce((s,row)=>s+received(row),0)/180,low=cycleMetric(year,0).minPercent;
 assert(abs(avg-totals[i])<1e-8&&abs(received(means)-totals[i])<1e-8&&avg>0,'annual mean '+d);
 assert(rows.every((q,k)=>q[4]>=0&&q[0]>=0&&q[0]<=n*d*1.361e-6*flux[k]+.0000001),'range '+d);
 if(d<=litMax)assert(series.every(q=>q[4]===0)&&abs(100*min(...year.map(sum))/max(...year.map(sum))-93.538)<.001&&low>92.9&&low<93.4,'output '+low);
 else{assert(influence(1,0)[4][0]<-1e-4&&influenceTotal(1,0)[0]<-.01&&influenceTotal(1,0)[4]<-.01&&low>85&&low<93,'both shadow directions '+low);assert(activeTracks()[0].n===7&&activeTracks()[0].h===2429,'largest panels')}
 snapshot('panel'+d);if(d>=litMax){$('reset').click();snapshot('solar'+d);setSunView(false)}
});
chooseArea(litMax);
}
if(part('bands')){
// Layout rules for every area. All lengths are in square roots of the area.
let gaps=[9,9];
for(const d of areas){
 const {orbits,panels,table,eclipse,root,days}=layouts[d],apart=(h,n)=>2*(R+h)*sin(PI/n)/root;
 assert(table.length===1755&&eclipse.every(x=>x>=0&&x<1),'record');
 orbits.forEach(([h,n],i)=>{
  const c=bandAt(h),need=c>1?panel.tight:panel.spacing(asin(((R+h)/TOP)**3.5)+23.72*D,(R+h)/root);
  assert(h>=800&&h<TOP-R&&n>=4,'orbit');gaps[0]=min(gaps[0],apart(h,n)/panel.base-1);
  assert(apart(h,n)>=panel.tight*(1-.002/n),'gap along the orbit '+[d,h,n,apart(h,n)]);
  // Neighbours in A and B have room on every date, so the turn never falls back to its largest value.
  if(c<2&&!(days&&!c))for(let i=0;i<=20;i++)assert(panel.turn(apart(h,n),PI/n,sin(asin(((R+h)/TOP)**3.5)+23.72*D)**2*i/20)<panel.lean-1e-9,'room for the turn '+[d,h,i]);
  assert(2*(R+h)*sin(2*PI/n)/root>2*panel.radius,'next but one');
  if(!(days&&!c))assert(apart(h,n)>=need*(1-.002/n)-1e-6&&apart(h,n+1)<need,'orbit is full '+[d,h,n,need]);
  if(i){const q=(h-orbits[i-1][0])/root;gaps[1]=min(gaps[1],q);assert(q>=orbitStep-1e-6,'gap between orbits '+d)}
 });
 // C and D orbits follow each other at the smallest allowed step.
 const high=orbits.filter(([h])=>h>=2434).map(o=>o[0]);
 high.forEach((h,i)=>i&&assert(abs(h-high[i-1]-orbitStep*root)<1e-6,'step'));
 assert(TOP-R-(high.at(-1)??2429)<=orbitStep*root+1e-6||days,'filled to the top')
}
// Independent geometry: corner points of real rhombi. Edges stay 800 km above the
// surface, and one more panel on a single orbit of BELT would shade its neighbour.
// They turn about the line to the Sun by turn * cos^2 u, where u is counted from the end of the long axis of the orbit in the sky.
const corners=(S,t,u,f,turn)=>{
 const s=t.a*sin(u),p=[t.si*s,t.a*cos(u),t.co*s],v=[t.si*cos(u),-sin(u),t.co*cos(u)],[x,y,z]=f.map(q=>dot(v,q)),l=sqrt(1-z*z);
 const s2=1-(t.co*f[2][0]-t.si*f[2][2])**2,w=turn*z*z/s2,a=(x*cos(w)-y*sin(w))/l,b=(y*cos(w)+x*sin(w))/l,J=50*D,side=sqrt(S/sin(J));
 return [[-1,-1],[1,-1],[1,1],[-1,1]].map(([m,n])=>{const X=side/2*(m+n*cos(J)),Y=side/2*n*sin(J),e=X*a-Y*b,h=X*b+Y*a;return p.map((q,i)=>q+e*f[0][i]+h*f[1][i])})
};
// A ring of n panels at the altitude h and the turn that the model gives it on the date k. A single orbit of BELT has its own turns.
const ring=(S,h,n)=>{const {days}=layouts[S],t={...makeTrack(h,0,n),spacing:2*(R+h)*sin(PI/n)/sqrt(S)};return {t,turn:(f,k)=>days&&bandAt(h)===0?days[3*k]:panel.turn(t.spacing,PI/n,1-(t.co*f[2][0]-t.si*f[2][2])**2)}};
const flat=(P,f)=>P.map(v=>[dot(v,f[0]),dot(v,f[1])]);
const meet=(A,B)=>![A,B].some(Q=>[0,1].some(i=>{const nx=Q[i+1][1]-Q[i][1],ny=Q[i][0]-Q[i+1][0],a=A.map(v=>v[0]*nx+v[1]*ny),b=B.map(v=>v[0]*nx+v[1]*ny);return max(...a)<=min(...b)||max(...b)<=min(...a)}));
function lowEdge(d,h,n){let z=1e9;const {t,turn}=ring(d,h,n);for(let k=0;k<180;k+=3){const f=panelFrame(season(k)),w=turn(f,k);for(let i=0;i<360;i++){const P=corners(d,t,i*D,f,w);for(let e=0;e<4;e++)for(let q=0;q<1;q+=.05)z=min(z,Math.hypot(...P[e].map((v,j)=>v+q*(P[(e+1)%4][j]-v))))}}return z-R}
for(const d of [1000,10000,litMax,largest])for(const [h,n] of layouts[d].orbits)if(h<1442||d===largest){const z=lowEdge(d,h,n);assert(z>=799.99,'edge altitude '+d+' '+z);console.log('lowest edge',d,z.toFixed(1))}
const touching=(d,t,n,f,w)=>{for(let i=0;i<360;i++){const A=flat(corners(d,t,i*D,f,w),f);for(let j=1;j<=min(3,n>>1);j++)if(meet(A,flat(corners(d,t,i*D+T*j/n,f,w),f)))return true}return false};
const crowded=(d,h,n)=>{const {t,turn}=ring(d,h,n);for(let k=0;k<180;k+=2){const f=panelFrame(season(k));if(touching(d,t,n,f,turn(f,k)))return true}return false};
// With 4% more panels and one no turn helps in June.
const hopeless=(d,h,n)=>{const {t}=ring(d,h,n),f=panelFrame(season(84));for(let w=0;w<=41;w+=.5)if(!touching(d,t,n,f,w*D))return false;return true};
for(const d of [1000,10000,litMax,largest]){const [h,n]=layouts[d].orbits.filter(([h])=>bandAt(h)===0).at(-1);assert(!crowded(d,h,n),'free of shading '+d);if(d<largest)assert(hopeless(d,h,floor(n*1.04)+1),'exact count '+d)}
console.log('smallest gap along an orbit in sides of the panel and smallest step in roots of the area',gaps.map(x=>x.toFixed(4)).join(', '));
// Power for every size and selection.
const at=(d,m)=>[0,1,2,3].map(c=>m&(1<<c)?bandPower(d,c,m,k0):0);let k0=0;
for(const d of mainAreas)for(k0 of [0,31,83,90,130,179]){
 const o=layouts[d],p=Array.from({length:16},(_,m)=>at(d,m));
 for(let m=1;m<16;m++)for(let c=0;c<4;c++){
  assert(p[m][c]>=0&&p[m][c]<=o.panels[c]*d*1.361e-6*flux[k0]*(1+1e-9),'power range');
  assert(m&(1<<c)||p[m][c]===0,'disabled band');
  // One more band never adds light to another one, but always adds power in total.
  for(let e=0;e<4;e++)if(!(m&(1<<e))&&m&(1<<c))assert(p[m|1<<e][c]<=p[m][c]+1e-9,'another band adds light')
 }
 assert(p[3][0]===p[1][0]&&p[3][1]===p[2][1],'A and B are independent')
}
for(let m=1;m<16;m++){const a=sizeTotals(m);mainAreas.forEach(d=>{const q=swarmSeries(d,m);assert(abs(q.reduce((s,r)=>s+received(r)/180,0)-a[areas.indexOf(d)])<1e-8,'chart matches the series');assert(q.every(r=>r[4]>=0&&r[4]<ref*.2),'Earth loss')})}
// The scene and the power table use separate shading code. Compare them.
// Large panels cast individual shadows: compare the received light itself.
// Small ones use the average veil: compare the light removed by the other bands.
function sceneLight(m){
 mask=m;fast=false;update();
 const lf=panelFrame(sun),seen=[0,0,0,0],all=[0,0,0,0],saved=panelPhase;
 for(let turn=0;turn<(light.thin?1:25);turn++){
  panelPhase=t=>saved(t)+turn*(1+.37*t.k);if(turn){lightCache.scene=null;setupLight(sun)}
  for(const t of activeTracks()){const step=max(1,floor(t.n/200));for(let i=0;i<t.n;i+=step){
   const u=panelPhase(t)+T*i/t.n,s=t.a/R*sin(u);
   // A different point of the panel each time.
   const [co,si]=spin(t,u,lf),[e,g]=inside(((i*.754877666+turn*.31+t.k*.17)%1+1)%1-.5,((i*.569840291+turn*.57+t.k*.41)%1+1)%1-.5).map(v=>v/R),dx=e*co-g*si,dy=e*si+g*co;
   const x=t.si*s+dx*lf[0][0]+dy*lf[1][0],y=t.a/R*cos(u)+dx*lf[0][1]+dy*lf[1][1],z=t.co*s+dx*lf[0][2]+dy*lf[1][2],Z=dotXYZ(lf[2],x,y,z);
   all[t.band]+=step;if(Z<0&&x*x+y*y+z*z-Z*Z<1)continue;seen[t.band]+=step*(clearCore()?1:1-cast(x,y,z,Z,lf,false))
  }}
 }
 panelPhase=saved;lightCache.scene=null;return seen.map((v,c)=>all[c]?v/all[c]:0)
}
for(const d of [1,100,1000,10000])for(const p of [20,83]){
 mode=1;phase=p;panelArea=d;const every=sceneLight(15),thin=light.thin;assert(thin===(d<10000),'kind of shadow');
 for(let c=0;c<4;c++){
  let a=every[c],b=shareOf(layouts[d],c,15,p);
  if(thin||c>1){const own=sceneLight(1<<c)[c],table=shareOf(layouts[d],c,1<<c,p);if(thin){a/=own;b/=table}else assert(abs(own-table)<.02,'scene shading within '+codes[c]+' '+own+' '+table)}
  console.log('shading',d,'km2',codes[c],'date',p,'scene',a.toFixed(3),'table',b.toFixed(3));assert(abs(a-b)<.02,'scene shading')
 }
}
lightCache.scene=null;
// Calendar: solstices and equinoxes of the model fall on their usual dates.
for(const [k,date] of [[0,'3 January'],[37.6,'20 March'],[83.33,'21 June'],[129.48,'22 September'],[173.76,'21 December']])assert(dateText(k,'long')===date,date);
assert(dateText(phaseAt(0),'long')==='1 January'&&dateText(phaseAt(1),'long')==='31 December'&&yearShare(yearDays[0])<.002&&yearShare(yearDays[364])>.997,'the year runs from 1 January to 31 December');
for(let d=0;d<365;d++)assert(dayAt(yearShare(yearDays[d]))===d&&dateText(yearDays[d],'long')===new Date(Date.UTC(2027,0,1+d)).toLocaleDateString('en-GB',{day:'numeric',month:'long',timeZone:'UTC'}),'day '+d);
{const was=phase,press=(key,n)=>{while(n--)chart.onkeydown({key,preventDefault(){}});return dateText(phase,'long')};phase=yearDays[363];assert(press('ArrowRight',1)==='31 December'&&press('ArrowRight',1)==='1 January'&&press('ArrowLeft',2)==='30 December','arrow keys');phase=was}
// Between the calculated dates the values lie on straight lines, on them nothing changes.
{const save=[mask,mode,panelArea];for(const [m,s,d] of [[15,1,10000],[1,1,largest],[15,0,1],[7,1,1]]){mask=m;mode=s;panelArea=d;update();for(const k of [0,41,83,179]){const a=powerRow(k),b=powerRow((k+1)%180),c=powerRow(k+.5);a.forEach((v,i)=>{assert(v===series[k][i],'same on the step');const w=(v/flux[k]+b[i]/flux[(k+1)%180])/2*fluxAt(k+.5);assert(abs(c[i]-w)<=1e-6+(s&&i>4?.02:1e-3)*abs(w),'halfway '+[m,s,d,k,i,c[i],w])})}assert(year.length===365&&abs(year.reduce((x,q)=>x+sum(q)/365,0)/sum(means)-1)<2e-4,'annual mean of the days')}[mask,mode,panelArea]=save;update()}
{const save=[mask,mode,panelArea];mask=15;mode=1;for(const d of [1,100,10000]){panelArea=d;update();for(let c=0;c<4;c++){const l=activeTracks().filter(t=>t.band===c),n=l.reduce((a,t)=>a+t.n,0),x=bandOrbits(c,fmt).join(' · '),shown=bandOrbits(c).join(' · ');assert(/^[0-9,]+(–[0-9,]+)? km · [0-9,]+ orbits? · [0-9.,]+[KM]? panels( · [0-9.,]+K?[/]orbit)?$/.test(shown),'short row of the band '+shown);assert(n===layouts[d].panels[c]&&x.includes(' km · '+fmt(l.length)+' orbit')&&x.includes(fmt(n)+' panels')&&(l.length<2||x.endsWith(fmt(Math.round(n/l.length))+'/orbit')),'orbits of the band '+x);console.log(d,codes[c],bandOrbits(c).join(' · '))}}[mask,mode,panelArea]=save;update()}
for(let k=1;k<180;k++)assert(phaseDate(k)>phaseDate(k-1)&&dateText(k,'long')!==dateText(k-1,'long'),'dates advance');
// Maximum and minimum on the annual graph.
chart.setPointerCapture=()=>{};chart.getBoundingClientRect=()=>({left:20,top:30});let captured=true;chart.hasPointerCapture=()=>captured;
const at2=(x,y)=>({pointerId:1,clientX:20+x,clientY:30+y});
for(const [m,d] of [[15,10000],[2,1000],[8,10000],[15,1],[7,1000],[3,largest]])for(const metric of [0,1]){
 mode=1;mask=m;panelArea=d;buttons('measure')[metric].click();phase=40;update();
 const {raw,peak,low}=cycleMetric(year,metric);assert(cycleMarks.length===2,'two points');
 for(const [i,v] of [[0,peak],[1,low]]){
  const q=cycleMarks[i];assert(abs(raw[q.k]-v)<=1.1e-5*peak,'extreme value');
  phase=40;chart.onpointerdown(at2(q.x+9,q.y-8));assert(phase===q.phase,'press near the point');
  chart.onpointermove(at2(q.x+11,q.y-8));assert(phase===q.phase,'small movements keep it');
  chart.onpointermove(at2(150,60));chart.onpointermove(at2(q.x+3,60));assert(phase===q.phase,'drag is drawn to it');
  chart.onpointermove(at2(q.x+(q.x>200?-8:8),60));assert(phase!==q.phase,'and leaves it');chart.onlostpointercapture();
 }
 assert(cycleText.startsWith('Max ')&&cycleText.includes('Min ')&&cycleText.includes(dateText(yearDays[cycleMarks[1].n>10?cycleMarks[1].to:cycleMarks[1].k],'short')),'summary');
 console.log('bands',m,d,'km2',cycleText);
 if(d===10000&&m===15)fs.writeFileSync(snapDir+'/cycle'+metric+'.png',chart.toBuffer('image/png'))
}
buttons('measure')[0].click();
// Interface.
phase=83;mask=1;mode=1;chooseArea(10000);
// The buttons go by altitude: A, B, C, D. The masks count from BELT.
{const was=[mask,mode,panelArea];mask=15;mode=1;panelArea=10000;update();const table=$('matrix').innerHTML,row=q=>Array.from(q.matchAll(/scope="(?:col|row)"[^>]*>([^<]*)</g),m=>m[1]).join(' ');assert(row(table.split('</thead>')[0])==='A B C D Earth'&&row(table.split('<tbody>')[1].split('</tbody>')[0])==='A B C D Earth','order in the table');
 assert(order.map(i=>codes[i]).join('')==='ABCD'&&order.every((i,at)=>!at||limits[i][0]===limits[order[at-1]][1]),'letters go by altitude');
 for(const [at,bit] of [[0,2],[1,1],[2,4],[3,8]]){mask=0;buttons('bands')[at].onclick();assert(mask===bit,'button '+at)}
 [mask,mode,panelArea]=was;update()}
const band=order.map(i=>buttons('bands')[i]);
for(const i of [1,2,3]){band[i].onclick();verifyPower();assert(mask===2**(i+1)-1,'band on');assert($('sweep')&&activeTracks().every(t=>mask>>t.band&1)&&new Set(activeTracks().map(t=>t.band)).size===i+1,'orbits of the active bands')}
assert(mask===15&&!$('influence').hidden&&influence(1,0)[3][0]<-.1,'all bands');
console.log('All bands',$('counts').textContent,$('powerText').textContent,means[4]);
snapshot('all10000');sharp();
const before15=JSON.stringify(series);buttons('models')[2].click();assert(mode===0&&mask===15,'the selection is shared');buttons('models')[1].click();assert(JSON.stringify(series)===before15,'back');
mask=3;update();assert(influence(1,0)[4][1]<0&&influence(1,0)[1][0]===0&&influence(1,0)[4][0]===0,'A and B are free of mutual shading');
mask=8;update();assert(influence(1,0)[3][3]<-1&&influence(1,0)[3][4]<-1,'shading within D');
mask=4;chooseArea(litMax);update();assert(!activeTracks().length&&sum(means)===0&&!bandOrbits(2).length,'empty band');verifyPower();
for(const [m,d] of [[2,1000],[4,1000],[8,1000],...areas.map(d=>[15,d])]){mask=m;panelArea=d;const a=Date.now();update();console.log('bands',m,d,'km2',$('counts').textContent,$('powerText').textContent.slice(0,60),Date.now()-a,'ms');verifyPower();snapshot('bands'+m+'-'+d);if(m!==2)fs.writeFileSync(snapDir+'/sweep'+m+'.png',sweep.toBuffer('image/png'))}
}
if(part('core')){
mask=7;mode=1;chooseArea(10000);update();
for(const [w,h] of [[390,604],[785,700]]){
 cv.clientWidth=w;cv.clientHeight=h;setSunView(false);draw();const normalSize=previewBox;$('reset').click();assert(normalSize===previewBox,'viewport reset');setSunView(false);draw();
 const a=createCanvas(w,h);a.getContext('2d').drawImage(exportFrame(),0,0,w,h);
 fs.writeFileSync(snapDir+'/view'+w+'.png',a.toBuffer('image/png'));
}
cv.clientWidth=1024;cv.clientHeight=861;draw();
fs.writeFileSync(snapDir+'/chart.png',chart.toBuffer('image/png'));
const withShadow=cv.toBuffer('image/png'),savedCast=cast;cast=()=>0;draw();const withoutShadow=cv.toBuffer('image/png');cast=savedCast;
assert(!withShadow.equals(withoutShadow),'shadow rendering');

const prev=mask;mode=0;mask=0;update();verifyPower();assert(powerReadings(83).share==='—','no bands');
assert($('influence').hidden&&!$('matrix').innerHTML,'empty shading');
mask=2;update();assert(!$('influenceTabs').hidden&&/Earth acts on belt A\\nHeating: \+[^"]*\\nShading: −/.test($('matrix').innerHTML),'single band');

mask=prev;update();
buttons('models')[2].click();verifyPower();sharp();assert(mode===0&&sum(means)>0,'film');
assert(!$('influence').hidden&&/Belt A acts on belt B\\nHeating: [^"]*\\nShading: /.test($('matrix').innerHTML),'film matrix');
assert(totalDetails(4).includes('\\nShading: '+signed(-means[4],2)+' PW, '+pw(means[4]*100/(ref*meanFlux))+'% of its sunlight\\nNet: '),'film loss '+totalDetails(4));
mask=1;buttons('models')[1].click();chooseArea(litMax);
assert(mode===1&&mask===1&&panelArea===litMax,'restored');
assert(!$('influenceTabs').hidden,'packed reset');
for(let d of mainAreas){panelArea=d;setGeometry();for(let t of tracks){
 for(let k=0;k<180;k+=15){
  const S=season(k),f=panelFrame(S),u=.123*k;
  const [a,b]=spin(t,u,f);
  assert(Math.abs(a*a+b*b-1)<1e-9,'frame');
 }
}}
}
clearTimeout(sweepTimer);console.log('snapshots',snapDir);console.log('passed');
}
`)
