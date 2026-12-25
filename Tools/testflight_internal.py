"""Creates the internal TestFlight group (all builds) and adds Emre as tester."""
import os, time, jwt, requests
from test_ekibi import ekip, gizle
KID, ISS, APP = os.environ['ASC_KEY_ID'], os.environ['ASC_ISSUER_ID'], os.environ['APP_ID']
tok = jwt.encode({'iss': ISS, 'iat': int(time.time()), 'exp': int(time.time()) + 900, 'aud': 'appstoreconnect-v1'},
                 open(os.environ['P8_PATH']).read(), algorithm='ES256', headers={'kid': KID, 'typ': 'JWT'})
H = {'Authorization': 'Bearer ' + tok, 'Content-Type': 'application/json'}
B = 'https://api.appstoreconnect.apple.com/v1/'
g = requests.get(B + 'apps/' + APP + '/betaGroups', headers=H).json().get('data', [])
grp = next((x for x in g if x['attributes'].get('isInternalGroup')), None)
if not grp:
    r = requests.post(B + 'betaGroups', headers=H, json={'data': {'type': 'betaGroups', 'attributes': {'name': 'Mr. Anduv! İç Test', 'isInternalGroup': True, 'hasAccessToAllBuilds': True},
                       'relationships': {'app': {'data': {'type': 'apps', 'id': APP}}}}})
    print('group', r.status_code, r.text[:300]); grp = r.json().get('data')
print('group id', grp and grp['id'])
def ekip_get(p):
    r = requests.get(B[:-4] + p, headers=H); return r.json() if r.ok else None
for mail in ekip(ekip_get)[1]:
    r = requests.post(B + 'betaTesters', headers=H, json={'data': {'type': 'betaTesters', 'attributes': {'email': mail, 'firstName': 'Emre', 'lastName': 'Anduv'},
                       'relationships': {'betaGroups': {'data': [{'type': 'betaGroups', 'id': grp['id']}]}}}})
    print('tester', r.status_code, gizle(r.text[:300]))
bl = requests.get(B + 'builds', params={'filter[app]': APP, 'sort': '-uploadedDate', 'limit': 3}, headers=H).json().get('data', [])
for b in bl: print('build', b['attributes'].get('version'), b['attributes'].get('processingState'))
