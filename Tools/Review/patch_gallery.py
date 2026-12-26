from pathlib import Path
import sys, shutil, os, stat, time
p=Path(sys.argv[1])
s=p.read_text(encoding='utf-8')
if 'MC-GALLERY-REPAIR-2' in s:
    print('Gallery already patched')
    sys.exit(0)
def replace(a,b):
    global s
    if s.count(a)!=1: raise RuntimeError('Expected one gallery code marker: '+a[:100])
    s=s.replace(a,b,1)
replace('<p id=count></p><nav>', '<p id=count></p><p id=info role=status aria-live=polite>Connecting to MSI…</p><nav><button id=retry hidden>Refresh models</button><button id=changeKey hidden>Access key</button>')
replace('<footer id=info></footer>','')
replace('</style>','[hidden]{display:none!important}#info{padding:10px 12px;border:1px solid #46504d;border-radius:8px}article>button:first-child{min-height:160px}article>button:first-child:not(:has(img)){padding:14px} </style>')
replace('w0=location.hash.slice(5)', 'w0=location.hash.slice(5).trim()')
replace('headers:{"X-Review":w0},...e&&{method:"POST",body:JSON.stringify(e)}','cache:"no-store",headers:{"X-Review":w0},...e&&{method:"POST",body:JSON.stringify(e)}')
replace('if(!t.ok)throw Error(t.status);return t','if(!t.ok)throw Error("HTTP "+t.status);return t')
replace('var Tu=Promise.resolve();function ml(i)', '''/* MC-GALLERY-REPAIR-2 */ var Tu=Promise.resolve();
const mcObserver=typeof IntersectionObserver==="function"?new IntersectionObserver(entries=>{for(const entry of entries)if(entry.isIntersecting){mcObserver.unobserve(entry.target);entry.target.mcLoad()}},{rootMargin:"140px"}):null;
function ml(i)''')
start='t.disabled=!0,dl(),Tu=Tu.then(async()=>{for(;ll.open||os;)await new Promise(f=>setTimeout(f,200));os=!0;try{await Au(i,!1);let f=cl("img");f.src=fl.toDataURL("image/jpeg",.94),f.alt="Inspect "+i.name,t.replaceChildren(f),t.disabled=!1}catch{t.textContent="Preview unavailable",n.disabled=!0}finally{os=!1}}),t.onclick=async()=>{for(;os;)await new Promise(f=>setTimeout(f,100));os=!0;try{await Au(i,!0),cn("#title").textContent=i.name,ll.showModal()}finally{os=!1}}'
end='''t.textContent="Tap to inspect 3D model";dl();
let scheduled=false;
t.mcLoad=()=>{if(scheduled)return;scheduled=true;Tu=Tu.then(async()=>{for(;ll.open||os;)await new Promise(f=>setTimeout(f,200));os=true;try{t.textContent="Loading preview…";await Au(i,false);const f=cl("img");f.src=fl.toDataURL("image/jpeg",.9);f.alt="Inspect "+i.name;t.replaceChildren(f)}catch(err){t.textContent="Tap to retry 3D preview";scheduled=false}finally{os=false}})};
if(mcObserver)mcObserver.observe(t);else if(i.id==="mug-v1")t.mcLoad();
t.onclick=async()=>{if(ll.open)return;for(;os;)await new Promise(f=>setTimeout(f,100));os=true;try{await Au(i,true);cn("#title").textContent=i.name;ll.showModal()}catch(err){t.textContent="Could not load model — tap to retry";console.warn("Model preview unavailable",err.message)}finally{os=false}}'''
replace(start,end)
start=s.index('if(Ys)try{xi["mug-v1"]=')
end=s.index('\n/*! Bundled license information:',start)
s=s[:start]+'''if(Ys){
cn("label").hidden=true;cn("#retry").hidden=false;cn("#changeKey").hidden=false;
cn("#changeKey").onclick=()=>{const entered=prompt("Enter your private review access key from Review-Link.txt");if(entered&&entered.trim()){location.hash="key="+entered.trim();location.reload()}};
}
ml({id:"mug-v1",name:"Glass ale mug · Concept 01"});
if(Ys){
let syncing=false;
async function syncMC(){
 if(syncing)return;syncing=true;cn("#retry").disabled=true;
 Eu("Connecting to MSI — retrieving model list…");
 try{
  const result=await(await mo("list")).json();
  const data=Array.isArray(result)?result:result.models;
  if(!Array.isArray(data))throw Error("Invalid model list");
  data.sort((a,b)=>Number(/BlenderExports-2026-12-25/i.test(b.name))-Number(/BlenderExports-2026-12-25/i.test(a.name)));
  let skipped=0;
  for(const item of data){try{if(typeof item.id!=="string"||typeof item.name!=="string")throw Error("Invalid model");if(!as.some(a=>a.id===item.id)){xi[item.id]=item.review||{state:"Pending",note:""};ml(item)}}catch(err){skipped++;console.warn("Gallery entry skipped",err.message)}}
  dl();
  const exports=data.filter(a=>/BlenderExports-2026-12-25/i.test(a.name)).length;
  Eu("Connected to MSI · "+data.length+" model versions · "+exports+" Blender exports"+(skipped?" · "+skipped+" entries could not be displayed":"")+". Tap a model to rotate it.");
  try{const mug=await(await mo("concept")).json();if(mug&&mug.state){Object.assign(xi["mug-v1"],mug);const model=as.find(a=>a.id==="mug-v1");model.card.querySelector("textarea").value=xi["mug-v1"].note||"";dl()}}catch(err){console.warn("Mug review unavailable",err.message)}
 }catch(err){Eu(String(err.message).includes("403")?"Access key rejected by MSI. Tap Access key and enter the full key from Review-Link.txt.":"Could not retrieve MSI models: "+err.message+". Tap Refresh models to retry.");}
 finally{syncing=false;cn("#retry").disabled=false;}
}
cn("#retry").onclick=syncMC;syncMC();setInterval(syncMC,120000);
}
''' + s[end:]
backup=p.with_name(p.name+'.before-gallery-repair')
if not backup.exists():shutil.copy2(p,backup)
tmp=p.with_name(p.name+'.repair.tmp');tmp.write_text(s,encoding='utf-8')
# Windows may deny replacement if a downloaded HTML file is read-only or held open.
if not p.stat().st_mode & stat.S_IWRITE:
    p.chmod(p.stat().st_mode | stat.S_IWRITE)
for attempt in range(10):
    try:
        tmp.replace(p)
        break
    except PermissionError:
        time.sleep(.5)
else:
    # Some installed directories allow writes to existing files but deny rename/delete.
    # Preserve the original backup and validate the full write.
    with p.open('r+b') as f:
        f.seek(0)
        f.write(tmp.read_bytes())
        f.truncate()
        f.flush()
        os.fsync(f.fileno())
    if p.read_bytes()!=tmp.read_bytes():
        raise RuntimeError('Updated gallery failed integrity check')
    try: tmp.unlink()
    except OSError: pass
print('Gallery repair 2 installed; original HTML backed up')
