/* Kervan Yolu Klasik → Modern: sefer tablosunun TEK KAYNAĞI web oyunudur. Bu betik web index.html'yi başsız Chrome'da açar, sefer(1..1923) ve bölgeleri olduğu gibi Tools/Data/kervan/seferler.json'a döker.
   Kullanım: NODE_PATH=$(npm root -g) node Tools/kervan_seferler.js <kervan-yolu>/www/index.html  (çıktıyı Tools/Data/kervan/ altına taşı). Elle düzenleme yok. */
const {chromium}=require('playwright');const path=require('path');
(async()=>{const b=await chromium.launch({executablePath:'/usr/bin/google-chrome',args:['--use-gl=swiftshader','--enable-unsafe-swiftshader']});
const p=await b.newPage();const errs=[];p.on('pageerror',e=>errs.push(e.message));
await p.goto('file://'+path.resolve(process.argv[2]));await p.waitForTimeout(4000);
const r=await p.evaluate(()=>{const out=[];for(let n=1;n<=BOLUM_N;n++){const j=sefer(n);out.push(j)}
 const reg={};for(const k of REG_KEYS){const R=REGIONS[k];reg[k]={name:R.name,from:R.from,to:R.to,rota:R.rota||null,fee:R.fee,snow:!!R.snow,fog:!!R.fog}}
 return {seferler:out,bolgeler:reg,regKeys:REG_KEYS,jt:JT}});
require('fs').writeFileSync('seferler.json',JSON.stringify(r));console.log('hata:',errs.slice(0,5));console.log(r.seferler.length,JSON.stringify(r.seferler.slice(0,8)));
const c={},t={};for(const s of r.seferler){c[s.reg]=(c[s.reg]||0)+1;t[s.type]=(t[s.type]||0)+1}console.log(c,t,Object.keys(r.seferler[10]));await b.close()})();
