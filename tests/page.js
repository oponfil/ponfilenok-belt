// The built page for the tests: "html" is the whole file, "code" its main script and "markup" the elements without the
// scripts, "tables" the tables as text, "partCount" the number of their parts. In a browser the tables and maps are read from the document. Here they come from the file.
const html=require('fs').readFileSync(require('path').resolve(__dirname,'../ponfilenok-belt.html'),'utf8'),tables={};let partCount=0;
for(const [,name,text] of html.matchAll(/<script type="text\/plain" class="part (\w+)">([^<]*)<\/script>/g)){tables[name]=(tables[name]||'')+text;partCount++}
const code=html.split('<script>')[1].split('</script>')[0].replace(/embedded\('(\w+)'\)/g,(_,name)=>{if(!tables[name])throw Error('no table '+name);return "'"+tables[name]+"'"});
// "opening" is the short script that runs while the rest of the page loads.
module.exports={html,code,tables,partCount,opening:html.split('<script id="opening">')[1].split('</script>')[0],markup:html.split('<main>')[1].split('</main>')[0].replace(/<script[^>]*>[^]*?<\/script>/g,'').replace(/base64,[^"]*/g,'')};
