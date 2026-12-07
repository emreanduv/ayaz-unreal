/* Kervan Yolu Klasik → Modern: kariyer kartlarının TEK KAYNAĞI web oyunudur. Web index.html başsız Chrome'da açılır, her sefer için Klasik'in kendi renderMenu() kartı (TR+EN) okunur.
   Kullanım: NODE_PATH=$(npm root -g) node Tools/kervan_kartlar.js <kervan-yolu>/www/index.html Tools/Data/kervan/kartlar.json ; sonra python3 Tools/kervan_sefer_h.py */
const {chromium}=require('playwright');const path=require('path');
(async()=>{const b=await chromium.launch({executablePath:'/usr/bin/google-chrome',args:['--use-gl=swiftshader','--enable-unsafe-swiftshader']});
const p=await b.newPage();const errs=[];p.on('pageerror',e=>errs.push(e.message));
await p.goto('file://'+path.resolve(process.argv[2]));await p.waitForTimeout(5000);
const r=await p.evaluate(()=>{const res={};const N=BOLUM_N;
 for(const lg of ['tr','en']){pickLang(lg);SAVE.tab='career';SAVE.done={};const kartlar=[];
  for(let n=1;n<=N;n++){nextSefer=()=>n;renderMenu();const c=document.querySelector('#mBody .jobcard');
   kartlar.push({b:c.querySelector('h3').textContent,s:[...c.querySelectorAll('.kv')].map(k=>[k.querySelector('span').textContent,k.querySelector('b').textContent,k.querySelector('b').className||'']),a:(c.querySelector('.small')||{}).textContent||''})}
  res[lg]={kart:kartlar,free:T('free'),career:T('career'),start:T('startJob'),sub:T('sub'),freeDesc:T('freeDesc'),total:T('total'),km:T('km'),done:T('done'),fullT:T('fullT')}}
 return res});
require('fs').writeFileSync(process.argv[3]||'kartlar.json',JSON.stringify(r));console.log('hata:',errs.slice(0,5));for(const n of [0,2,5,8,12])console.log(JSON.stringify(r.tr.kart[n]));console.log(JSON.stringify(r.en.kart[2]));
const a=r.tr.kart.find(k=>/Acil|ACİL|acil/.test(JSON.stringify(k)));console.log('acil',JSON.stringify(a));await b.close()})();
