// Runs all the tests, several parts at once, and fails if any of them fails. Run: npm test
// "npm test fresh" also repeats the flight of motion.js when nothing that it depends on has changed.
const {spawn}=require('child_process'),os=require('os'),path=require('path'),began=Date.now();
// The longest parts come first, so that the short ones fill the gaps.
const jobs=[['magnifier','zoom'],['simulator','core'],['simulator','panels'],['simulator','extremes'],['simulator','pressure'],['simulator','interface'],['simulator','bands'],['simulator','ribbon'],['magnifier','limits'],['magnifier','panels'],['language'],['magnifier','imagery'],['magnifier','bands'],['magnifier','night'],['magnifier','controls']];
const seconds=from=>((Date.now()-from)/1000).toFixed(0)+' s';let failed=0;
const run=([file,...args])=>new Promise(done=>{
 const start=Date.now(),name=[file,...args].join(' ');let text='';
 const job=spawn(process.execPath,[path.join(__dirname,file+'.js'),...args]);
 for(const pipe of [job.stdout,job.stderr])pipe.on('data',q=>text+=q);
 job.on('error',e=>text+=e);
 job.on('close',code=>{if(code!==0){failed++;console.log(text)}console.log((code===0?'passed  ':'FAILED  ')+name+', '+seconds(start));done()})
});
(async()=>{
 const waiting=jobs.slice(),worker=async()=>{while(waiting.length)await run(waiting.shift())};
 await Promise.all(Array.from({length:Math.max(1,Math.min(jobs.length,os.availableParallelism()-1))},worker));
 // The flight uses all cores by itself.
 await run(['motion',...process.argv.slice(2)]);
 console.log(failed?failed+' failed':'All tests passed',seconds(began));process.exitCode=failed?1:0
})();
