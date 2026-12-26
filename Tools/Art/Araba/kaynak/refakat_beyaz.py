# araba_pikap.glb → araba_refakat.glb (refakat kamyoneti): yalnız gövde dokusunun yeşili beyaza döner, dokular küçültülür.
# Kullanım: python3 refakat_beyaz.py ../araba_pikap.glb ../araba_refakat.glb  (numpy ve ffmpeg gerekir)
import json,struct,subprocess,sys,numpy as np
src,dst=sys.argv[1:]
b=open(src,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; j=json.loads(b[20:20+n]); bn=b[28+n:]
views=[bn[v.get('byteOffset',0):v.get('byteOffset',0)+v['byteLength']] for v in j['bufferViews']]
def raw(p,s): return np.frombuffer(subprocess.run(['ffmpeg','-v','error','-f','png_pipe','-i','-','-vf',f'scale={s}:{s}:flags=area','-f','rawvideo','-pix_fmt','rgba','-'],input=p,capture_output=True,check=True).stdout,np.uint8).reshape(s,s,4)
def png(a): s=a.shape[0]; return subprocess.run(['ffmpeg','-v','error','-f','rawvideo','-pix_fmt','rgba' ,'-s',f'{s}x{s}','-i','-','-frames:v','1','-c:v','png','-compression_level','9','-f','image2pipe','-'],input=a.tobytes(),capture_output=True,check=True).stdout
body=j['textures'][[m for m in j['materials'] if m['name'].startswith('Body')][0]['pbrMetallicRoughness']['baseColorTexture']['index']]['source']
for i,im in enumerate(j['images']):
    a=raw(views[im['bufferView']],1024 if i==body else 512)
    if i==body:
        f=a[...,:3].astype(float)/255; g=f[...,1]; m=np.clip((g-np.maximum(f[...,0],f[...,2]))/np.maximum(g,1e-3)*3,0,1)[...,None]
        ust=np.percentile(g[m[...,0]>.9],90); sh=np.clip(g/ust,0,1.05)[...,None]**.2
        w=np.array([.957,.957,.941])*sh; a=np.dstack([(np.clip(f*(1-m)+w*m,0,1)*255).round().astype(np.uint8),a[...,3:]]); print('yesil ust',ust,'oran',(m>.5).mean())
    views[im['bufferView']]=png(a)
o=bytearray()
for v,d in zip(j['bufferViews'],views):
    while len(o)%4:o.append(0)
    v['byteOffset']=len(o); v['byteLength']=len(d); o+=d
while len(o)%4:o.append(0)
j['buffers'][0]['byteLength']=len(o); js=json.dumps(j,separators=(',',':')).encode(); js+=b' '*(-len(js)%4)
open(dst,'wb').write(struct.pack('<III',0x46546C67,2,28+len(js)+len(o))+struct.pack('<II',len(js),0x4E4F534A)+js+struct.pack('<II',len(o),0x4E4942)+bytes(o))
