// The scene with its overlay and the lens as one picture, for the snapshots.
module.exports=`
function exportFrame(){
 const out=document.createElement('canvas');
 out.width=max(hud.width,cv.width);out.height=max(hud.height,cv.height);
 const ctx=out.getContext('2d');
 ctx.drawImage(cv,0,0,out.width,out.height);
 ctx.drawImage(hud,0,0,out.width,out.height);
 if(lensOn&&!outside&&shot){
  const el=$('lens'),k=out.width/shot.W,half=lensSize(shot.W,shot.H)/2,x=parseFloat(el.style.left)+half,y=parseFloat(el.style.top)+half;
  ctx.save();ctx.scale(k,out.height/shot.H);ctx.beginPath();ctx.roundRect(x-half,y-half,2*half,2*half,8);ctx.save();ctx.clip();
  ctx.drawImage(el,x-half,y-half,2*half,2*half);ctx.restore();
  ctx.strokeStyle='#6fc9cd';ctx.lineWidth=1.5;ctx.stroke();ctx.restore()
 }
 return out
}
`;
