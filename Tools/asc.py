"""Registers the bundle id and checks that the App Store Connect app record exists."""
import os, sys, time, jwt, requests
KID, ISS, BID = os.environ['ASC_KEY_ID'], os.environ['ASC_ISSUER_ID'], os.environ['BUNDLE_ID']
tok = jwt.encode({'iss': ISS, 'iat': int(time.time()), 'exp': int(time.time()) + 900, 'aud': 'appstoreconnect-v1'},
                 open(os.environ['P8_PATH']).read(), algorithm='ES256', headers={'kid': KID, 'typ': 'JWT'})
H = {'Authorization': 'Bearer ' + tok, 'Content-Type': 'application/json'}
r = requests.get('https://api.appstoreconnect.apple.com/v1/bundleIds', params={'filter[identifier]': BID}, headers=H).json()
if [d for d in r.get('data', []) if d['attributes']['identifier'] == BID]:
    print('bundle id ok:', BID)
else:
    r = requests.post('https://api.appstoreconnect.apple.com/v1/bundleIds', headers=H, json={'data': {'type': 'bundleIds', 'attributes': {'identifier': BID, 'name': 'Ayaz Kopru', 'platform': 'IOS'}}})
    print('bundle id register:', r.status_code, r.text[:300])
a = requests.get('https://api.appstoreconnect.apple.com/v1/apps', params={'filter[bundleId]': BID}, headers=H).json()
apps = a.get('data', [])
print('APP_RECORD=' + (apps[0]['id'] if apps else 'NONE'))
