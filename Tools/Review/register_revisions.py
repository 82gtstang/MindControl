"""Register previously exported versions and preserve current user decisions."""
import sys, json, urllib.request, urllib.parse, urllib.error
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
rows=[]
for p in sorted(stage.glob('*/report.json')):
    try:rows.extend(x for x in json.loads(p.read_text(encoding='utf-8-sig')) if x.get('status')=='ready')
    except (OSError,ValueError):continue
models=api('/list');indexed={m['id']:m for m in models}
n=0;fail=0;oldfixed=0
for r in rows:
    new=indexed.get(r['new_id']);old=indexed.get(r['source_id'])
    if not new or not old:
        print('NOT INDEXED',r['new_id'][:8]);continue
    try:
        status=r.get('revision_status','Fixed')
        fields={'revisionOf':r['source_id'],'revisionStatus':status,'revisionDescription':r.get('description','Refined model')}
        if r.get('related'):fields['relatedModels']=r['related']
        register(new,fields)
        cur=old.get('review') or {}
        # Do not clear a newer correction request on the original.
        if cur.get('fixRequestId')==r.get('request_id') and r.get('request_id'):
            fixed=cur.get('fixedBy') or []
            if isinstance(fixed,str):fixed=[fixed]
            register(old,{'fixedBy':list(dict.fromkeys(fixed+[r['new_id']])),'fixStatus':status,'fixRequested':False})
            oldfixed+=1
        n+=1
    except urllib.error.HTTPError as ex:
        print('REGISTER FAILED',r['new_id'][:8],ex.code);fail+=1
    except Exception as ex:
        print('REGISTER FAILED',r['new_id'][:8],type(ex).__name__);fail+=1
print('REGISTERED',n,'versions;',oldfixed,'original requests matched;',fail,'errors')
if fail:sys.exit(1)
