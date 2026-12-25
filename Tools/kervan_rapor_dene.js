/* Sefer Raporu denetimi: Klasik'in kendi satırları (index.html jobCosts + deadline + showReport, js/firma.js kiraları) ile Modern'in
   Source/AyazUnreal/KervanRapor.h hesabı aynı girdilerde aynı sonucu vermeli.
   Kullanım: node Tools/kervan_rapor_dene.js <kervan-yolu>/www/index.html   (c++ gerekir; tarayıcı gerekmez) */
const fs=require('fs'),os=require('os'),path=require('path'),{execFileSync}=require('child_process');
const src=fs.readFileSync(process.argv[2],'utf8'),al=(re,ad)=>{const m=src.match(re);if(!m)throw Error('Klasik kaynakta bulunamadı: '+ad);return m[0]};
const kod=[al(/const JT=\{.*?\}\};/,'JT'),al(/const IMPORT=\[.*?\];/,'IMPORT'),al(/const HEAVY=\[.*?\];/,'HEAVY'),al(/const DUZ_REG=\{.*?\};/,'DUZ_REG'),
 al(/function jobCosts\(j\)\{[\s\S]*?\n return c\}/,'jobCosts')].join('\n');
const dl=al(/deadline:m==='career'\?(Math\.round\(.*?\)):0,deliverT/,'deadline').replace(/^deadline:m==='career'\?/,'').replace(/:0,deliverT$/,'');
const hes=al(/const dmgCut=nd\?.*?;const ded=.*?;const ins=.*?;/,'hasar')+al(/const late=Math\.max.*?;const lateCut=.*?;const bonus=.*?;/,'gecikme')+al(/const net=Math\.round\(.*?\);/,'net')+al(/const bek=.*?;/,'bek')+al(/const st=net>.*?;/,'st');
const klasik=new Function('g',`${kod}
 const REG='marmara',RG=()=>({}),ROADLEN=g.yol,job={type:g.t,fee:g.F,reg:REG},F=g.F,nd=g.nd,G={dmg:g.dmg,deliverT:g.sure,tickets:g.tik,fines:g.ceza};
 const c=jobCosts(job);if(g.t==='kanat')c.push(['k_kira_tel',-Math.round(F*.10/50)*50]);if(g.t==='nasel'||g.t==='aktarma')c.push(['k_kira_spmt',-Math.round(F*.07/50)*50]);
 G.deadline=${dl};const fines=G.fines||0,csum=c.reduce((a,x)=>a+x[1],0)-g.yakit;${hes}
 return [G.deadline,csum,dmgCut,ins,lateCut,bonus,net,st]`);
let s=1923;const r=()=>(s=(s*1103515245+12345)%2147483648)/2147483648,T=['kasa','kule','kanat','nasel','hub','aktarma','ankraj','konteyner','yedek','donus'],D=[];
for(let i=0;i<4000;i++){const nd=Math.floor(r()*4);D.push({t:T[i%10],F:Math.round((9000+r()*70000)/50)*50,yol:9000+r()*9000,nd,dmg:nd?r()*100:r()*4,sure:r()*2600,ceza:0,tik:0,yakit:Math.round(r()*200)*50});
 if(r()<.4){const x=D[D.length-1];x.tik=1+Math.floor(r()*3);x.ceza=x.tik*2500}}
D[0]={t:'kasa',F:18550,yol:14000,nd:0,dmg:0,sure:900,ceza:0,tik:0,yakit:4000};
const g=fs.mkdtempSync(path.join(os.tmpdir(),'kvrapor-')),cc=path.join(g,'a.cpp');
fs.writeFileSync(cc,`#include "${path.resolve(__dirname,'../Source/AyazUnreal/KervanRapor.h')}"
#include <cstdio>
int main(){char t[16];double F,y,d,s,c,m;int n,k;while(scanf("%15s %lf %lf %d %lf %lf %lf %d %lf",t,&F,&y,&n,&d,&s,&c,&k,&m)==9){KvRapor::FKalem L[KvRapor::KalemSay];int N=KvRapor::Masraf(F,t,true,L);double cs=-m;for(int i=0;i<N;i++)cs+=L[i].Tl;
double dl=KvRapor::SureSiniri(y,t);auto R=KvRapor::Hesapla(F,n,d,s,dl,c,k,cs);printf("%.6f %.6f %.6f %.6f %.6f %.6f %.6f %d\\n",dl,cs,R.Hasar,R.Sigorta,R.Gecikme,R.Prim,R.Net,R.Yildiz);}}`);
execFileSync('c++',['-std=c++17','-O1','-o',path.join(g,'a'),cc],{stdio:'inherit'});
const cik=execFileSync(path.join(g,'a'),{input:D.map(x=>[x.t,x.F,x.yol,x.nd,x.dmg,x.sure,x.ceza,x.tik,x.yakit].join(' ')).join('\n')}).toString().trim().split('\n').map(l=>l.split(' ').map(Number));
fs.rmSync(g,{recursive:true});let kotu=0;const yil=[0,0,0,0];
D.forEach((x,i)=>{const k=klasik(x);yil[k[7]]++;if(!cik[i]||k.some((v,q)=>Math.abs(v-cik[i][q])>.01)){if(kotu++<5)console.log('FARK',JSON.stringify(x),'\n klasik',k.join(' '),'\n modern',(cik[i]||[]).join(' '))}});
console.log(`${D.length} rapor karşılaştırıldı, ${kotu} fark; yıldız dağılımı 1:${yil[1]} 2:${yil[2]} 3:${yil[3]}; örnek sefer 1: ${klasik(D[0]).join(' ')}`);process.exit(kotu?1:0);
