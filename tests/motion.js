// Flies one panel of every orbit of BELT for a year and a third with model/pressure_check.cpp and checks that no
// neighbouring orbits shade each other. Run: node tests/motion.js [densities in g/m2]    Needs a C++17 compiler.
// All pairs are tested, because shading once hid between tested pairs: near 1,640-1,750 km, where the orbits are closest,
// and next to the empty altitudes above 2,200 km, where it can be seen only from the edge of the solar disk.
const {execFileSync}=require('child_process'),fs=require('fs'),os=require('os'),path=require('path');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'ponfilenok-motion-')),check=path.join(dir,'pressure_check'),compiler=process.env.CXX||'c++';
execFileSync(compiler,['-std=c++17','-O3','-ffast-math','-pthread',path.resolve(__dirname,'../model/pressure_check.cpp'),'-o',check]);
const densities=process.argv.length>2?process.argv.slice(2):[100,200,300,500];
for(const density of densities){
 const layout=path.join(dir,density+'.txt');fs.writeFileSync(layout,execFileSync(process.execPath,[path.join(__dirname,'pressure_layout.js'),density,30,1],{maxBuffer:1e8}));
 const text=String(execFileSync(check,[layout,'orbits','A','1.35'])),gaps=Array.from(text.matchAll(/^  [0-9.]+ and [0-9.]+   (-?[0-9.]+)/gm),m=>+m[1]),shaded=/pairs that shade each other: (\d+)/.exec(text);
 if(gaps.length!==3||!shaded||+shaded[1]||!(Math.min(...gaps)>1.0065)||!/not enough on 0\.0% of the days/.test(text))throw Error('motion at '+density+' g/m2\n'+text);
 console.log(density+' g/m2: smallest gap '+Math.min(...gaps).toFixed(4)+' km, no shading');
}
