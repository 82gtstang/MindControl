"""Display Fix Pending separately from the stored review decision."""
from pathlib import Path
import os,shutil,sys,time
p=Path(sys.argv[1]);s=p.read_text(encoding='utf8')
if 'MC-FIX-PENDING-5' in s:
    print('Fix Pending display already present')
    raise SystemExit(0)
if 'MC-FIX-REQUESTS-4' not in s:raise RuntimeError('Fix button update missing')
def replace(a,b):
    global s
    if s.count(a)!=1:raise RuntimeError('Expected exactly one patch target: '+a[:80])
    s=s.replace(a,b,1)
replace('/* MC-FIX-REQUESTS-4 */','''/* MC-FIX-REQUESTS-4 */
/* MC-FIX-PENDING-5 */
function mcFixPending(c){return c?.fixStatus==="Requested"||(!c?.fixStatus&&c?.fixRequested===true)}''')
replace('if(fixed){label=c.revisionStatus','if(mcFixPending(c)){label=""}\n else if(fixed){label=c.revisionStatus')
replace(' else if(c.fixStatus==="Requested"||c.fixRequested){label="FIX REQUESTED"}','')
replace('button.textContent=c.fixStatus==="Requested"&&!c.fixedBy?.length?"Fix requested":"Fix";','button.textContent=mcFixPending(c)?"Fix pending":"Fix";')
replace('let pending=0,approved=0,denied=0,visible=0;','let pending=0,approved=0,denied=0,visible=0,fixPending=0,deniedFixPending=0;')
replace('  const show=mcView==="denied"?state==="Denied":state!=="Denied"&&(hl.value==="All"||hl.value===state);','''  const requiresFix=mcFixPending(xi[e.id]),displayState=requiresFix?"Fix Pending":state;
  if(requiresFix){if(state==="Denied")deniedFixPending++;else{fixPending++;if(state==="Pending")pending--;else if(state==="Approved")approved--;}}
  const show=mcView==="denied"?state==="Denied":state!=="Denied"&&(hl.value==="All"||hl.value===displayState);''')
replace('e.badge.textContent=state;e.badge.dataset.state=state;mcRevisionMarker(e,state);','e.badge.textContent=displayState;e.badge.dataset.state=displayState;mcRevisionMarker(e,state);')
replace('textContent=pending+approved;cn("#deniedCount")','textContent=pending+approved+fixPending;cn("#deniedCount")')
replace('denied+" denied · "+as.length+" total":pending+" awaiting approval · "+approved+" approved · "+as.length+" total"','denied+" denied · "+deniedFixPending+" fix pending · "+as.length+" total":pending+" awaiting approval · "+fixPending+" fix pending · "+approved+" approved · "+as.length+" total"')
replace('hl.value==="Pending"?"Nothing awaiting approval.":','hl.value==="Pending"?"Nothing awaiting approval.":hl.value==="Fix Pending"?"No fixes pending.":')
replace('<option value=Pending>Awaiting approval</option>','<option value=Pending>Awaiting approval</option><option value="Fix Pending">Fix pending</option>')
replace('</style>','article b[data-state="Fix Pending"]{color:#ffd18a;background:#3e301c;border:1px solid #bc9557;border-radius:6px;padding:4px 8px;display:inline-block;width:max-content;margin:6px 0}</style>')
replace('["revisionOf","revisionStatus","fixedBy","fixStatus"]','["revisionOf","revisionStatus","fixedBy","fixStatus","fixRequested","fixRequestId"]')
backup=p.with_name(p.name+'.before-fix-pending-5')
if not backup.exists():shutil.copy2(p,backup)
tmp=p.with_name(p.name+'.fixpending.tmp');tmp.write_text(s,encoding='utf8')
for _ in range(10):
    try:tmp.replace(p);break
    except PermissionError:time.sleep(.4)
else:
    # Do not rewrite an active file in place: retry on next workflow.
    raise RuntimeError('Could not atomically replace gallery HTML')
print('Fix Pending badge, count and filter installed; original persisted approval states unchanged')
