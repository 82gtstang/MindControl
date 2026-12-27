"""Register previously exported versions and preserve current user decisions."""
import sys, json, urllib.request, urllib.parse, urllib.error
from datetime import datetime,timezone
from pathlib import Path
folder=Path(sys.argv[1]);stage=Path(sys.argv[2]);link=(folder/'Review-Link.txt').read_text().strip()
uri=urllib.parse.urlsplit(link);key=urllib.parse.parse_qs(uri.fragment)['key'][0];base=uri.scheme+'://'+uri.netloc
opener=urllib.request.build_opener(urllib.request.ProxyHandler({}))
def api(path,payload=None):
    body=None if payload is None else json.dumps(payload,ensure_ascii=True).encode('utf-8')
    req=urllib.request.Request(base+path,data=body,headers={'X-Review':key,'Content-Type':'application/json'})
    with opener.open(req,timeout=120) as r:return json.load(r)
def register(m,fields):
    note=dict(m.get('review') or {})
    note['id']=m['id'];note['state']=note.get('state') if note.get('state') in ('Pending','Approved','Denied') else 'Pending'
    note['note']=note.get('note') if isinstance(note.get('note'),str) else ''
    note.update(fields)
    api('/review',note);m['review']=note

def pending(m):
    r=m.get('review') or {}
    return r.get('fixStatus')=='Requested' or (not r.get('fixStatus') and r.get('fixRequested') is True)
import time
if sys.argv[3]=='snapshot':
    allowed=json.loads((Path(__file__).parent/'targets.json').read_text())
    rows=[m for m in api('/list') if pending(m) and allowed.get(m['id'][:12])==m['review'].get('note')]
    (stage/'requests.json').write_text(json.dumps(rows))
    print('MATCHED',len(rows))
    sys.exit()
snap={m['id']:m['review'] for m in json.loads((stage/'requests.json').read_text())}
rows=json.loads((stage/'report.json').read_text(encoding='utf8'))
def index():return {m['id']:m for m in api('/list')}
for _ in range(10):
    idx=index()
    if all(r['new_id'] in idx for r in rows):break
    time.sleep(6)
for r in rows:
    a,b=r['source_id'],r['new_id']
    if b not in idx:print('NOT INDEXED',a[:8]);continue
    register(idx[b],dict(revisionOf=a,revisionStatus='Fixed',revisionDescription=r['description'],relatedModels=r.get('related',[])))
    m=index()[a];v=m.get('review') or {}
    if not pending(m) or any(v.get(k)!=snap[a].get(k) for k in ['fixRequestId','fixRequestedAt','state','note']):continue
    links=v.get('fixedBy') or []
    if isinstance(links,str):links=[links]
    register(m,dict(fixedBy=list(dict.fromkeys(links+[b])),fixStatus='Fixed',fixRequested=False))
idx=index()
print('RECHECK',sum(r['new_id'] in idx and idx[r['new_id']].get('review',{}).get('revisionOf')==r['source_id'] and not pending(idx[r['source_id']]) for r in rows),'of',len(snap))
for m in idx.values():
    if pending(m):print('OUTSTANDING',m['id'][:12])
if any(pending(idx[k]) for k in snap):sys.exit(1)
