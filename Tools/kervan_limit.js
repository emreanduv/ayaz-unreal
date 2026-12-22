/* Kervan Yolu Klasik → Modern: rota boyunca hız sınırı (Klasik baseLimit + dunya.js kent kesimi KENT) ve EDS kameraları (CAMS).
   TEK KAYNAK web oyunudur: index.html başsız Chrome'da açılır, bölge kurulur, baseLimit(i) her rota noktası için okunur ve değiştiği yerler metre olarak yazılır.
   Kullanım: NODE_PATH=$(npm root -g) node Tools/kervan_limit.js <kervan-yolu>/www/index.html [bolge=marmara]  → limit-<bolge>.json (Tools/Data/kervan/ altına taşı). Elle düzenleme yok. */
const {chromium}=require('playwright');const path=require('path');
(async()=>{const reg=process.argv[3]||'marmara';
const b=await chromium.launch({executablePath:'/usr/bin/google-chrome',args:['--use-gl=swiftshader','--enable-unsafe-swiftshader']});
const p=await b.newPage();const errs=[];p.on('pageerror',e=>errs.push(e.message));
await p.goto('file://'+path.resolve(process.argv[2]));await p.waitForTimeout(4000);
await p.evaluate(r=>{buildRegion(r)},reg);await p.waitForTimeout(3000);
const r=await p.evaluate(()=>{const ds=ROADLEN/(NS-1);const GR=ROTA.yol(RG().rota);
 /* Modern koordinatı: X kuzey, Y doğu (ham rota başlangıcına göre metre; Tools/kervan_hazirla.py ile aynı taban) */
 const mod=i=>{const q=GR.geri(RS[i].x,RS[i].z);return[+q[1].toFixed(1),+q[0].toFixed(1)]};
 const seg=[];let prev=null;
 for(let i=0;i<NS;i++){const l=baseLimit(i);if(l!==prev){seg.push({s:+(i*ds).toFixed(1),son:+((NS-1-i)*ds).toFixed(1),lim:l,p:mod(i)});prev=l}}
 return {roadlen:+ROADLEN.toFixed(1),ns:NS,ds:+ds.toFixed(4),kent:!!(window.KENT&&KENT.length),limit:seg,cams:CAMS.map(c=>({s:+(c*ds).toFixed(1),p:mod(c)})),heavy:HEAVY}});
require('fs').writeFileSync('limit-'+reg+'.json',JSON.stringify(r));console.log('hata:',errs.slice(0,5));console.log(JSON.stringify(r));await b.close()})();
