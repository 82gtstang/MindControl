from pathlib import Path
import os,shutil,stat,sys,time
p=Path(sys.argv[1]);s=p.read_text(encoding='utf8')
if 'MC-FIX-REQUESTS-4' in s:print('Fix requests already installed');sys.exit(0)
if 'MC-INSPECT-PRIORITY-3' not in s or 'MC-REVIEW-TWO-VIEWS' not in s:raise RuntimeError('Expected existing mobile viewer and approval tabs')
def replace(a,b):
    global s
    if s.count(a)!=1:raise RuntimeError('Expected one marker: '+a[:100])
    s=s.replace(a,b,1)
replace('</style>','''article .fix-marker{display:block;margin:8px 0;padding:7px 9px;border:1px solid #b59655;background:#352c1b;color:#ffe1a0;border-radius:7px;font-size:13px;font-weight:650}article .fix-marker[data-kind=fixed]{border-color:#488c65;background:#19392b;color:#c6f5d6}article .fix-marker[data-kind=partial]{border-color:#ae9259;background:#3b3020}article button.fix{background:#524021;border-color:#c69d56;min-width:54px}article .fix-marker[hidden]{display:none!important}article div{flex-wrap:wrap} </style>''')
replace('function dl(){','''/* MC-FIX-REQUESTS-4 */
function mcRevisionMarker(i,state){
 const c=xi[i.id]||{},marker=i.card.querySelector(".fix-marker"),button=i.card.querySelector(".fix");
 if(!marker||!button)return;
 const fixed=Boolean(c.revisionOf)||/Fixed-Revisions[\\\\/]/i.test(i.name);
 let label="",kind="request";
 if(fixed){label=c.revisionStatus==="Partial"?"FIXED PARTIALLY · REVIEW AGAIN":"FIXED · REVIEW AGAIN";kind=c.revisionStatus==="Partial"?"partial":"fixed"}
 else if(c.fixedBy?.length){label="REVISED VERSION AVAILABLE";kind="fixed"}
 else if(c.fixStatus==="Requested"||c.fixRequested){label="FIX REQUESTED"}
 marker.textContent=label;marker.dataset.kind=kind;marker.hidden=!label;
 button.textContent=c.fixStatus==="Requested"&&!c.fixedBy?.length?"Fix requested":"Fix";
 if(fixed&&state!=="Approved")i.card.style.order="-1";
}
function dl(){''')
replace('e.badge.textContent=state;e.badge.dataset.state=state;','e.badge.textContent=state;e.badge.dataset.state=state;mcRevisionMarker(e,state);')
replace('<h3></h3><b></b>','<h3></h3><p class=fix-marker hidden></p><b></b>')
replace('<button>Reset</button></div><span></span>','<button>Reset</button><button class=fix>Fix</button></div><span></span>')
replace('let[t,n,s,r]=e.querySelectorAll("button")','let[t,n,s,r,fbtn]=e.querySelectorAll("button")')
replace('function d(f){\n clearTimeout(l);const changed=f!==c.state;c.state=f;c.note=o.value;dl();','''function d(f,requestFix=false){
 clearTimeout(l);const changed=f!==c.state;
 const prior={fixRequested:c.fixRequested,fixStatus:c.fixStatus,fixRequestedAt:c.fixRequestedAt,fixRequestId:c.fixRequestId};
 if(requestFix){
  if(!o.value.trim()){a.textContent="Enter corrections first, then tap Fix.";o.focus();return;}
  c.fixRequested=true;c.fixStatus="Requested";c.fixRequestedAt=new Date().toISOString();
  c.fixRequestId=Date.now().toString(36)+"-"+Math.random().toString(36).slice(2,9);
 }
 c.state=f;c.note=o.value;dl();''')
replace('if(changed)mcNotice(i.name+" · "+f+" · saving…");','if(requestFix)mcNotice(i.name+" · saving fix request…");else if(changed)mcNotice(i.name+" · "+f+" · saving…");')
replace('if(g===u){a.textContent=Ys&&!i.file?"Saved on MSI":"Saved in this browser";if(changed)mcNotice(i.name+" · "+f+" · saved.");}','''if(g===u){a.textContent=requestFix?"Fix request saved":Ys&&!i.file?"Saved on MSI":"Saved in this browser";if(requestFix)mcNotice(i.name+" · fix requested. Your original decision is unchanged.");else if(changed)mcNotice(i.name+" · "+f+" · saved.");}''')
replace('if(g===u){c.state=i.lastPersisted;dl();','if(g===u){c.state=i.lastPersisted;if(requestFix)Object.assign(c,prior);dl();')
replace('r.onclick=()=>d("Pending"),t.textContent=', 'r.onclick=()=>d("Pending"),fbtn.onclick=()=>d(c.state,true),t.textContent=')
replace('xi[item.id]=item.review||{state:"Pending",note:""};ml(item)}}catch(err)', '''xi[item.id]=item.review||{state:"Pending",note:""};ml(item)}else if(item.review){const local=xi[item.id]||{};for(const key of ["revisionOf","revisionStatus","fixedBy","fixStatus"])if(Object.prototype.hasOwnProperty.call(item.review,key))local[key]=item.review[key]}}catch(err)''')
backup=p.with_name(p.name+'.before-fix-requests-4')
if not backup.exists():shutil.copy2(p,backup)
tmp=p.with_name(p.name+'.fix.tmp');tmp.write_text(s,encoding='utf8')
if not p.stat().st_mode&stat.S_IWRITE:p.chmod(p.stat().st_mode|stat.S_IWRITE)
for _ in range(10):
    try:tmp.replace(p);break
    except PermissionError:time.sleep(.4)
else:
    with p.open('r+b') as f:
        f.write(tmp.read_bytes());f.truncate();f.flush();os.fsync(f.fileno())
    assert p.read_bytes()==tmp.read_bytes()
    try:tmp.unlink()
    except OSError:pass
print('Fix button and revision marker installed; notes and approval states preserved')
