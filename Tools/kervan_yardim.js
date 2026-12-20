/* Kervan Yolu Klasik → Modern: "Nasıl Oynanır" ekranının TEK KAYNAĞI web oyunudur. Web index.html başsız tarayıcıda açılır, Klasik'in kendi
   HELP (ipucu kartları), KEYS (klavye ve oyun kolu) ve ekran başlıkları (T('help'), T('keys')) TR+EN okunur.
   Kullanım: NODE_PATH=$(npm root -g) node Tools/kervan_yardim.js <kervan-yolu>/www/index.html Tools/Data/kervan/yardim.json ; sonra python3 Tools/kervan_sefer_h.py
   Not: "Lisanslar ve kaynaklar" kartı buradan gelmez; Modern'in varlıkları (Unreal, Sketchfab, Poly Haven…) Klasik'inkinden farklıdır, metni Tur.cpp'de. */
const {chromium}=require('playwright');const path=require('path');
(async()=>{let b;try{b=await chromium.launch({executablePath:'/usr/bin/google-chrome',args:['--use-gl=swiftshader','--enable-unsafe-swiftshader']})}catch(e){b=await chromium.launch({args:['--use-gl=swiftshader','--enable-unsafe-swiftshader']})}
const p=await b.newPage();const errs=[];p.on('pageerror',e=>errs.push(e.message));
await p.goto('file://'+path.resolve(process.argv[2]));await p.waitForTimeout(4000);
const r=await p.evaluate(()=>{const res={};for(const lg of ['tr','en']){pickLang(lg);res[lg]={help:T('help'),keys:T('keys'),ipucu:HELP[lg],tus:KEYS[lg]}}return res});
require('fs').writeFileSync(process.argv[3]||'yardim.json',JSON.stringify(r,null,1));
console.log('hata:',errs.slice(0,5));for(const lg of ['tr','en'])console.log(lg,r[lg].help,'·',r[lg].ipucu.length,'kart ·',r[lg].tus.length,'tuş satırı');await b.close()})();
