# App ID kaydı: com.anduv.istanbulturu (İstanbul Turu). Varsa dokunmaz.
import jwt, time, json, os, urllib.request, urllib.error
KID=os.environ['ASC_KEY_ID']; ISS=os.environ['ASC_ISSUER_ID']
KEY=open(os.path.expanduser(f'~/private_keys/AuthKey_{KID}.p8')).read()
def api(m,p,b=None):
    t=jwt.encode({'iss':ISS,'exp':int(time.time())+600,'aud':'appstoreconnect-v1'},KEY,algorithm='ES256',headers={'kid':KID})
    r=urllib.request.Request('https://api.appstoreconnect.apple.com/'+p,method=m,data=json.dumps(b).encode() if b else None,headers={'Authorization':'Bearer '+t,'Content-Type':'application/json'})
    try:
        with urllib.request.urlopen(r) as f: x=f.read(); return json.loads(x) if x else {}
    except urllib.error.HTTPError as e: print('HATA',e.code,e.read().decode()[:400]); return None
BID='com.anduv.istanbulturu'
r=api('GET',f'v1/bundleIds?filter[identifier]={BID}') or {}
if any(x['attributes']['identifier']==BID for x in r.get('data',[])): print('zaten kayitli',BID)
else:
    r=api('POST','v1/bundleIds',{'data':{'type':'bundleIds','attributes':{'identifier':BID,'name':'Istanbul Turu','platform':'IOS'}}})
    print('kaydedildi' if r else 'kaydedilemedi', BID)
