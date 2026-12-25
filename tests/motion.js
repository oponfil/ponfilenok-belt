// Flies one panel of every orbit of BELT for a year and a third with model/pressure_check.cpp and checks that no
// neighbouring orbits shade each other. Run: node tests/motion.js [fresh] [densities in g/m2]    Needs a C++17 compiler.
// The flight takes about a minute on all cores and depends only on the orbits, the program, the compiler and this file.
// If none of them changed since the test last passed here, that result counts. "fresh" flies again in any case.
// All pairs are tested, because shading once hid between tested pairs: near 1,640-1,750 km, where the orbits are closest,
// and next to the empty altitudes above 2,200 km, where it can be seen only from the edge of the solar disk.
const {execFileSync,execFile}=require('child_process'),{createHash}=require('crypto'),fs=require('fs'),os=require('os'),path=require('path');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'ponfilenok-motion-')),check=path.join(dir,'pressure_check'),compiler=process.env.CXX||'c++';
const source=path.resolve(__dirname,'../model/pressure_check.cpp'),options=['-std=c++17','-O3','-ffast-math','-pthread'],years='1.35';
const words=process.argv.slice(2),fresh=words.includes('fresh'),given=words.filter(w=>w!=='fresh'),densities=given.length?given:[100,200,300,500];
const store=path.resolve(__dirname,'../node_modules/.cache/ponfilenok-motion.json'),passed=(()=>{try{return JSON.parse(fs.readFileSync(store,'utf8'))}catch{return {}}})();
const same=[fs.readFileSync(source),fs.readFileSync(path.resolve(__dirname,'../model/panel.hpp')),fs.readFileSync(__filename),options.join(' '),years,process.arch,execFileSync(compiler,['--version'])];
const layoutOf=density=>new Promise((done,fail)=>execFile(process.execPath,[path.join(__dirname,'pressure_layout.js'),density,30,1],{maxBuffer:1e8},(e,text)=>e?fail(e):done(text)));
Promise.all(densities.map(layoutOf)).then(layouts=>densities.forEach((density,i)=>{
 const layout=path.join(dir,density+'.txt');fs.writeFileSync(layout,layouts[i]);
 const hash=createHash('sha256');for(const part of [fs.readFileSync(layout),...same])hash.update(part).update('\0');const key=hash.digest('hex');
 if(!fresh&&passed[density]?.key===key){console.log(passed[density].result+' (unchanged since '+passed[density].date+')');return}
 if(!fs.existsSync(check))execFileSync(compiler,[...options,source,'-o',check]);
 const text=String(execFileSync(check,[layout,'orbits','B',years])),gaps=Array.from(text.matchAll(/^  [0-9.]+ and [0-9.]+   (-?[0-9.]+)/gm),m=>+m[1]),shaded=/pairs that shade each other: (\d+)/.exec(text);
 if(gaps.length!==3||!shaded||+shaded[1]||!(Math.min(...gaps)>0)||!/not enough on 0\.0% of the days/.test(text))throw Error('motion at '+density+' g/m2\n'+text);
 const result=density+' g/m2: smallest free gap '+(1000*Math.min(...gaps)).toFixed(1)+' m, no shading';console.log(result);
 passed[density]={key,result,date:new Date().toISOString().slice(0,10)};fs.mkdirSync(path.dirname(store),{recursive:true});fs.writeFileSync(store,JSON.stringify(passed,null,1))
})).catch(e=>{console.error(e);process.exitCode=1});
