from pathlib import Path
import sys, os, shutil, stat, time
p=Path(sys.argv[1]);s=p.read_text(encoding='utf-8')
if 'MC-REVIEW-TWO-VIEWS' in s:
    print('Review views already installed');sys.exit(0)
if 'MC-GALLERY-REPAIR-2' not in s:raise RuntimeError('Expected previously updated MindControl gallery')
def replace(a,b):
    global s
    if s.count(a)!=1:raise RuntimeError('Expected exactly one marker: '+a[:100])
    s=s.replace(a,b,1)
replace('<p id=count></p>', '''<nav id=reviewPages aria-label="Review pages"><button id=approvalPage type=button aria-current=page>Approvals <span id=approvalCount></span></button><button id=deniedPage type=button>Denied <span id=deniedCount></span></button></nav><p id=count aria-live=polite></p>''')
replace('<select id=filter><option>All</option><option>Pending</option><option>Approved</option><option>Denied</option></select>','<select id=filter aria-label="Approval status"><option value=All>All approvals</option><option value=Pending>Awaiting approval</option><option value=Approved>Approved</option></select>')
replace('<main></main>', '<p id=decisionNotice role=status aria-live=polite hidden></p><p id=reviewEmpty hidden></p><main id=reviewModels></main>')
replace('</style>', '''#reviewPages{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin:22px 0 12px}#reviewPages button{text-align:left;padding:15px 13px;font-weight:650;display:flex;align-items:center;justify-content:space-between;gap:8px}#reviewPages button[aria-current=page]{background:#34433f;border-color:#dfb57a;color:#fff0db}#reviewPages span{font-variant-numeric:tabular-nums;background:#13201d;padding:3px 8px;border-radius:16px;font-weight:600;color:#d0dcd6}#decisionNotice,#reviewEmpty{padding:9px 12px;border:1px solid #46504d;border-radius:8px}article b[data-state=Approved]{color:#a6d9ba}article b[data-state=Denied]{color:#ffb4a9}</style>''')
replace('Ys=location.hash.startsWith("#key="),w0=location.hash.slice(5).trim()', 'Ys=new URLSearchParams(location.hash.slice(1)).has("key"),w0=(new URLSearchParams(location.hash.slice(1)).get("key")||"").trim()')
a=s.index('function dl(){');b=s.index('/* MC-GALLERY-REPAIR-2 */',a)
s=s[:a]+'''/* MC-REVIEW-TWO-VIEWS */
let mcView=new URLSearchParams(location.hash.slice(1)).get("view")==="denied"?"denied":"approvals";
function mcNotice(message){let p=cn("#decisionNotice");p.textContent=message;p.hidden=!message}
function dl(){
 let pending=0,approved=0,denied=0,visible=0;
 for(let e of as){
  let state=xi[e.id]?.state||"Pending";
  if(state==="Denied")denied++;else if(state==="Approved")approved++;else{pending++;state="Pending"}
  const show=mcView==="denied"?state==="Denied":state!=="Denied"&&(hl.value==="All"||hl.value===state);
  e.card.hidden=!show;e.card.style.order=state==="Approved"?"1":"0";
  e.badge.textContent=state;e.badge.dataset.state=state;
  if(show)visible++;
 }
 cn("#approvalCount").textContent=pending+approved;cn("#deniedCount").textContent=denied;
 cn("#approvalPage").setAttribute("aria-current",mcView==="approvals"?"page":"false");
 cn("#deniedPage").setAttribute("aria-current",mcView==="denied"?"page":"false");
 hl.hidden=mcView==="denied";
 cn("#count").textContent=mcView==="denied"?denied+" denied · "+as.length+" total":pending+" awaiting approval · "+approved+" approved · "+as.length+" total";
 const empty=cn("#reviewEmpty");empty.hidden=visible!==0;
 empty.textContent=mcView==="denied"?"No denied models. Denied models and their correction notes will appear here.":hl.value==="Approved"?"No approved models yet.":hl.value==="Pending"?"Nothing awaiting approval.":"No models in the approval view.";
}
function setMCView(view,push){
 mcView=view==="denied"?"denied":"approvals";
 if(push){
  const params=new URLSearchParams(location.hash.slice(1));
  if(mcView==="denied")params.set("view","denied");else params.delete("view");
  history.pushState(null,"",location.pathname+location.search+(params.toString()?"#"+params.toString():""));
 }
 dl();if(push)window.scrollTo(0,0);
}
cn("#approvalPage").onclick=()=>setMCView("approvals",true);
cn("#deniedPage").onclick=()=>setMCView("denied",true);
window.addEventListener("popstate",()=>setMCView(new URLSearchParams(location.hash.slice(1)).get("view"),false));
window.addEventListener("hashchange",()=>setMCView(new URLSearchParams(location.hash.slice(1)).get("view"),false));
hl.onchange=dl;
''' + s[b:]
a=s.index('function d(f){clearTimeout(l)');b=s.index('o.oninput=',a)
s=s[:a]+'''i.lastPersisted=c.state;
function d(f){
 clearTimeout(l);const changed=f!==c.state;c.state=f;c.note=o.value;dl();
 const g=++u; a.textContent="Saving…";const payload={id:i.id,...c};
 if(changed)mcNotice(i.name+" · "+f+" · saving…");
 h=h.then(async()=>{
  try{
   if(Ys&&!i.file)await mo("review",payload);else localStorage.mcNotes=JSON.stringify(xi);
   i.lastPersisted=payload.state;
   if(g===u){a.textContent=Ys&&!i.file?"Saved on MSI":"Saved in this browser";if(changed)mcNotice(i.name+" · "+f+" · saved.");}
  }catch(err){
   if(g===u){c.state=i.lastPersisted;dl();a.textContent="Save failed — export feedback now";mcNotice("Could not save "+i.name+". The previous status was restored; your correction text is still here. Retry or export feedback.");}
  }
 });
}
''' + s[b:]
replace('model.card.querySelector("textarea").value=xi["mug-v1"].note||"";dl()', 'model.lastPersisted=mug.state;model.card.querySelector("textarea").value=xi["mug-v1"].note||"";dl()')
backup=p.with_name(p.name+'.before-two-views')
if not backup.exists():shutil.copy2(p,backup)
tmp=p.with_name(p.name+'.two-views.tmp');tmp.write_text(s,encoding='utf-8')
if not p.stat().st_mode&stat.S_IWRITE:p.chmod(p.stat().st_mode|stat.S_IWRITE)
for _ in range(10):
    try:tmp.replace(p);break
    except PermissionError:time.sleep(.4)
else:
    with p.open('r+b') as f:
        f.write(tmp.read_bytes());f.truncate();f.flush();os.fsync(f.fileno())
    if p.read_bytes()!=tmp.read_bytes():raise RuntimeError('Page update failed integrity verification')
    try:tmp.unlink()
    except OSError:pass
print('Two review views installed; original page and feedback preserved')
