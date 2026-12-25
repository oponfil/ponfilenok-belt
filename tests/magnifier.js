// Magnifier checks. Run: node tests/magnifier.js   Snapshots go to an OS temporary directory.
// Independent parts can run in parallel: node tests/magnifier.js controls | panels | limits | bands | imagery | night | zoom
const only=process.argv[2],part=name=>!only||only===name;
if(only&&!['controls','panels','limits','bands','imagery','night','zoom'].includes(only))throw Error('unknown part '+only);
const fs=require('fs'),path=require('path'),snapDir=fs.mkdtempSync(path.join(require('os').tmpdir(),'ponfilenok-lens-'));
const requestAnimationFrame=f=>queueMicrotask(f);
const {createCanvas,Image}=require('@napi-rs/canvas'),window={},devicePixelRatio=2;
const box=()=>({dataset:{},contains(){return false},style:{setProperty(){}},children:[],classList:{toggle(){}},click(){this.onclick?.()},setAttribute(){},querySelector(){return this},appendChild(a){this.children.push(a)},selectedIndex:0});
const cc=(w,h)=>Object.assign(createCanvas(w,h),{setAttribute(){},classList:{toggle(){}},style:{},setPointerCapture(){},getBoundingClientRect:()=>({left:0,top:0,width:w,height:h}),clientWidth:w,clientHeight:h});
const elements={hud:cc(1,1),lens:cc(1,1),sky:cc(1024,861),chart:cc(300,115),sweep:cc(296,184),styles:{children:[box(),box()]},models:{children:[box(),box(),box()]},measure:{children:[box(),box()]},effect:{children:[box(),box(),box()]},unit:{children:[box(),box()]}},document={getElementById:id=>elements[id]??=box(),createElement:t=>t==='canvas'?createCanvas(2,2):box()};
eval(require('./page.js').code.replace('tex=a;draw()','tex=a;draw();test()')+require('./frame.js')+`
function test(){
const assert=(v,s)=>{if(!v)throw Error(s)},near=(a,b,e,s)=>assert(abs(a-b)<=e,s+' '+a+' '+b);
const key=(code,more={})=>window.onkeydown({code,key:code==='Escape'?'Escape':'m',preventDefault(){},...more});
const save=name=>{const a=createCanvas(1024,861);a.getContext('2d').drawImage(exportFrame(),0,0,1024,861);fs.writeFileSync(snapDir+'/'+name+'.png',a.toBuffer('image/png'));fs.writeFileSync(snapDir+'/'+name+'-lens.png',$('lens').toBuffer('image/png'))};

// No test may use the network.
loadTile=()=>()=>{};
if(only&&only!=='controls')moveLens=()=>{};
// The page opens with ribbons. These checks use the panels of Satellites.
buttons('models')[1].click();
// Controls. The scene and the overlay must not depend on the lens.
if(part('controls')){
mask=1;chooseArea(10000);const scene0=cv.toBuffer('image/png'),hud0=hud.toBuffer('image/png'),power0=JSON.stringify(powerReadings(phase));
assert(!lensOn,'off by default');
key('KeyM');assert(lensOn&&!$('lens').hidden,'M opens');
key('KeyM',{repeat:true});key('KeyM',{metaKey:true});assert(lensOn,'ignored keys');
key('Escape');assert(!lensOn&&$('lens').hidden,'Esc closes');
key('KeyM',{key:'ь'});assert(lensOn,'Cyrillic layout');key('KeyM');
cv.onpointermove({clientX:300,clientY:200});$('lensToggle').click();
assert(lensOn&&lensAt.join()===beltPoint().join(),'button starts at the belt');
cv.onpointermove({clientX:500,clientY:300});assert(lensAt.join()==='500,300','follows pointer');
const oldZoom=zoom,wheel=y=>cv.onwheel({preventDefault(){},deltaMode:0,deltaY:y});
drawLens();const z0=lensZoom(shot.r);wheel(-200);assert(lensZoom(shot.r)>z0&&zoom===oldZoom,'wheel changes the lens only');
assert(lensMoving,'moving');drawLens();const movingLevel=dayTiles.level;assert(lensView.w===lensSize(1024,861),'single density while moving');
clearTimeout(lensMoving);lensMoving=0;drawLens();assert(lensView.w===2*lensSize(1024,861)&&dayTiles.level===movingLevel,'sharp at rest, same imagery level');
assert(!lensAuto&&abs($('lensRange').value-100*Math.log(lensMag/4)/Math.log(300))<1e-9,'wheel selects manual and moves the slider');
for(const [v,x] of [[0,4],[50,sqrt(4800)],[100,1200]]){$('lensRange').value=v;$('lensRange').oninput();drawLens();near(lensZoom(shot.r),x,1e-9,'slider');assert($('lensValue').textContent===Math.round(x)+'×','value')}
$('lensRange').value=50;$('lensRange').oninput();chooseArea(1000);near(lensZoom(shot.r),sqrt(4800),1e-9,'manual value kept when the area changes');
$('lensAuto').click();near(lensZoom(shot.r),24*R/(sqrt(1000)*shot.r),1e-9,'auto');chooseArea(100);near(lensZoom(shot.r),24*R/(10*shot.r),1e-9,'auto follows the area');
drawLens();$('lensAuto').click();const held=lensMag;assert(!lensAuto,'auto off');chooseArea(10000);near(lensZoom(shot.r),held,1e-9,'auto off keeps the value');
$('lensAuto').click();{const at=lensAt.join();$('lensBox').contains=()=>true;$('stage').onpointerleave({pointerType:'mouse'});drawLens();assert(!$('lens').hidden&&lensAt.join()===at,'the lens stays while adjusting');$('lensBox').contains=()=>false;$('lensBox').onpointerleave({pointerType:'mouse'});assert($('lens').hidden,'and leaves with the pointer');outside=false;showLens()}
lensAuto=true;draw();
assert(scene0.equals(cv.toBuffer('image/png'))&&hud0.equals(hud.toBuffer('image/png'))&&power0===JSON.stringify(powerReadings(phase)),'scene unchanged');
cv.onpointerdown({pointerId:1,pointerType:'touch',clientX:210,clientY:220});assert(!drag&&lensAt.join()==='210,220','touch aims');
cv.onlostpointercapture();
const stage=$('stage'),at=(x,y,pointerType='mouse')=>({clientX:x,clientY:y,pointerType});
stage.onpointerleave(at(1100,300));assert(lensOn&&$('lens').hidden,'hidden outside the scene');
const plain=exportFrame().toBuffer('image/png');setLens(false);assert(plain.equals(exportFrame().toBuffer('image/png')),'no lens in PNG outside');
key('KeyM');assert(lensOn&&$('lens').hidden,'stays hidden when opened outside');
stage.onpointerenter(at(1000,310));assert(!$('lens').hidden&&lensAt.join()==='1000,310','returns with the pointer');
stage.onpointerleave(at(0,0,'touch'));assert(!$('lens').hidden,'lifting a finger keeps the lens');
setLens(false);stage.onpointerleave(at(1100,300));stage.onpointerenter(at(900,310));assert($('lens').hidden,'closed lens stays closed');
wheel(-100);assert(zoom>oldZoom,'wheel zooms the scene when closed');zoom=oldZoom;draw();
clearTimeout(lensMoving);lensMoving=0;moveLens=()=>{};
console.log('controls ok');
}

// Every panel found by brute force inside the lens must be drawn, and only
// panels close to it may be visited.
let checked=0,found=0;
function compare(x,y){
 lensAt=[x,y];lensOn=true;drawLens();
 const f=shot.f,r=shot.r*lensZoom(shot.r)*lensView.w/lensSize(shot.W,shot.H),b=lensView;
 near(b.ox+(lensAt[0]-shot.W/2)*r/shot.r,b.w/2,1e-6,'centre');
 const at=(t,u)=>{const j=t.a/R*sin(u),X=t.si*j,Y=t.a/R*cos(u),Z=t.co*j;return [b.ox+r*dotXYZ(f[0],X,Y,Z),b.oy-r*dotXYZ(f[1],X,Y,Z)]};
 // For the smallest panels test a spread of rows, otherwise all of them.
 const list=activeTracks(),rows=list.filter((_,i)=>list.length<30||i%53===0);
 for(const t of rows){
  const seen=new Set,n=t.n,du=T/n,phi=panelPhase(t),m=panel.radius*panelRoot/R*r+1;
  eachPanel(b,f,r,t,u=>seen.add(Math.round((u-phi)/du)));
  let hit=0;
  for(let i=0;i<n;i++){
   const [X,Y]=at(t,phi+du*i),d=max(-X,X-b.w,-Y,Y-b.h);
   if(d<m-1e-3){hit++;assert(seen.has(i),'missing panel')}else if(d>m+1e-3)assert(!seen.has(i),'extra panel')
  }
  checked+=n;found+=hit
 }
}
const spots=()=>[beltPoint(),[512,430],[350,150],[620,700],[0,0]];
mask=1;panelArea=10000;update();
lensOn=true;outside=false;
if(part('panels')){
for(const d of mainAreas){
 chooseArea(d);
 for(const view of [0,1]){
  setSunView(!!view);phase=view?129:83;draw();
  for(const [x,y] of spots())compare(x,y)
 }
 setSunView(false);phase=83;draw();
 const began=Date.now();lensAt=beltPoint();drawLens();const ms=Date.now()-began;
 const px=panelRoot*shot.r/R*lensZoom(shot.r);
 const zoomNow=lensZoom(shot.r);assert(zoomNow>=4&&zoomNow<=1200,'range');assert(px>=23.9||zoomNow===1200,'panel too small '+d);
 assert(lensView.z.some((z,k)=>z>-9),'empty lens '+d);
 console.log(d+' km2: '+lensZoom(shot.r).toFixed(1)+'x, panel '+px.toFixed(1)+' px, '+ms+' ms');
 save('lens'+d)
}
assert(found>1000,'coverage');console.log('compared',checked,'panels,',found,'near the lens');

// The lens is an exact enlargement: a rasterized tile equals the unclipped mesh.
chooseArea(1000);draw();lensAt=beltPoint();drawLens();
const k=shot.r*lensZoom(shot.r)*lensView.w/lensSize(shot.W,shot.H),full=Object.assign(target(lensView.w,lensView.h),{ox:lensView.ox,oy:lensView.oy});
mesh(full,shot.f,k);
assert(Buffer.from(full.z.buffer).equals(Buffer.from(lensView.z.buffer)),'exact geometry');
}

if(part('limits')){
draw();
// Limits for every size, scale bar and worst-case cost for the smallest panels.
for(const d of mainAreas){
 chooseArea(d);
 setMagnification(1e-9);drawLens();near(lensZoom(shot.r),4,1e-9,'minimum');
 setMagnification(1e9);drawLens();near(lensZoom(shot.r),1200,1e-9,'maximum');
}
lensAuto=true;let worst=0;
for(const [d,q] of [[1,4],[1,66],[1,68],[1,300],[1,1200],[10,4],[10,23],[10,1200],[100,7],[1000,4],[litMax,300],[litMax,1200]]){
 chooseArea(d);setMagnification(q);drawLens();near(lensZoom(shot.r),q,1e-6,'set '+q);
 assert(lensView.ribbons===(d<400&&panelRoot*shot.r*q/R<3),'ribbon threshold');
 for(const e of [0,.32,1.2]){el=e;draw();for(const [x,y] of spots()){lensAt=[x,y];const a=Date.now();drawLens();worst=max(worst,Date.now()-a)}}
}
el=.32;lensAuto=true;console.log('slowest lens',worst,'ms');chooseArea(1);draw();lensAt=beltPoint();setMagnification(20);drawLens();assert(lensView.ribbons,'ribbons');save('lens1-20x');lensAuto=true;
for(const v of [.0007,.013,.2,1,3.7,44]){const q=lensBar(v);near(q.px*v,q.km,1e-9,'bar');assert(q.px<=78.001&&q.px>31,'bar length')}

}
if(part('bands')){
// Surface, other bands, no bands and small windows.
chooseArea(1);draw();
assert(!$('legend').innerHTML,'no legend under Panel View');buttons('models')[2].click();draw();drawLens();save('film');for(const q of [4,1200]){setMagnification(q);drawLens()}lensAuto=true;
buttons('models')[1].click();
for(const [m,d] of [[15,10000],[15,1000],[12,10],[2,1]]){
 mask=m;panelArea=d;update();for(const [x,y] of spots())compare(x,y);lensAt=beltPoint();lensMoving=0;const a=Date.now();drawLens();console.log('bands',m,d+' km2',Date.now()-a,'ms');save('bands'+m+'-'+d);
 // The lens has its own shadow map and leaves the one of the scene in place.
 assert(light===lightCache.scene&&nearLight(lensView,shot.f,shot.r*lensZoom(shot.r)*lensView.w/lensSize(shot.W,shot.H),shot.lf,'still',1024).buf.r>light.buf.r,'sharper shadows')
}
mask=4;panelArea=litMax;update();lensAt=null;drawLens();assert(lensAt.join()==='512,430.5','empty band');panelArea=10000;
mask=0;update();lensAt=null;drawLens();assert(lensAt.join()==='512,430.5','no bands');mask=1;
chooseArea(10);
for(const [w,h] of [[390,604],[785,700]]){
 cv.clientWidth=w;cv.clientHeight=h;draw();
 for(const p of [[0,0],[w,h],[w/2,h/2]]){lensAt=p;drawLens();const s=lensSize(w,h),x=parseFloat($('lens').style.left),y=parseFloat($('lens').style.top);assert(x>=5&&y>=5&&x+s<=w-5&&y+s<=h-5,'inside the scene')}
}
}
if(part('imagery')||part('night')||part('zoom')){
// Synthetic tiles encode the position, so a wrong tile, level or offset is visible.
const wave=(u,v)=>[128+90*sin(T*3*u),128+90*cos(T*2*v),128+60*sin(T*(2*u+v))],shown=(o,q)=>o.grade?o.grade.map(g=>min(255,max(0,g[0]*q[0]+g[1]*q[1]+g[2]*q[2]+g[3]))):q;
let asked=[];
const parse=url=>{const [z,y,x]=url.replace(/[.](jpg|png)$/,'').split('/').slice(-3).map(Number);return [url.endsWith('.png')?nightTiles:dayTiles,z,x,y]};
const synthetic=(url,done,size)=>{
 const [o,z,x,y]=parse(url),n=o.wide*2**z,a=new Float32Array(4*size*size);asked.push(url);
 assert(size===o.size&&z>=0&&z<=o.depth&&x>=0&&x<n&&y>=0&&y<n/2,'valid tile');
 for(let j=0;j<size;j++)for(let i=0;i<size;i++)a.set(wave((x+(i+.5)/size)/n,(y+(j+.5)/size)*2/n),4*(j*size+i));
 done(a);return ()=>{}
};
const pixels=c=>Buffer.from(c.getContext('2d').getImageData(0,0,c.width,c.height).data),image=()=>pixels($('lens')),clean=()=>{tiles.clear();for(const o of sources)o.fails=o.pause=0;asked=[]},used=()=>sources.map(o=>+o.used).join('');
// Check the addresses against the published grids: 180 and 288 degrees per level 0 tile.
assert(dayTiles.url(13,9613,2731).endsWith('/WGS84/13/2731/9613.jpg')&&nightTiles.url(7,93,26).endsWith('/500m/7/26/93.png'),'addresses');
const most=[0,0];
// Every position inside the planned tiles must return its own colour.
function checkPositions(){
 const out=[0,0,0];
 for(const o of sources){
  const n=o.wide*2**o.level;
  for(const t of o.wanted.filter(t=>t.z===o.level))for(const [a,b] of [[.01,.01],[.5,.5],[.99,.99],[.31,.77]]){
   const u=(t.x+a)/n,v=(t.y+b)*2/n;if(u>1||v>1)continue;
   assert(tileColor(o,u,v,out),'loaded');shown(o,wave(u,v)).forEach((c,i)=>near(out[i],c,2.5,'georeference '+o.name))
  }
 }
}
chooseArea(litMax);setSunView(true);phase=83;draw();lensOn=true;outside=false;
if(part('imagery')){
lensAt=[512,430];setMagnification(30);drawLens();const offline=image();assert(used()==='00','no tiles yet');
loadTile=(url,done)=>{asked.push(url);done(null);return ()=>{}};requestTiles();drawLens();
assert(offline.equals(image())&&used()==='00','same picture when loading fails');
const older=ms=>{for(const t of tiles.values())t.failed-=ms};
clean();{const all=tileWanted;tileWanted=all.slice(0,3);requestTiles();requestTiles();assert(asked.length===3&&tileRetry,'retry waits');
older(1100);requestTiles();assert(asked.length===6,'retry after a second');
for(let i=0;i<8;i++){older(1100);requestTiles()}
assert(asked.length===9&&!dayTiles.pause,'three tries at most');older(31000);requestTiles();
assert(asked.length===12&&dayTiles.pause>Date.now()&&!nightTiles.pause,'pause after repeated failures, only for that source');older(31000);requestTiles();assert(asked.length===12,'no retry storm');tileWanted=all}
// One refusal, then success.
clean();{let refused=0;loadTile=(url,done,size)=>{if(!refused++){done(null);return ()=>{}}return synthetic(url,done,size)};requestTiles();
assert([...tiles.values()].filter(t=>!t.data).length===1,'one refused');older(1100);requestTiles();assert(tileWanted.every(t=>tiles.get(t.key)?.data),'recovered')}
clean();loadTile=()=>{throw Error('requested while hidden')};outside=true;requestTiles();outside=false;lensOn=false;requestTiles();lensOn=true;
loadTile=synthetic;
const levels=[],seen=new Set();
for(const [sunView,turn,tilt] of [[1,0,0],[0,1.19,.32],[0,1.5,1.45],[0,4,-1.5]]){setSunView(!!sunView);az=turn;el=tilt;draw();for(const q of [4,30,300,1200])for(const p of [[512,430],[512,250],[700,430],[512,168]]){
 clean();lensAt=p.slice();setMagnification(q);drawLens();requestTiles();
 sources.forEach((o,i)=>most[i]=max(most[i],o.wanted.length));
 assert(new Set(asked).size===asked.length,'no duplicates');
 if(!asked.length)continue;
 drawLens();
  // A panel can cover the whole lens. Then the imagery appears without the belt.
  if(used()==='00'){const m=mask;mask=0;draw();drawLens();assert(used()!=='00','imagery shown '+[sunView,turn,tilt,q,p]);mask=m;draw();drawLens();continue}
 seen.add(used());
 if(p[1]===430&&p[0]===512&&sunView)levels.push(dayTiles.level);
 checkPositions()
}}
assert(levels.every((v,i)=>!i||v>levels[i-1])&&levels.at(-1)===dayTiles.depth,'level follows magnification '+levels);
assert(most[0]<=dayTiles.limit*2&&most[1]<=nightTiles.limit*2,'tile budget '+most);
// A coarser tile stands in until the exact one arrives.
setSunView(true);draw();lensAt=[512,430];setMagnification(300);drawLens();clean();
const first=tileWanted[0];assert(first.z===dayTiles.level-3,'preview first');synthetic(dayTiles.url(first.z,first.x,first.y),d=>tiles.set(first.key,{...first,data:d,used:tileTick}),256);
dayTiles.x=-1;const out=[0,0,0],u0=(first.x+.4)/2**(first.z+1),v0=(first.y+.6)/2**first.z;assert(tileColor(dayTiles,u0,v0,out),'parent');shown(dayTiles,wave(u0,v0)).forEach((c,i)=>near(out[i],c,2.5,'parent colour'));
// The loading wheel turns only while tiles for this view are on their way.
clean();const late=[];let aborted=0;loadTile=(url,done)=>{late.push(done);return ()=>{aborted++}};
drawLens();requestTiles();const spin=$('lensSpin');assert(late.length>1&&!spin.hidden,'wheel while loading');
outside=true;showLens();assert(spin.hidden,'no wheel outside');outside=false;showLens();assert(!spin.hidden,'wheel returns');
const blank=new Uint8ClampedArray(4*256*256);late.slice(1).forEach(f=>f(blank));assert(!spin.hidden,'still one left');late[0](null);assert(spin.hidden,'wheel stops, also after a failure');
clean();late.length=0;drawLens();requestTiles();setLens(false);assert(spin.hidden,'closed lens has no wheel');setLens(true);
lensAt=[5,5];drawLens();requestTiles();assert(aborted>0&&spin.hidden,'moving to space cancels loading');
lensAt=[512,430];drawLens();loadTile=synthetic;
// Old tiles are dropped, those in view stay.
clean();for(let i=0;i<400;i++)tiles.set('old'+i,{data:[],used:-1,abort:null});requestTiles();assert(tiles.size<=320&&tileWanted.every(t=>tiles.get(t.key)?.data),'cache limit');
// The scene never uses the imagery.
const scene1=pixels(cv);clean();draw();assert(scene1.equals(pixels(cv)),'scene without imagery');
console.log('levels',levels.join(),'· most tiles at once',most.join(),'· sources seen',[...seen].join())
}
if(part('night')){
loadTile=synthetic;const nightLevels=[];
// Night side: look from behind, away from the Sun. Only night lights are needed.
setSunView(false);az=atan2(-sun[1],-sun[0]);el=asin(-sun[2]);draw();
const middle=[512,430],facing=()=>dot(shot.f[2],sun);assert(facing()<-.9,'dark side in view '+facing());
for(const q of [4,30,300,1200]){
 lensAt=middle.slice();clean();setMagnification(q);drawLens();const dark=image();requestTiles();
 assert(asked.length&&asked.every(u=>u.endsWith('.png')),'only night tiles');drawLens();assert(used()==='01'&&!dark.equals(image()),'night lights shown');{const c=$('lens').getContext('2d').getImageData(9,9,1,1).data;assert(c[0]+c[1]+c[2]<700,'the Sun does not shine through Earth')}nightLevels.push(nightTiles.level);most[1]=max(most[1],nightTiles.wanted.length);checkPositions()
}
assert(nightLevels.every((v,i)=>!i||v>=nightLevels[i-1])&&nightLevels.at(-1)===nightTiles.depth,'night level '+nightLevels);
// Terminator: both sources are used, and either one works without the other.
az+=PI/2;draw();lensAt=middle.slice();setMagnification(4);clean();drawLens();const plain=image();requestTiles();drawLens();assert(used()==='11','both sources');const both=image();save('terminator');
for(const [off,flag] of [[dayTiles,'01'],[nightTiles,'10']]){
 clean();loadTile=(url,done,size)=>{if(parse(url)[0]===off){done(null);return ()=>{}}return synthetic(url,done,size)};requestTiles();drawLens();
 assert(used()===flag&&!image().equals(both)&&!image().equals(plain),'one source is enough')
}
loadTile=synthetic;
// No jump where the day detail ends.
{const day=[200,100,50],night=[9,9,9],lonAt=1500,latAt=400;drawLens();dayTiles.wanted=[];
 const at=ds=>{const d=day.slice(),n=night.slice();useImagery(lonAt,latAt,ds,d,n);return d};
 near(at(-.0499)[0],200,1.5,'fade');near(at(-.0501)[0],200,1e-9,'fade end')}
assert(most[0]<=dayTiles.limit*2&&most[1]<=nightTiles.limit*2,'tile budget '+most);
console.log('night levels',nightLevels.join(),'· most tiles at once',most.join())
}
if(part('zoom')){
// The enlarged scene: smooth map offline, imagery online, the same geometry.
setLens(false);loadTile=synthetic;redraw=draw;const show=z=>{zoom=z;fast=false;draw()},picture=()=>pixels(cv);
const wheelBy=y=>cv.onwheel({preventDefault(){},deltaMode:0,deltaY:y});
mode=1;mask=7;panelArea=10000;setSunView(false);az=1.19;el=.32;phase=83;update();
clean();show(1);requestTiles();assert(!asked.length&&!sceneWanted.length&&used()==='00','no requests at the start');
// Only the last step of each turn of the wheel is drawn.
redraw=()=>{};for(let i=0;i<60;i++)wheelBy(-300);draw();assert(zoom===20&&fast,'maximum');clearTimeout(zoomTimer);for(let i=0;i<60;i++)wheelBy(300);redraw=draw;draw();assert(zoom===.45,'minimum');clearTimeout(zoomTimer);
wheelBy(-100);$('reset').click();assert(zoom===1&&!fast,'reset is sharp');setSunView(false);
const sceneMost=[0,0],sharpest=[];
for(const [sunView,turn,tilt] of [[1,0,0],[0,1.19,.32],[0,1.5,1.45],[0,4,-1.5]])for(const z of [2,5,20]){
 setSunView(!!sunView);az=turn;el=tilt;clean();show(z);const plain=picture();requestTiles();
 sources.forEach((o,i)=>sceneMost[i]=max(sceneMost[i],o.wanted.length));
 assert(asked.length&&new Set(asked).size===asked.length&&sceneWanted.every(t=>tiles.get(t.key)?.data),'tiles in view');
 show(z);assert(used()!=='00'&&!plain.equals(picture()),'imagery in the scene');checkPositions();
 const level=dayTiles.level;fast=true;draw();assert(dayTiles.level===level,'same detail while moving');fast=false;
 if(sunView)sharpest.push(level)
}
assert(sharpest.every((v,i)=>!i||v>sharpest[i-1]),'level follows the zoom '+sharpest);
// Lens and scene keep separate lists.
setSunView(true);clean();show(5);setLens(true);lensAt=[512,430];setMagnification(300);clearTimeout(lensMoving);lensMoving=0;draw();
const own=sceneWanted.length;assert(own&&tileWanted.length&&tileWanted!==sceneWanted,'two lists');requestTiles();assert([...tileWanted,...sceneWanted].every(t=>tiles.get(t.key)?.data),'both loaded');
checkPositions();setLens(false);assert(sceneWanted.length===own,'scene list stays');
// Back at the start nothing is requested, and failures leave the smooth map.
clean();show(1);assert(!sceneWanted.length&&used()==='00','list cleared');requestTiles();assert(!asked.length,'quiet');
clean();loadTile=(url,done)=>{asked.push(url);done(null);return ()=>{}};show(20);const alone=picture();requestTiles();show(20);assert(asked.length&&alone.equals(picture()),'offline picture');
{const spin=$('lensSpin');clean();const late=[];loadTile=(url,done)=>{late.push(done);return ()=>{}};show(5);requestTiles();assert(late.length&&!spin.hidden,'wheel for the scene');late.forEach(f=>f(null));assert(spin.hidden,'wheel stops')}
clearTimeout(tileRetry);loadTile=()=>()=>{};
// The closed-form selection of visible panels matches an unclipped view.
for(const [m,d,z] of [[7,10000,20],[15,1000,8],[15,litMax,3],[15,10,20],[1,1,20]]){
 mask=m;panelArea=d;setSunView(false);az=1.19;el=.32;const a=Date.now();update();show(z);const ms=Date.now()-a;
 const full=target(view.w,view.h);full.ribbons=view.ribbons;const r=shot.r*view.w/shot.W;
 if(view.ribbons===dense()||!dense()){mesh(full,shot.f,r);let bad=0;for(let i=0;i<full.z.length;i++)if(full.z[i]!==view.z[i])bad++;assert(bad<=full.z.length*1e-4,'same panels '+bad)}
 console.log('scene',m,d+' km2, zoom',z,view.ribbons?'ribbons':'panels',ms,'ms');save('zoom'+m+'-'+d+'-'+z)
}
buttons('models')[2].click();mask=7;show(8);save('zoom-surface');
console.log('levels',sharpest.join(),'· most tiles at once',sceneMost.join())
}
}
clearTimeout(sweepTimer);console.log('snapshots',snapDir);console.log('passed')
}
`);
