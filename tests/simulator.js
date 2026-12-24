// Model and interface checks. Run: node tests/simulator.js   Snapshots go to an OS temporary directory.
// Independent parts can run in parallel: node tests/simulator.js core | pressure | panels | extremes | interface | bands
const only=process.argv[2],part=name=>!only||only===name;
if(only&&!['core','pressure','panels','extremes','interface','bands'].includes(only))throw Error('unknown part '+only);
const snapDir=require('fs').mkdtempSync(require('path').join(require('os').tmpdir(),'ponfilenok-'));
const requestAnimationFrame=f=>queueMicrotask(f);
const {createCanvas,Image}=require('@napi-rs/canvas'),fs=require('fs'),window={},devicePixelRatio=2;
const box=()=>({contains(){return false},style:{setProperty(){}},children:[],classList:{toggle(){}},click(){this.onclick?.()},setAttribute(k,v){if(k==='data-tip')this.tip=v},querySelector(){return this},appendChild(a){this.children.push(a)},selectedIndex:0});
const cc=(w,h)=>Object.assign(createCanvas(w,h),{setAttribute(){},style:{},clientWidth:w,clientHeight:h});
const elements={hud:cc(1,1),sky:cc(1024,861),chart:cc(300,115),styles:{children:[box(),box()]},models:{children:[box(),box()]},measure:{children:[box(),box()]},effect:{children:[box(),box(),box()]},unit:{children:[box(),box()]}},document={getElementById:id=>elements[id]??=box(),createElement:t=>t==='canvas'?createCanvas(2,2):box()};
elements.sweep=cc(296,184);const html=fs.readFileSync(require('path').resolve(__dirname, '../ponfilenok-belt.html'),'utf8');
const presets=Array.from(html.split('id="sizeLabels"')[1].split('</div>')[0].matchAll(/<button[^>]*>([0-9]+)<\/button>/g),m=>+m[1]);
elements.sizeLabels={children:presets.map(textContent=>({...box(),textContent}))};
const code=html.split('<script>')[1].split('</script>')[0];
eval(code.replace('tex=a;draw()','tex=a;draw();test()')+require('./frame.js')+`
function test(){
// The curve of all sizes takes about a second for each design, so it is calculated only where a check reads it.
const curves=on=>{sweepTime=on?Infinity:0;if(on)update()};sweepTime=0;update();
let tc=createCanvas(1024,861);
function snap(label){draw();let ctx=tc.getContext("2d");ctx.drawImage(exportFrame(),0,0,1024,861);fs.writeFileSync(label+'.png',tc.toBuffer('image/png'))}

const assert=(v,str)=>{if(!v)throw Error(str)};
const snapshot=name=>snap(snapDir+'/'+name);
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
// The page opens with the design of the paper: BELT alone, 1 x 1 km panels. The other checks start from three bands.
assert(coreSide===1&&mode===1&&mask===1&&activeTracks().every(t=>t.band===0)&&activeTracks().reduce((a,t)=>a+t.n,0)===layouts[1].panels[0]&&powerReadings(phase).electricMean==='3.22','start '+[coreSide,mode,mask,powerReadings(phase).electricMean]);
// The rest starts from the layout without light pressure and from panels that deflect nothing.
const defaults={...panelDefaults};
const usePressure=on=>{Object.assign(panelDefaults,on?defaults:{...defaults,deflected:0});Object.assign(panelNow,panelDefaults);efficiency=.3;layoutKey='';layOut();if(!on)setOrbits(null);update()};
assert(/id="size" value="1"/.test(html),'size field at the start');
snapshot('initial');usePressure(false);assert(panelCount()===8534830&&powerReadings(phase).electricMean==='3.51','belt without light pressure');mask=7;chooseSide(331);
if(part('core')){
// The embedded tables unpack to the exact calculated files.
{const fs=require('fs'),large=fs.readFileSync(__dirname+'/../data/large.bin'),f=[];
 assert(Buffer.from(bandBytes).equals(fs.readFileSync(__dirname+'/../data/bands.bin')),'bands table');
 for(let at=0,d=142;at<large.length;at+=4+360*4,d++){
  const n=large.readInt32LE(at);assert(layouts[d].panels[0]===n,'one orbit '+d);
  for(let i=0;i<360;i++){const v=large.readFloatLE(at+4+4*i);if(d>430)f.push(v);else assert(v===0,'sunlit up to 430 km')}
 }
 assert(f.length===coreShadows.length&&f.every((v,i)=>v===coreShadows[i]),'large table')}
// Sunlight: textbook extremes 1/(1-e)^2 and 1/(1+e)^2, mean 1/sqrt(1-e^2), and the annual weights.
assert(abs(flux[0]-(1-.0167)**-2)<1e-12&&abs(flux[90]-(1+.0167)**-2)<1e-12&&abs(meanFlux-(1-.0167**2)**-.5)<1e-9,'sunlight');
assert(dateWeight.length===45&&abs(dateWeight.reduce((a,b)=>a+b)-meanFlux)<1e-12,'date weights');
// Panel properties, temperature and heating of Earth.
{const save=[mask,mode,coreSide],at=(d,m)=>{mask=m;mode=1;coreSide=d;update();return heatBalance(d,m,means)},flat=(d,m,c)=>{const s=heatShares(d,m,c);return [...s.to,s.lit]};
 assert(Buffer.from(heatBytes).equals(fs.readFileSync(__dirname+'/../data/heat.bin')),'heat table');
 // Shares are a valid split, and the exchange between two bands is the same both ways.
 for(const d of [1,2,10,60,100,200,331])for(const m of [3,7,15])for(let c=0;c<4;c++)if(m>>c&1){
  const s=flat(d,m,c),n=layouts[d].panels;assert(s.slice(0,5).reduce((a,b)=>a+b)<.6&&s[4]>.05&&s[4]<.25&&s[5]<s[4],'shares '+d);
  for(let b=0;b<c;b++)if(m>>b&1){const x=n[c]*s[b],y=n[b]*flat(d,m,b)[c];assert(abs(x-y)<.08*(x+y)/2+.0005*n[c],'reciprocity '+[d,m,b,c,x,y])}}
 // Rays traced here through every single square at 331 km give the same shares.
 {const d=331,rays=6000,seen=[0,1,2].map(()=>Array(5).fill(0));let seed=5;const rnd=()=>(seed=(seed*16807)%2147483647)/2147483647;
  for(let day=0;day<12;day++){const s=season(day*15+7),list=[];
   for(const [h,n] of layouts[d].orbits){if(h>=3272)continue;const t=makeTrack(h,0,n),u0=T*rnd();
    for(let i=0;i<n;i++){const u=u0+T*i/n,q=[t.a*sin(u)*t.si,t.a*cos(u),t.a*sin(u)*t.co];let e=[cos(u)*t.si,-sin(u),cos(u)*t.co];const k=dot(e,s);e=e.map((v,i)=>v-k*s[i]);const l=sqrt(dot(e,e));e=e.map(v=>v/l);
     list.push({q,e,f:[s[1]*e[2]-s[2]*e[1],s[2]*e[0]-s[0]*e[2],s[0]*e[1]-s[1]*e[0]],band:bandAt(h),z:dot(s,q)})}}
   for(let c=0;c<3;c++){const own=list.filter(p=>p.band===c);
    for(let r=0;r<rays/12;r++){const p=own[floor(rnd()*own.length)],a=d*(rnd()-.5),b=d*(rnd()-.5),x=p.q.map((v,i)=>v+a*p.e[i]+b*p.f[i]),q=rnd(),w=T*rnd(),z=sqrt(1-q)*(r%2?1:-1),v=s.map((k,i)=>k*z+sqrt(q)*(cos(w)*p.e[i]+sin(w)*p.f[i]));
     const B=dot(x,v),C=dot(x,x)-R*R,sx=dot(s,x);let best=1e18,to=5;if(B<0&&B*B>C){best=-B-sqrt(B*B-C);to=4}
     for(const o of list)if(o!==p){const t=(o.z-sx)/z;if(t>0&&t<best){const m=x.map((k,i)=>k+t*v[i]-o.q[i]);if(abs(dot(m,o.e))<d/2&&abs(dot(m,o.f))<d/2){best=t;to=o.band}}}
     if(to<5)seen[c][to]+=1/rays}}}
  for(let c=0;c<3;c++){const s=flat(d,7,c);for(let i=0;i<5;i++)assert(abs(s[i]-seen[c][i])<4.5*sqrt(max(s[i],.002)/rays),'heat rays '+[c,i,s[i],seen[c][i]])}}
 // Everything the panels take in leaves to Earth or to space.
 for(const [d,m] of [[1,1],[331,7],[100,15],[3035,1]]){const h=at(d,m),t0=h.temperature.filter(t=>t!=null);assert(t0.every(t=>t>40&&t<85),'temperatures '+t0);
  assert(h.toEarth>.05*sum(means)&&h.toEarth<.2*sum(means),'heat to Earth');
  // Emissivity changes only the temperature.
  panelNow.emissivity=100;const cold=heatBalance(d,m,means);assert(abs(cold.toEarth-h.toEarth)<1e-12&&cold.temperature.every((t,c)=>t==null||t<h.temperature[c]-5),'emissivity');panelNow.emissivity=85;
  panelNow.onboard=0;const sent=heatBalance(d,m,means);assert(sent.toEarth<h.toEarth*.75&&sent.temperature.every((t,c)=>t==null||t<h.temperature[c]-20),'power sent away');panelNow.onboard=100}
 // A panel far from everything: 0.9 * 1361 = 2 * 0.85 * sigma * T^4 gives 62.7 C. Its neighbours and Earth add a little.
 const alone=(.9*1361*meanFlux/(2*.85*sigma))**.25-273.15;assert(abs(alone-62.6)<.2,'single panel');
 for(const d of [1,430,3035]){const t=at(d,1).temperature[0];assert(t>alone+2&&t<alone+14,'BELT temperature '+t)}
 // The fields: limits, electric power, defaults.
 at(331,7);const before=received(means)*efficiency,line=sizeTotals(7)[330];setPanel('efficiency',20);
 assert(efficiency===.2&&abs(received(means)*efficiency/before-2/3)<1e-9&&sizeTotals(7)[330]===line&&abs(line-received(means))<1e-8&&!$('panelReset').hidden,'efficiency');
 setPanel('absorptance',5);assert(panelNow.absorptance===20,'absorptance stays above efficiency');setPanel('efficiency',95);assert(panelNow.efficiency===20,'efficiency stays below absorptance');
 setPanel('onboard',NaN);assert(panelNow.onboard===100,'empty field');
 draw();assert(!$('panelToggle').hidden&&$('panelBox').hidden,'gear');$('panelToggle').onclick();assert(!$('panelBox').hidden,'gear opens');const w0=cv.clientWidth;for(const w of [390,w0]){cv.clientWidth=w;draw();assert(($('panelBox').style.left==='14px')===(w<930),'place of the properties '+w)}$('panelToggle').onclick();assert($('panelBox').hidden,'gear closes');panelOpen=true;
 $('panelReset').onclick();assert(efficiency===.3&&panelNow.absorptance===90&&$('panelReset').hidden,'defaults');usePressure(false);
 mode=0;update();assert($('matrix').innerHTML.includes('°C')&&balance.toEarth>0&&sunlitNow().every(t=>t===null)&&backColors().every((q,c)=>!q===!(mask>>c&1)),'Surface has a heat balance without a single temperature');draw();assert($('panelToggle').hidden&&$('panelBox').hidden,'no panel properties in Surface');panelOpen=false;
 mode=1;mask=0;update();assert(sunlitNow().every(t=>t===null)&&!$('matrix').innerHTML,'no bands');mask=2;coreSide=1000;update();assert(sunlitNow().every(t=>t===null)&&!$('matrix').innerHTML,'empty band');
 [mask,mode,coreSide]=save;update()}
}
if(part('pressure')){
// Light pressure and deflected light.
{const save=[mask,mode,coreSide],put=q=>{Object.assign(panelNow,panelDefaults,q);efficiency=panelNow.efficiency/100;update()},near=(a,b,what,e=.01)=>assert(abs(a-b)<e,what+' '+a);
 // Without light pressure every size has the orbits of bands.bin in all bands.
 const far=packing(1e9,0,.9);for(const d of sizes){const a=far(d,layouts[d].first.panels[0]),b=layouts[d].first.orbits;assert(a.length===b.length&&a.every((o,i)=>abs(o.h-b[i][0])<.01&&abs(o.n-b[i][1])<=1),'no pressure '+d)}
 usePressure(true);mask=1;mode=1;coreSide=1;update();const o=layouts[1];
 assert(activeTracks().length===196&&panelCount()===7851909&&abs(o.ratio[0]-7851909/8534830)<1e-12&&o.swing[0]>60&&o.swing[0]<67,'orbits of the default design '+[activeTracks().length,panelCount(),o.swing]);
 [.920,.877,.608,.691].forEach((v,c)=>near(o.ratio[c],v,'panels of band '+codes[c],.002));
 assert(abs(sizeTotals(1)[0]-received(means))<1e-3,'power by size');
 // All neighbouring orbits, drawn point by point as ellipses on dates between those of the calculation and seen from the
 // middle and both edges of the solar disk. A and B stay nested, and B stays out of the shadow of Earth. Orbits of C and D
 // keep their distance along the radius. Shading would begin at a gap of 1.0065 km. The motion is tested in motion.js.
 for(const density of [100,300]){const lay=packing(density/1000,.3,.9)(1),of=c=>lay.filter(o=>bandAt(o.h)===c),at=(v,q)=>{const i=floor(q),w=q-i;return v[i%64]*(1-w)+v[(i+1)%64]*w},STEPS=360;let least=1e9,where=0,shadow=1e9,apart=1e9,pairs=0;
  for(let day=0;day<10;day++){const q=(6.4*day+30.5)%64,s=season(180*q/64),l=sqrt(s[0]**2+s[1]**2),X=[-s[1]/l,s[0]/l,0],Y=[-s[2]*X[1],s[2]*X[0],l];
   for(const c of [0,1]){let last=null;for(const o of of(c)){
    const ex=at(o.x,q),ey=at(o.y,q),ring=Array.from({length:STEPS},(_,n)=>{const c=cos(T*n/STEPS),k=sin(T*n/STEPS),r=o.a*(1-ex*ex-ey*ey)/(1+ex*c+ey*k),p=[r*k*o.si,r*c,r*k*o.co];return [dot(p,X),dot(p,Y),dot(p,s)]}),edge=[];
    for(const ray of [-.272*D,0,.272*D])for(let n=0;n<24;n++){const u=cos(T*n/24)*cos(ray),v=sin(T*n/24)*cos(ray),w=sin(ray),f=p=>p[0]*u+p[1]*v+p[2]*w;let top=0,most=-1e9;for(let i=0;i<STEPS;i++){const y=f(ring[i]);if(y>most){most=y;top=i}}const a=f(ring[(top+1)%STEPS]),b=f(ring[(top+STEPS-1)%STEPS]);edge.push(most-(a-b)**2/(8*(a-2*most+b)))}
    if(last){if(!day)pairs++;edge.forEach((v,i)=>{if(v-last[i]<least){least=v-last[i];where=o.h}})}else if(!c)for(const p of ring)if(p[2]<0)shadow=min(shadow,sqrt(p[0]**2+p[1]**2)-R+p[2]*sin(.272*D));
    last=edge}}
   for(const c of [2,3]){const own=of(c);for(let i=0;i+1<own.length;i++){const [a,b]=[own[i],own[i+1]];apart=min(apart,b.h-a.h-sqrt((at(b.x,q)*b.a-at(a.x,q)*a.a)**2+(at(b.y,q)*b.a-at(a.y,q)*a.a)**2))}}}
  assert(least>1.0065&&shadow>1,'orbits stay nested '+[density,least,where,shadow]);assert(apart>Math.SQRT2+1.1,'orbits of C and D stay apart '+apart);console.log('light pressure,',density,'g/m2:',pairs,'pairs of A and B, smallest gap',least.toFixed(3),'km, Earth shadow',shadow.toFixed(1),'km away, C and D',apart.toFixed(3),'km apart')}
 // The deflected light seen from the side on 21 June: nothing outside the fan of 0 to 7 degrees above the panels, the two
 // ends of the ring from most directions, and the whole ring from the side to which the steering beams point.
 {const was=[az,el,phase,mask,mode,coreSide];mode=1;mask=1;coreSide=1;phase=84;sun=season(phase);update();
  const lit=(g,to)=>{setSunView(false);const lf=panelFrame(sun),F=sun.map((v,c)=>v*sin(g*D)+cos(g*D)*(cos(to*D)*lf[0][c]+sin(to*D)*lf[1][c]));az=atan2(F[1],F[0]);el=asin(F[2]);draw();
   if(!view.flash)return null;let on=0,all=0;const X=[];for(let k=0;k<view.z.length;k++)if(view.z[k]>-9)all++;view.flash.glare.forEach((v,i)=>{on+=v*glareStep**2;if(v>.2)X.push(i%view.flash.gw*glareStep-view.ox)});return {share:on/all,X}};
  assert(lit(-1,90)===null&&lit(8,90)===null&&lit(60,90)===null,'no deflected light outside the fan');
  const side=lit(3,90);assert(side.share>.02&&side.share<.3&&side.X.every(x=>abs(x)>shot.r*cv.width/shot.W*1.1)&&side.X.some(x=>x>0)&&side.X.some(x=>x<0),'flashes at both ends '+side.share);snapshot('flashEnds');
  assert(lit(3,270).share>.85,'the whole ring flashes') // the rest is behind Earth
  snapshot('flashRing');
  // The brightness against Earth, as in the paper: for observers far away in the plane of Earth's orbit and 60 degrees from it.
  for(const [lat,low,high,days] of [[0,1,1.6,14],[60,3,4.8,28]]){let bright=0,on=0,all=0;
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
  panelNow.deflected=0;layOut();assert(lit(3,270)===null,'nothing deflected');panelNow.deflected=30;layOut();[az,el,phase,mask,mode,coreSide]=was;update()}
 // The sunlit side is dark in every band and equally bright for the eye. BELT is blue, the others keep the hue of their labels.
 {for(const q of bandTones)assert(abs(sqrt(.2126*q[0]**2+.7152*q[1]**2+.0722*q[2]**2)-beltTone)<.01&&max(...q)<110,'all bands equally dark '+q);
  assert(bandTones[0][2]>1.4*bandTones[0][1]&&bandTones[0][1]>1.4*bandTones[0][0],'BELT is blue '+bandTones[0]);
  bandTones.slice(1).forEach((q,c)=>[1,3,5].forEach((i,k)=>assert(abs(q[k]/max(...q)-parseInt(colors[c+1].slice(i,i+2),16)/max(...[1,3,5].map(i=>parseInt(colors[c+1].slice(i,i+2),16))))<1e-9,'hue of band '+(c+1))));
  // The reflection of the Sun: a disk opposite to the Sun in the sky, as large as the Sun and only where there are panels.
  const was=[az,el,phase,mask,mode,coreSide,fromSun];mask=1;mode=1;coreSide=1;phase=83;sun=season(phase);update();fromSun=false;
  const from=angle=>{const lf=panelFrame(sun),F=sun.map((v,c)=>v*cos(angle*D)+lf[0][c]*sin(angle*D));az=atan2(F[1],F[0]);el=asin(F[2]);draw();
   let n=0,x=0,y=0;view.glint?.glare.forEach((v,i)=>{n+=v;x+=v*(i%view.glint.gw+.5);y+=v*(floor(i/view.glint.gw)+.5)});return {share:view.glint?.share??0,x:x/n*glareStep-view.ox,y:view.oy-y/n*glareStep}};
  const colour=()=>{const p=scene.getImageData(0,0,cv.width,cv.height).data,sum=[0,0,0];let n=0;
   for(let k=0;k<view.z.length;k++)if(view.z[k]>-9&&Math.hypot(k%view.w-view.ox,floor(k/view.w)-view.oy)>shot.r*cv.width/shot.W*1.06){n++;for(let i=0;i<3;i++)sum[i]+=p[4*k+i]}
   assert(n>200,'BELT beside Earth '+n);return sum.map(v=>v/n)};
  assert(!from(0).share&&!from(60).share,'no image of the Sun on BELT in Sun view and from the side');
  const off=colour();assert(off[2]>1.3*off[1]&&off[1]>1.3*off[0]&&max(...off)<130,'BELT is dark blue '+off);
  const image=from(19),f=shot.f,place=-sunFocus*min(view.w,view.h)/dot(sun,f[2]);snapshot('reflection');
  assert(image.share>.6&&Math.hypot(image.x-place*dot(sun,f[0]),image.y-place*dot(sun,f[1]))<8,'the image is opposite to the Sun '+JSON.stringify([image,place*dot(sun,f[0]),place*dot(sun,f[1])]));
  panelNow.absorptance=99;assert(mirrorStrength()>.3&&mirrorStrength()<.33,'weaker image');panelNow.absorptance=100;assert(!from(19).share,'no image without reflection');panelNow.absorptance=90;
  // On the Surface: a small spot, at the point whose mirror direction leads from the camera to the Sun.
  mode=0;mask=15;update();const spot=from(30),all=view.z.reduce((n,z)=>n+(z>-9),0),lit=view.glint.glare.reduce((n,v)=>n+v,0)*glareStep**2/all;assert(spot.share>.7&&lit>0&&lit<.01,'image of the Sun on the Surface '+[spot.share,lit]);snapshot('reflectionSurface');
  [az,el,phase,mask,mode,coreSide,fromSun]=was;update()}
 usePressure(false);[mask,mode,coreSide]=save;update()}
}
if(part('panels')){
// Panel properties under light pressure.
{const save=[mask,mode,coreSide],put=q=>{Object.assign(panelNow,panelDefaults,q);efficiency=panelNow.efficiency/100;update()},near=(a,b,what,e=.01)=>assert(abs(a-b)<e,what+' '+a);
 usePressure(true);mask=1;mode=1;coreSide=1;update();const o=layouts[1];
 // Every size: whole panels, the bands in order, no edge below 800 km.
 for(const d of sizes){const {orbits,panels}=layouts[d];assert(orbits.every(([h,n],i)=>n>=4&&Number.isInteger(n)&&h>=800+d/2&&h<TOP-R&&(!i||h-orbits[i-1][0]>2.544*d-1e-3)),'orbits '+d);if(d>141)assert(panels[0]===layouts[d].first.panels[0],'one orbit '+d)}
 // Heavier panels and more deflected light leave more orbits.
 const count=q=>{put(q);return o.ratio[0]};
 near(count({density:100}),.740,'100 g/m2');near(count({density:1000}),.980,'1000 g/m2');near(count({deflected:0}),.39,'nothing deflected',.03);near(count({density:100,deflected:0}),.04,'100 g/m2, nothing deflected',.02);
 // The deflected light does not heat its own panel: 63% of the light is absorbed instead of 90%.
 put({});assert(abs(balance.kept-.63)<1e-12,'heat');
 {const h=balance,single=(.63*1361*meanFlux/(2*.85*sigma))**.25-273.15;assert(h.temperature[0]>single+2&&h.temperature[0]<single+14,'cooler panels '+[h.temperature[0],single]);
  const heat=h.load[0],lost=.85*sigma*(h.temperature[0]+273.15)**4*h.faces[0];assert(abs(heat/lost-1)<.01,'balance '+[heat,lost])}
 // The deflected light leaves as a fan from 90 to 97 degrees: not brighter than the Sun, with sin^2 most = pi sin^2 rho / rho.
 {let solid=0,power=0,lean=0,flat=0;const N=2000,rho=.26656*D;for(let i=0;i<N;i++){const g=fan.most*(i+.5)/N,w=sin(g)*cos(g);solid+=w*fan.most/N*2*rho;power+=w;lean+=w*sin(g);flat+=w*cos(g)}assert(abs(solid/(PI*sin(rho)**2)-1)<1e-4&&abs(fan.most/D-6.94)<.01&&abs(lean/power-fan.lean)<1e-5&&abs(flat/power-fan.flat)<1e-5,'fan '+[solid,fan.most,fan.lean,fan.flat])}
 // Part of it meets other panels and heats them, but not in Surface mode. Its share follows the area of the panels.
 {mask=1;put({});const met=balance.flow[0][0],share=fanShare(1,0,0);assert(share>.07&&share<.08,'fan on BELT '+share);const pure=balance.load[0];panelNow.deflected=0;const without=heatBalance(1,1,means).flow[0][0];panelNow.deflected=30;assert(abs(balance.load[0]-pure)<1e-12&&met>without*.6,'heat of the fan '+[met,without]);
  const total=c=>[0,1,2,3].reduce((s,b)=>s+fanShare(1,c,b),0);[.090,.094,.055,.0265].forEach((v,c)=>{near(total(c),v,'light of '+codes[c]+' on panels',.002);near(total(c),fanLost[c],'the same in the layout',.004)});
  for(const d of [4,150,1000,3000])for(let c=0;c<4;c++)for(let b=0;b<4;b++){const v=fanShare(d,c,b);assert(v>=0&&v<.12,'fan '+[d,c,b,v])}}
 // The table of sparse.cpp for the full bands agrees with heat.cpp.
 for(let c=0;c<4;c++){const a=heatShares(1,1<<c,c);[a.to[c],a.earth,a.lit].forEach((v,i)=>assert(abs(v-atSparse[12*c+8+i])<.004,'heat of a full band '+[c,i,v,atSparse[12*c+8+i]]));const s=sharesOf(1,1<<c,c);assert(s.earth>a.earth&&s.earth<atSparse[12*c+1]*1.02&&s.to[c]<a.to[c],'a sparser band sees more of Earth')}
 // Light against the real orbits of the default design at 1 km, from "bands layout".
 for(const [m,want,earth] of [[2,{1:.9894},.00071],[4,{2:.9170},0],[8,{3:.7136},.01798],[7,{0:.9959,1:.9894,2:.9135},.00071],[15,{0:.9533,1:.9528,2:.8540,3:.6843},.01863]]){let e=0;for(let k=0;k<180;k++)e+=takenFromEarth(1,m,k)/ref/180;near(e,earth,'light of Earth '+m,.0004);
  for(const c in want){let v=0;for(let k=0;k<180;k++)v+=flux[k]/180*shareOf(o,+c,m,k);near(v,want[c],'light of '+codes[c]+' in '+m)}}
 // Bands gain light when the others are sparser, but not more than without them.
 {mask=15;put({density:100,deflected:0});const thin=means.slice(0,4).map((v,c)=>v/max(1,o.panels[c])),there=o.panels.slice();usePressure(false);mask=15;update();const full=means.slice(0,4).map((v,c)=>v/layouts[1].panels[c]);for(let c=0;c<4;c++)if(there[c])assert(thin[c]>=full[c]-1e-12&&thin[c]<=1.361e-6*meanFlux+1e-12,'light of a panel '+[c,full[c],thin[c]]);usePressure(true);mask=1;update()}
 usePressure(false);[mask,mode,coreSide]=save;update()}
}
if(part('extremes')){
// Extreme and changed properties of the panels.
{const save=[mask,mode,coreSide],put=q=>{Object.assign(panelNow,panelDefaults,q);efficiency=panelNow.efficiency/100;update()},near=(a,b,what,e=.01)=>assert(abs(a-b)<e,what+' '+a);
 usePressure(true);mask=1;mode=1;coreSide=1;update();const o=layouts[1];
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
 // The curve of all sizes is calculated in short steps and then equals the direct one.
 {const direct=sizeTotals(1).slice();setOrbits(lay);let steps=0;while(!sizeTotals(1,5))steps++;assert(steps>3&&totalsOf[1].every((v,i)=>v===direct[i]),'curve in steps '+steps)}
 // The largest size with an orbit in every band.
 assert(sizes.filter(d=>!layouts[d].panels.includes(0)).at(-1)===228,'228 km is the largest');
 usePressure(false);[mask,mode,coreSide]=save;update()}
}
if(part('core')){
// Sunlight reflected by Earth.
{const save=[mask,mode,coreSide];
 // Rays traced here through every single square of BELT at 331 km. Those that reach daylight on Earth
 // give the light on the front side and its change over the year.
 {const d=331,rays=60000,got=[0,0],square=[0,0];let seed=11;const rnd=()=>(seed=(seed*16807)%2147483647)/2147483647;
  for(let r=0;r<rays;r++){const k=180*rnd(),s=season(k),[h,n]=layouts[d].orbits.filter(([h])=>bandAt(h)===0)[0];assert(layouts[d].panels[0]===n,'one orbit');
   const t=makeTrack(h,0,n),u0=T*rnd(),place=i=>{const u=u0+T*i/n,q=[t.a*sin(u)*t.si,t.a*cos(u),t.a*sin(u)*t.co];let e=[cos(u)*t.si,-sin(u),cos(u)*t.co];const k=dot(e,s);e=e.map((v,i)=>v-k*s[i]);const l=sqrt(dot(e,e));e=e.map(v=>v/l);return {q,e,f:[s[1]*e[2]-s[2]*e[1],s[2]*e[0]-s[0]*e[2],s[0]*e[1]-s[1]*e[0]]}};
   const p=place(0),a=d*(rnd()-.5),b=d*(rnd()-.5),x=p.q.map((v,i)=>v+a*p.e[i]+b*p.f[i]),q=rnd(),w=T*rnd(),z=sqrt(1-q),v=s.map((k,i)=>k*z+sqrt(q)*(cos(w)*p.e[i]+sin(w)*p.f[i]));
   const B=dot(x,v),C=dot(x,x)-R*R;if(B>=0||B*B<=C)continue;const best=-B-sqrt(B*B-C),day=dot(x.map((c,i)=>c+best*v[i]),s)/R;if(day<=0)continue;
   let free=true;for(let i=1;i<n&&free;i++){const o=place(i),g=dot(s,o.q.map((c,j)=>c-x[j]))/z;if(g>0&&g<best){const m=x.map((c,j)=>c+g*v[j]-o.q[j]);free=!(abs(dot(m,o.e))<d/2&&abs(dot(m,o.f))<d/2)}}
   if(free)[1,2*cos(T*k/180)].forEach((c,i)=>{got[i]+=day*c/rays;square[i]+=(day*c)**2/rays})}
  const f=heatShares(d,1,0).front;[0,1].forEach(i=>assert(abs(f[i]-got[i])<4.5*sqrt(square[i]/rays),'reflected light '+[i,f[i],got[i]]));console.log('reflected rays',f.slice(0,2),got)}
 // Size and season: BELT gains more in winter. The front side never sees more than both sides together.
 for(const [m,d] of [[1,1],[7,331],[15,1],[15,100],[1,3035]]){mask=m;mode=1;coreSide=d;update();for(let c=0;c<4;c++)if(m>>c&1){const part=means[25+c]/means[c],s=heatShares(d,m,c);assert(part>.001&&part<.012,'reflected part '+[m,d,c,part]);assert(s.front[0]<=2*s.lit*1.08+.0005,'both sides '+[m,d,c,s.front[0],s.lit]);assert(series.every(q=>q[25+c]>=0),'never negative')}}
 mask=1;coreSide=1;update();const month=[0,41,83,131].map(k=>series[k][25]/series[k][0]);assert(month[0]>.006&&month[0]<.008&&month[2]>.003&&month[2]<.0045&&month[1]<month[0]&&month[3]>month[2],'season '+month);console.log('reflected by date',month,'mean',means[25]/means[0]);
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
 [mask,mode,coreSide]=save;update()}
// Panel shading on the annual graph.
{const save=[mask,mode,coreSide],shade=(m,d,s=1)=>{mask=m;mode=s;coreSide=d;update();return cycleMetric(series,1,steps)};
 for(const d of [1,100,331,430])assert(shade(1,d).peak===0,'BELT is free of shade '+d);
 for(const d of [500,1000,3035]){const q=shade(1,d);assert(q.low===0&&q.peak>0&&q.raw.indexOf(q.peak)>=80&&q.raw.indexOf(q.peak)<=87,'Earth shadow around June '+d);
  // For BELT alone the loss is Earth's shadow only.
  const k=83,part=100*coreShadows[shadowIndex(d,k)]/(layouts[d].panels[0]*d*d);assert(abs(q.raw[k]-part)<1e-4,'loss equals the shadow')}
 for(const m of [2,4,7,15]){const q=shade(m,331);q.raw.forEach((v,k)=>{let got=0,all=0;for(let c=0;c<4;c++)if(m>>c&1){const n=layouts[331].panels[c];got+=n*shareOf(layouts[331],c,m,k);all+=n}assert(abs(v-100*(1-got/all))<.0011,'shading '+m)})}
 // Surface: BELT alone never overlaps itself, A alone loses light only in the season of Earth's shadow.
 assert(shade(1,331,0).peak===0,'surface B');const b=shade(2,331,0);assert(b.low===0&&b.peak>6.5&&b.peak<8,'surface A');assert(shade(15,331,0).low>20,'surface all');
 [mask,mode,coreSide]=save;update()}
// Mutual shading with Earth.
{const near=(a,b,e,name)=>assert(abs(a-b)<=e,name+" "+a+" "+b);const save=[mask,mode,coreSide],set=(m,d,s=1)=>{mask=m;mode=s;coreSide=d;update()},full=c=>layouts[coreSide].panels[c]*coreSide**2*1.361e-6;
 for(const o of layouts.slice(1))for(let c=0;c<4;c++)slots[c].forEach((s,i)=>{assert(o.night[s]>=0&&o.night[s]<=o.eclipse[c]+1e-6,'never above the time in shadow');for(const [j,t] of slots[c].entries())if((keep[c][i]&keep[c][j])===keep[c][i])assert(o.night[t]<=o.night[s]+1e-6,'more bands leave less to regain')});
 for(const d of [1,100,331,401]){set(2,d);near(earthShadow(1)+means[1],full(1)*meanFlux,2e-4*full(1),'A loses light to Earth only')}
 set(1,1000);near(earthShadow(0)+means[0],full(0)*meanFlux,1e-3*full(0),'BELT loses light to Earth only');near(means[21],means[4],1e-9,'one band takes all');
 set(1,430);assert(!earthShadow(0)&&!means[21],'BELT up to 430 km');
 for(const s of [0,1])for(const m of [3,7,15]){set(m,331,s);const lone=[0,1,2,3].map(i=>means[21+i]);assert(lone.every(v=>v>=0)&&sum(lone)<=means[4]+.01,'light kept from Earth '+m);assert((m!==15)===!(lone[3]>1),'Outer shades Earth most');const cells=$('matrix').innerHTML.match(/<td/g).length;assert(cells===30,'5 x 5 and the total')}
 // A band alone: Earth's shadow, its own shading and the rest make up the full sunlight.
 for(const [m,c] of [[4,2],[8,3]])for(const d of [1,60,331]){set(m,d);near(selfShadow(c)+layouts[d].eclipse[c]*full(c)+means[c],full(c)*meanFlux,4e-4*full(c),'self-shading')}
 for(const o of layouts.slice(1))for(const c of [0,1])assert(slots[c].every(s=>o.own[s]===0),'A and B never shade themselves');
 // Heating: columns add up to all the radiation that arrives. Net combines both effects.
 for(const [m,d] of [[1,1],[7,331],[15,100]]){set(m,d);const h=balance,heat=influence(2,0),shade=influence(1,0),net=influence(0,0),col=j=>heat.reduce((s,r)=>s+(r[j]??0),0);
  near(col(4),h.toEarth,1e-9,'heat to Earth');for(let c=0;c<4;c++)if(m>>c&1){near(col(c),h.load[c]-means[c]*h.kept,1e-9,'heat to band '+c);assert(heat[c][c]>0&&heat[4][c]>0,'every band receives heat')}
  for(let i=0;i<5;i++)for(let j=0;j<5;j++)if(net[i][j]!==null){near(net[i][j],heat[i][j]+shade[i][j]*(j<4?h.kept:.71),1e-9,'net');const t=influence(0,1)[i][j];assert(abs(t)<1e-9||t>0===net[i][j]>0,'sign')}
  // Degrees: without Earth's radiation the panels would be colder by this amount.
  const e=.85,c=0,T4=q=>(q/(e*sigma))**.25;near(influence(2,1)[4][0],T4(h.load[0]/h.faces[0])-T4((h.load[0]-heat[4][0])/h.faces[0]),1e-9,'degrees')}
 // Totals: heat adds up, shade is the whole difference from full sunlight, net is both.
 for(const [m,d] of [[1,1],[7,331],[8,60],[15,100],[1,3035]]){set(m,d);const h=balance,[net,shade,heat]=[0,1,2].map(i=>influenceTotal(i,0)),cells=influence(1,0);
  near(shade[4],-means[4],1e-9,'light lost by Earth');near(net[4],h.toEarth-.71*means[4],1e-9,'net for Earth');
  for(let c=0;c<4;c++){if(!(m>>c&1)){assert(heat[c]===null,'band off');continue}
   const sum=cells.reduce((s,r)=>s+(r[c]??0),0);assert(shade[c]<=sum+1e-9,'the total includes every cell');near(-shade[c],full(c)*meanFlux-means[c],1.01e-4*full(c),'light lost by '+c);
   near(net[c],heat[c]+shade[c]*h.kept,1e-9,'net total');near(heat[c],h.load[c]-means[c]*h.kept,1e-9,'heat total');
   console.log('total',m,d,codes[c],'cells',sum.toFixed(4),'full difference',(means[c]-full(c)*meanFlux).toFixed(4))}}
 for(const m of [7,15]){set(m,331,0);const t=influenceTotal(1,0);for(let c=0;c<4;c++)if(m>>c&1){let open=0;for(let k=0;k<180;k++)open+=openLight(k,1<<c)/180;near(-t[c],open-means[c],1.01e-3*open,'surface total');console.log('surface',m,codes[c],t[c].toFixed(4),(means[c]-open).toFixed(4))}assert(t[4]===-means[4],'surface Earth')}
 for(const i of [0,1,2])for(const j of [0,1]){buttons('effect')[i].click();buttons('unit')[j].click();assert($('matrix').innerHTML.match(/<td/g).length===30&&!/NaN|undefined/.test($('matrix').innerHTML),'table')}
 buttons('effect')[0].click();buttons('unit')[0].click();
 // Surface A never overlaps itself.
 set(2,331,0);let open=0;for(let k=0;k<180;k++)open+=openLight(k)/180;near(earthShadow(1)+means[1],open,1e-3*open,'surface A');
 [mask,mode,coreSide]=save;update()}
// Degrees: 0.8 °C (0.6 to 1.0) for each W/m2, as in the paper.
{const read=()=>totalDetails(4),has=(...a)=>a.forEach(x=>assert(read().includes(x),x+' in '+read()));has('Net: +6.45 PW, +12.63 W/m²','Heating: +6.55 PW, +12.82 W/m²','0.08% of its sunlight','≈ +10.1 °C, likely +7.6 to +12.6','Rough estimate: at such fluxes','counts as 71%');
 assert(totalDetails(0).startsWith('All effects on belt B\\nHeating: +')&&totalDetails(0).includes('counts as 90%')&&$('matrix').innerHTML.includes('data-tip="'+totalDetails(0)),'band details '+totalDetails(0));
 assert(abs(influenceTotal(0,1)[4]-influenceTotal(0,0)[4]*1e15/earthArea*.8)<1e-9,'degrees of Earth');
 const save=[mask,coreSide];mask=1;coreSide=1;update();has('+2.91 W/m²','≈ +2.3 °C, likely +1.7 to +2.9');assert(!read().includes('Rough'),'BELT');[mask,coreSide]=save;update()}
// The Sun behind Earth and next to it.
{const was=[az,el,phase,mask];mask=0;phase=83;sun=season(phase);const lon=atan2(sun[1],sun[0]),lat=asin(sun[2]);
 const look=(da,name)=>{az=lon+PI+da;el=-lat;update();draw();const W=cv.width,H=cv.height,p=sunPoint(W,H,frame(az,el));snapshot(name);return p&&scene.getImageData(Math.round(p[0]),Math.round(p[1]),1,1).data};
 const hidden=look(0,'sunBehind'),seen=look(.4,'sunSeen');assert(seen[0]>245&&seen[1]>235&&seen[2]>200,'the Sun is visible '+seen);assert(hidden[0]<200,'Earth hides the Sun '+hidden);assert(look(PI,'sunNear')===null,'the Sun is behind the camera');
 [az,el,phase,mask]=was;update();draw()}
// The temperatures in Panel view follow the date, with the annual mean between the extremes.
{const was=phase,on=k=>{phase=k;return sunlitNow()};const jan=on(0),jul=on(91);balance.temperature.forEach((t,c)=>{assert((t===null)===(jan[c]===null),'bands with a temperature');if(t!==null)assert(jan[c]>t+2&&jul[c]<t-2&&jan[c]-jul[c]<7,'season '+[jan[c],t,jul[c]])});phase=was}
assert(compact(9999)==='9,999'&&compact(40259)==='40.3k'&&compact(15164219)==='15.2M','short numbers');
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
{const was=[mask,mode,coreSide,phase],year=()=>{const all=[];for(let k=0;k<180;k++){phase=k;all.push(...sunlitNow().filter(t=>t!==null))}return [min(...all),max(...all)]},set=(...q)=>{[mode,mask,coreSide]=q;update();return heatRange()};
 usePressure(true);for(const d of [1,430]){const q=set(1,1,d),y=year();assert(abs(q[0]-y[0])<.01&&abs(q[1]-y[1])<.01,'scale of the sunlit BELT '+[q,y])}
 for(const [m,d] of [[1,1000],[2,1],[4,1],[8,1],[15,1]]){const q=set(1,m,d),y=year();assert(abs(q[1]-y[1])<.01&&q[0]<-50&&q[0]>-130,'scale with shade '+[m,d,q])}
 for(const m of [1,2,4,8,15]){const q=set(0,m,1);assert(q[0]<-50&&q[0]>-130&&q[1]>40&&q[1]<60,'scale of the Surface '+[m,q])}
 for(const [md,m,d] of [[1,1,1],[1,15,1],[1,1,3035],[0,1,1],[0,15,1]]){const q=set(md,m,d),{place,ticks}=heatTicks(q);assert(ticks.length===4&&ticks.every((t,i)=>!i||t>ticks[i-1]&&place(t)-place(ticks[i-1])>.15)&&place(q[0])===0&&place(q[1])===1,'marks of the scale '+ticks)}
 assert(set(1,0,1)===null,'no scale without bands');[mask,mode,coreSide,phase]=was;usePressure(false);update()}
}
if(part('interface')){
// Three bands with the largest squares that leave no band empty.
curves(true);
assert(coreSide===331&&mode===1&&mask===7&&new Set(activeTracks().map(t=>t.band)).size===3,'three bands');
for(let d=332;d<=3035;d++)assert(layouts[d].panels.includes(0),'331 km is the largest');
snapshot('threeBands');mask=1;chooseSide(200);
assert(coreSide===200&&activeTracks().length===1&&activeTracks()[0].n===202&&activeTracks()[0].h===2429,'BELT');
assert(!html.includes('Layout')&&!html.includes('Grid ·'),'no layout selector');
assert(influenceTotal(1,0)[4]===-means[4]&&means[4]===0&&influenceTotal(1,0)[0]===0,'packed totals');
assert(influence(1,0)[0][0]===0&&influence(1,0)[0][4]===0&&influence(1,0)[4][0]===0,'BELT has no shading');
console.log($('counts').textContent,$('current').textContent,cycleText, $('powerText').textContent);
snapshot('start');
for(const w of [236,296,340,400]){
 sweep.clientWidth=w;
 sweep.getBoundingClientRect=()=>({left:5.5,width:w-.25});
 for(let i=1;i<=3035;i++){
  assert(abs(sideAt(sweepX(i,w),w)-i)<1e-8,'log inverse');
  assert(abs(sweepX(i,w)-(26+(w-44)*Math.log((i+5)/6)/Math.log(3040/6)))<1e-8,'x');
  const p=totals[i-1];if(p)assert(sweepY(p,184)<=161&&sweepY(p,184)>=32,'y inside the plot')
 }
 // 1-10 km takes less than a sixth of the width, 100-3035 km a little over half.
 assert((sweepX(10,w)-sweepX(1,w))/(w-44)<.17&&abs((sweepX(3035,w)-sweepX(100,w))/(w-44)-.55)<.02,'x proportions');
}
sweep.clientWidth=296;
assert(buttons('sizeLabels').map(b=>b.textContent).join(',')==='1,3,10,30,100,228,430','seven presets');
// The power axis fits the curve: it fills most of the height, with a margin.
for(const m of [1,3,7,15]){mask=m;update();const some=totals.filter(p=>p>0),hi=sweepY(max(...some),184),lo=sweepY(min(...some),184);assert(hi>32&&lo<161&&(lo-hi)/129>.85,'fit '+m+' '+[lo,hi]);assert(powerTicks(powerMin,powerMax).length>=3,'ticks '+m)}
mask=1;update();
for(let b of buttons('sizeLabels')){
 {const d=+b.textContent,own=layouts[d].orbits.filter(([h])=>bandAt(h)===0);assert(b.tip.includes('Belt B holds '+fmt(own.reduce((a,o)=>a+o[1],0))+' panels')&&b.tip.includes(' on '+own.length+' orbit'),'preset tip '+d)}
 b.click();assert(coreSide===+b.textContent,'preset');
 console.log('Preset',coreSide,$('counts').textContent)
}
assert(coreSide===430&&clearCore()&&activeTracks()[0].n===92&&series.every((q,k)=>q[4]===0&&abs(q[0]/flux[k]-92*430**2*1.361e-6)<1e-9),'unshaded limit');
sweep.getBoundingClientRect=()=>({left:5.5,width:295.75});
resizePanel({clientX:5.5+295.75*(296-18)/296});
assert(coreSide===3035&&!clearCore(),'drag beyond presets up to 3035');
$('size').valueAsNumber=431;$('size').onchange();
assert(coreSide===431&&!clearCore(),'manual input beyond limit');
chooseSide(200);
const before=previewBox;
sharp();
assert($('current').textContent==='20 June'&&cycleText==='Max 3.44 PW on 3 Jan  ·  Min 3.20 PW on 4 Jul'&&cycleMarks.length===2,'date, power follows the distance to the Sun '+cycleText);
verifyPower();

curves(false);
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
{const was=[phase,mask,mode,coreSide];let lamp=null;$('sideView').classList.toggle=(name,on)=>{if(name==='active')lamp=on};
 const settle=()=>{let n=0;do{draw();n++}while((abs(sin((sideGoal-sideTo)/2))>1e-9||fast)&&n<200);assert(n<200&&!fast,'Side view settles '+n);return n};
 usePressure(true);mode=1;mask=1;coreSide=1;phase=60;update();$('sideView').onclick();assert(onSide&&lamp===true&&!fromSun,'Side view is on');
 for(const k of [84,120,150,156,10,30]){phase=k;settle();const up=asin(dot(frame(az,el)[2],season(k)))/D;assert(up>4&&up<5.2&&view.flash.level>10,'Side view follows the date '+[k,up,view.flash?.level])}
 // A long way takes several frames. A small step is followed at once.
 phase=84;settle();const before=sideTo;phase=84.5;draw();assert(abs(sideTo-before)<12*D,'small step');phase=150;draw();assert(sideTo!==sideGoal&&fast,'no jump');settle();
 mode=0;update();settle();assert(view.flash.level>20,'Side view of the Surface');mode=1;update();settle();
 const seen=[az,el];cv.onpointerdown({pointerId:1,clientX:100,clientY:100});cv.onpointermove({clientX:104,clientY:100});cv.onlostpointercapture();
 assert(!onSide&&lamp===false&&abs(az-seen[0])<.05,'a drag releases Side view');const free=az;phase=60;draw();assert(az===free,'free camera stays');
 $('sideView').onclick();$('reset').click();assert(fromSun&&!onSide&&lamp===false,'Sun view replaces Side view');setSunView(false);
 [phase,mask,mode,coreSide]=was;usePressure(false)}
chart.onpointerdown({pointerId:2,clientX:166.5});chart.onlostpointercapture();
assert(dayAt(yearShare(phase))===floor((166.5-43)/(300-10-43)*yearLength),'scrub');
assert(!html.includes('Play year'),'no playback');
for(let width of [256,300,350,400]){
 chart.clientWidth=width;
 for(let metric of [0,1]){buttons('measure')[metric].click();curve();assert(chart.width===width*devicePixelRatio,'chart sizing')}
}
chart.clientWidth=300;

curves(true);fs.writeFileSync(snapDir+'/sweep.png',sweep.toBuffer('image/png'));
for(let d of [1,5,19,20,80,84,85,100,141,142,150,200,205,300,424,430]){
 chooseSide(d);
 console.log(d,$('counts').textContent,$('current').textContent);
 assert(Math.abs(received(means)-totals[d-1])<1e-8&&series.every(q=>q[4]===0)&&abs(100*min(...year.map(sum))/max(...year.map(sum))-93.538)<.001&&cycleMetric(year,0).minPercent>92.9&&cycleMetric(year,0).minPercent<93.3,'output');
 if(d===1||d===80)snapshot('panel'+d);
}
for(let d=1;d<=3035;d++){
 assert(abs(sideAt(sweepX(d,292),292)-d)<1e-8,'size mapping');
 const n=layouts[d].panels[0],rows=swarmSeries(d,1);
 const avg=rows.reduce((s,row)=>s+received(row),0)/180;
 assert(abs(avg-totals[d-1])<1e-8&&avg>0,'annual '+d);
 assert(rows.every((q,k)=>q[4]>=0&&q[0]>=0&&q[0]<=n*d*d*1.361e-6*flux[k]+.0000001),'range '+d)
}
curves(false);
for(let d of [431,500,999,1000,1500,2000,2835,3035]){
 phase=83;chooseSide(d);verifyPower();console.log('Large',d,$('counts').textContent,$('powerText').textContent,means[4]);
 assert(influence(1,0)[4][0]<-1e-4===(d>=500),'packed eclipses');
 if(d===1000){assert(influenceTotal(1,0)[0]<-.01&&influenceTotal(1,0)[4]<-.01,'both shadow directions');snapshot('huge');assert(activeTracks()[0].n===37&&cycleMetric(year,0).minPercent>91.5&&cycleMetric(year,0).minPercent<92.5,'1000');$('reset').click();snapshot('hugeSolar');setSunView(false)}
 if(d===2000){assert(activeTracks()[0].n===16&&activeTracks()[0].h===2429,'2000');}
 if(d===3035){assert(activeTracks()[0].n===10&&activeTracks()[0].h===2429,'3035');snapshot('largest')}
}
chooseSide(3036);assert(coreSide===3035,'upper clamp');
chooseSide(0);assert(coreSide===1&&activeTracks().length===212&&panelCount()===8534830,'lower clamp');
chooseSide(200);
}
if(part('bands')){
// Layout rules for every size.
const chord=(h,n,d)=>{const t=PI/n;return (2*(R+h)*sin(t)-d*(cos(t)+sin(t)))/d};
let gaps=[9,9];
for(const d of sizes){
 const {orbits,panels,table,eclipse}=layouts[d];
 assert(table.length===1755&&eclipse.every(x=>x>=0&&x<1),'record');
 orbits.forEach(([h,n],i)=>{
  assert(h>=800&&h<TOP-R&&n>=4,'orbit');gaps[0]=min(gaps[0],chord(h,n,d));
  assert(chord(h,n,d)>=.24-1e-9,'gap along the orbit '+d);
  assert(2*(R+h)*sin(2*PI/n)>1.4142136*d,'next but one');
  if(bandAt(h)!==0)assert(chord(h,n+1,d)<.24,'orbit is full');
  if(i){const q=(h-orbits[i-1][0])/d-Math.SQRT2;gaps[1]=min(gaps[1],q);assert(q>=1.13-1e-6,'gap between orbits '+d)}
 });
 // C and D orbits follow each other at the smallest allowed step.
 const high=orbits.filter(([h])=>h>=2434).map(o=>o[0]);
 high.forEach((h,i)=>i&&assert(abs(h-high[i-1]-(Math.SQRT2+1.13)*d)<1e-6,'step'));
 assert(TOP-R-(high.at(-1)??2429)<=(Math.SQRT2+1.13)*d+1e-6,'filled to the top')
}
// Independent geometry: corner points of real squares. Edges stay 800 km above the
// surface, and one more square on the BELT orbit would shade its neighbour.
const corners=(h,d,u,f)=>{const [t]=[makeTrack(h,0,1)],s=t.a*sin(u),p=[t.si*s,t.a*cos(u),t.co*s],[c,q]=spin(t,u,f);
 return [[-1,-1],[1,-1],[1,1],[-1,1]].map(([x,y])=>{const e=d/2*(x*c-y*q),g=d/2*(x*q+y*c);return p.map((v,i)=>v+e*f[0][i]+g*f[1][i])})};
const flat=(P,f)=>P.map(v=>[dot(v,f[0]),dot(v,f[1])]);
const meet=(A,B)=>![A,B].some(Q=>[0,1].some(i=>{const nx=Q[i+1][1]-Q[i][1],ny=Q[i][0]-Q[i+1][0],a=A.map(v=>v[0]*nx+v[1]*ny),b=B.map(v=>v[0]*nx+v[1]*ny);return max(...a)<=min(...b)||max(...b)<=min(...a)}));
function lowEdge(h,d){let z=1e9;for(let k=0;k<180;k+=3){const f=panelFrame(season(k));for(let i=0;i<360;i++){const P=corners(h,d,i*D,f);for(let e=0;e<4;e++)for(let w=0;w<1;w+=.05)z=min(z,Math.hypot(...P[e].map((v,j)=>v+w*(P[(e+1)%4][j]-v))))}}return z-R}
for(const d of [100,200,300,401,3035])for(const [h] of layouts[d].orbits)if(h<1442||d>3000){const z=lowEdge(h,d);assert(z>=799.99,'edge altitude '+d+' '+z);if(d===3035)assert(z<801,'largest side')}
const crowded=(d,n)=>{for(let k=0;k<180;k+=2){const f=panelFrame(season(k));for(let i=0;i<360;i++){const A=flat(corners(2429,d,i*D,f),f);for(let j=1;j<=min(3,n>>1);j++)if(meet(A,flat(corners(2429,d,i*D+T*j/n,f),f)))return true}}return false};
for(const d of [142,331,430,700,1000,2000,2864,3000,3035]){const n=layouts[d].panels[0];assert(!crowded(d,n),'free of shading '+d);if(![142,331].includes(d))assert(crowded(d*1.012,n+1),'exact count '+d)}
console.log('smallest gaps in sides',gaps.map(x=>x.toFixed(4)).join(', '));
// Power for every size and selection.
const at=(d,m)=>[0,1,2,3].map(c=>m&(1<<c)?bandPower(d,c,m,k0):0);let k0=0;
for(const d of sizes)for(k0 of [0,31,83,90,130,179]){
 const o=layouts[d],p=Array.from({length:16},(_,m)=>at(d,m));
 for(let m=1;m<16;m++)for(let c=0;c<4;c++){
  assert(p[m][c]>=0&&p[m][c]<=o.panels[c]*d*d*1.361e-6*flux[k0]*(1+1e-9),'power range');
  assert(m&(1<<c)||p[m][c]===0,'disabled band');
  // One more band never adds light to another one, but always adds power in total.
  for(let e=0;e<4;e++)if(!(m&(1<<e))&&m&(1<<c))assert(p[m|1<<e][c]<=p[m][c]+1e-9,'another band adds light')
 }
 assert(p[3][0]===p[1][0]&&p[3][1]===p[2][1],'A and B are independent')
}
for(let m=1;m<16;m++){const a=sizeTotals(m);for(const d of [1,7,60,333,700,1000]){const q=swarmSeries(d,m);assert(abs(q.reduce((s,r)=>s+received(r)/180,0)-a[d-1])<1e-8,'chart matches the series');assert(q.every(r=>r[4]>=0&&r[4]<ref*.2),'Earth loss')}}
// The scene and the power table use separate shading code. Compare them.
// Large squares cast individual shadows: compare the received light itself.
// Small ones use the average veil: compare the light removed by the other bands.
function sceneLight(m){
 mask=m;fast=false;update();
 const lf=panelFrame(sun),seen=[0,0,0,0],all=[0,0,0,0],saved=panelPhase;
 for(let turn=0;turn<(light.thin?1:25);turn++){
  panelPhase=t=>saved(t)+turn*(1+.37*t.k);if(turn){lightCache.scene=null;setupLight(sun)}
  for(const t of activeTracks()){const step=max(1,floor(t.n/200));for(let i=0;i<t.n;i+=step){
   const u=panelPhase(t)+T*i/t.n,s=t.a/R*sin(u);
   // A different point of the square each time.
   const [co,si]=spin(t,u,lf),e=2*(((i*.754877666+turn*.31+t.k*.17)%1+1)%1)-1,g=2*(((i*.569840291+turn*.57+t.k*.41)%1+1)%1)-1,dx=SQ*(e*co-g*si),dy=SQ*(e*si+g*co);
   const x=t.si*s+dx*lf[0][0]+dy*lf[1][0],y=t.a/R*cos(u)+dx*lf[0][1]+dy*lf[1][1],z=t.co*s+dx*lf[0][2]+dy*lf[1][2],Z=dotXYZ(lf[2],x,y,z);
   all[t.band]+=step;if(Z<0&&x*x+y*y+z*z-Z*Z<1)continue;seen[t.band]+=step*(clearCore()?1:1-cast(x,y,z,Z,lf,false))
  }}
 }
 panelPhase=saved;lightCache.scene=null;return seen.map((v,c)=>all[c]?v/all[c]:0)
}
for(const d of [2,12,60,300])for(const p of [20,83]){
 mode=1;phase=p;coreSide=d;const every=sceneLight(15),thin=light.thin;assert(thin===d<43,'kind of shadow');
 for(let c=0;c<4;c++){
  let a=every[c],b=shareOf(layouts[d],c,15,p);
  if(thin||c>1){const own=sceneLight(1<<c)[c],table=shareOf(layouts[d],c,1<<c,p);if(thin){a/=own;b/=table}else assert(abs(own-table)<.02,'scene shading within '+codes[c]+' '+own+' '+table)}
  console.log('shading',d,'km',codes[c],'date',p,'scene',a.toFixed(3),'table',b.toFixed(3));assert(abs(a-b)<.02,'scene shading')
 }
}
lightCache.scene=null;
// Calendar: solstices and equinoxes of the model fall on their usual dates.
for(const [k,date] of [[0,'3 January'],[37.6,'20 March'],[83.33,'21 June'],[129.48,'22 September'],[173.76,'21 December']])assert(dateText(k,'long')===date,date);
assert(dateText(phaseAt(0),'long')==='1 January'&&dateText(phaseAt(1),'long')==='31 December'&&yearShare(yearDays[0])<.002&&yearShare(yearDays[364])>.997,'the year runs from 1 January to 31 December');
for(let d=0;d<365;d++)assert(dayAt(yearShare(yearDays[d]))===d&&dateText(yearDays[d],'long')===new Date(Date.UTC(2027,0,1+d)).toLocaleDateString('en-GB',{day:'numeric',month:'long',timeZone:'UTC'}),'day '+d);
{const was=phase,press=(key,n)=>{while(n--)chart.onkeydown({key,preventDefault(){}});return dateText(phase,'long')};phase=yearDays[363];assert(press('ArrowRight',1)==='31 December'&&press('ArrowRight',1)==='1 January'&&press('ArrowLeft',2)==='30 December','arrow keys');phase=was}
// Between the calculated dates the values lie on straight lines, on them nothing changes.
{const save=[mask,mode,coreSide];for(const [m,s,d] of [[15,1,331],[1,1,1000],[15,0,331],[7,1,1]]){mask=m;mode=s;coreSide=d;update();for(const k of [0,41,83,179]){const a=powerRow(k),b=powerRow((k+1)%180),c=powerRow(k+.5);a.forEach((v,i)=>{assert(v===series[k][i],'same on the step');const w=(v/flux[k]+b[i]/flux[(k+1)%180])/2*fluxAt(k+.5);assert(abs(c[i]-w)<=1e-6+(s&&i>4?.02:1e-3)*abs(w),'halfway '+[m,s,d,k,i,c[i],w])})}assert(year.length===365&&abs(year.reduce((x,q)=>x+sum(q)/365,0)/sum(means)-1)<2e-4,'annual mean of the days')}[mask,mode,coreSide]=save;update()}
{const save=[mask,mode,coreSide];mask=15;mode=1;for(const d of [1,100,331]){coreSide=d;update();for(let c=0;c<4;c++){const l=activeTracks().filter(t=>t.band===c),n=l.reduce((a,t)=>a+t.n,0),x=bandOrbits(c,fmt).join(' · ');assert(n===layouts[d].panels[c]&&x.includes(fmt(n)+' panels')&&x.startsWith(fmt(l.length)+' orbit')&&(l.length<2||x.endsWith(fmt(Math.round(n/l.length))+'/orbit')),'orbits of the band '+x);console.log(d,codes[c],bandOrbits(c).join(' · '))}}[mask,mode,coreSide]=save;update()}
for(let k=1;k<180;k++)assert(phaseDate(k)>phaseDate(k-1)&&dateText(k,'long')!==dateText(k-1,'long'),'dates advance');
// Maximum and minimum on the annual graph.
chart.setPointerCapture=()=>{};chart.getBoundingClientRect=()=>({left:20,top:30});let captured=true;chart.hasPointerCapture=()=>captured;
const at2=(x,y)=>({pointerId:1,clientX:20+x,clientY:30+y});
for(const [m,d] of [[15,331],[2,30],[8,100],[15,1],[7,200],[3,700]])for(const metric of [0,1]){
 mode=1;mask=m;coreSide=d;buttons('measure')[metric].click();phase=40;update();
 const {raw,peak,low}=cycleMetric(year,metric);assert(cycleMarks.length===2,'two points');
 for(const [i,v] of [[0,peak],[1,low]]){
  const q=cycleMarks[i];assert(abs(raw[q.k]-v)<=1.1e-5*peak,'extreme value');
  phase=40;chart.onpointerdown(at2(q.x+9,q.y-8));assert(phase===q.phase,'press near the point');
  chart.onpointermove(at2(q.x+11,q.y-8));assert(phase===q.phase,'small movements keep it');
  chart.onpointermove(at2(150,60));chart.onpointermove(at2(q.x+3,60));assert(phase===q.phase,'drag is drawn to it');
  chart.onpointermove(at2(q.x+(q.x>200?-8:8),60));assert(phase!==q.phase,'and leaves it');chart.onlostpointercapture();
 }
 assert(cycleText.startsWith('Max ')&&cycleText.includes('Min ')&&cycleText.includes(dateText(yearDays[cycleMarks[1].n>10?cycleMarks[1].to:cycleMarks[1].k],'short')),'summary');
 console.log('bands',m,d,'km',cycleText);
 if(d===331)fs.writeFileSync(snapDir+'/cycle'+metric+'.png',chart.toBuffer('image/png'))
}
buttons('measure')[0].click();
// Interface.
phase=83;mask=1;mode=1;chooseSide(100);
// The buttons go by altitude: A, B, C, D. The masks count from BELT.
{const was=[mask,mode,coreSide];mask=15;mode=1;coreSide=100;update();const table=$('matrix').innerHTML,row=q=>Array.from(q.matchAll(/scope="(?:col|row)"[^>]*>([^<]*)</g),m=>m[1]).join(' ');assert(row(table.split('</thead>')[0])==='A B C D Earth'&&row(table.split('<tbody>')[1].split('</tbody>')[0])==='A B C D Earth','order in the table');
 assert(order.map(i=>codes[i]).join('')==='ABCD'&&order.every((i,at)=>!at||limits[i][0]===limits[order[at-1]][1]),'letters go by altitude');
 for(const [at,bit] of [[0,2],[1,1],[2,4],[3,8]]){mask=0;buttons('bands')[at].onclick();assert(mask===bit,'button '+at)}
 [mask,mode,coreSide]=was;update()}
const band=order.map(i=>buttons('bands')[i]);
for(const i of [1,2,3]){band[i].onclick();verifyPower();assert(mask===2**(i+1)-1,'band on');assert($('sweep')&&activeTracks().every(t=>mask>>t.band&1)&&new Set(activeTracks().map(t=>t.band)).size===i+1,'orbits of the active bands')}
assert(mask===15&&!$('influence').hidden&&influence(1,0)[3][0]<-.1,'all bands');
console.log('All bands',$('counts').textContent,$('powerText').textContent,means[4]);
snapshot('all100');sharp();
const before15=JSON.stringify(series);buttons('models')[0].click();assert(mode===0&&mask===15,'the selection is shared');buttons('models')[1].click();assert(JSON.stringify(series)===before15,'back');
mask=3;update();assert(influence(1,0)[4][1]<0&&influence(1,0)[1][0]===0&&influence(1,0)[4][0]===0,'A and B are free of mutual shading');
mask=8;update();assert(influence(1,0)[3][3]<-1&&influence(1,0)[3][4]<-1,'shading within D');
mask=4;chooseSide(1000);update();assert(!activeTracks().length&&sum(means)===0&&!bandOrbits(2).length,'empty band');verifyPower();
for(const [m,d] of [[2,30],[4,30],[8,30],[15,1],[15,10],[15,200],[15,1000],[15,1394],[15,2000],[15,3035]]){mask=m;coreSide=d;const a=Date.now();update();console.log('bands',m,d,'km',$('counts').textContent,$('powerText').textContent.slice(0,60),Date.now()-a,'ms');verifyPower();snapshot('bands'+m+'-'+d);if(m!==2)fs.writeFileSync(snapDir+'/sweep'+m+'.png',sweep.toBuffer('image/png'))}
}
if(part('core')){
mask=7;mode=1;chooseSide(200);update();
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
buttons('models')[0].click();verifyPower();sharp();assert(mode===0&&sum(means)>0,'film');
assert(!$('influence').hidden&&/Belt A acts on belt B\\nHeating: [^"]*\\nShading: /.test($('matrix').innerHTML),'film matrix');
assert(totalDetails(4).includes('\\nShading: '+signed(-means[4],2)+' PW, '+pw(means[4]*100/(ref*meanFlux))+'% of its sunlight\\nNet: '),'film loss '+totalDetails(4));
mask=1;buttons('models')[1].click();chooseSide(200);
assert(mode===1&&mask===1&&panelSide===200,'restored');
assert(!$('influenceTabs').hidden,'packed reset');
for(let d of sizes){coreSide=d;setGeometry();for(let t of tracks){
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
