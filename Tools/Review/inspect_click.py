from pathlib import Path
import os, shutil, stat, sys, time
p=Path(sys.argv[1]);s=p.read_text(encoding='utf-8')
if 'MC-INSPECT-PRIORITY-3' in s:print('Inspect repair already installed');sys.exit(0)
if 'MC-REVIEW-TWO-VIEWS' not in s:raise RuntimeError('Expected installed two-view review gallery')
def replace(a,b):
    global s
    if s.count(a)!=1:raise RuntimeError('Expected one marker '+a[:80])
    s=s.replace(a,b,1)
replace('<h3 id=title></h3><section></section><p>Drag to rotate · Pinch or scroll to zoom</p>',
'''<h3 id=title></h3><p id=inspectStatus role=status aria-live=polite>Loading 3D model…</p><img id=inspectPreview alt="Model thumbnail" hidden><section id=inspectCanvas></section><button id=inspectRetry hidden>Retry 3D model</button><p id=inspectHelp hidden>Drag to rotate · Pinch or scroll to zoom</p>''')
replace('</style>','''dialog[open]{max-height:94dvh;overflow:auto;overscroll-behavior:contain}#inspectStatus{min-height:24px;margin:8px 0}#inspectPreview{object-fit:contain;max-height:50vh}#inspectCanvas canvas{max-height:65dvh;object-fit:contain;touch-action:none}#inspectCanvas{min-width:0}#inspectRetry{margin:8px 0}article>button:first-child img{pointer-events:none}article>button:first-child .inspect-label{display:block;padding:7px;pointer-events:none;font-weight:600} </style>''')
a=s.index('var Un;async function Au(');b=s.index('/* MC-REVIEW-TWO-VIEWS */',a)
s=s[:a]+'''/* MC-INSPECT-PRIORITY-3 */
var Un;let mcLoadedId=null,mcThumbController=null,mcInspectController=null,mcSelected=null;
function mcAbort(signal){if(signal?.aborted)throw new DOMException("Cancelled","AbortError")}
function mcDispose(model){if(!model)return;model.traverse(r=>{r.geometry?.dispose();for(const m of [r.material].flat())if(m){for(const a of Object.values(m))a?.isTexture&&a.dispose();m.dispose()}r.isInstancedMesh&&r.dispose()})}
async function Au(i,e,signal,progress){
 mcAbort(signal);
 if(mcLoadedId!==i.id||!Un){
  let model;
  if(i.id==="mug-v1")model=bu();
  else{
   progress?.("Downloading model from MSI…");
   const response=i.file||await fetch("/model/"+encodeURIComponent(i.id),{cache:"no-store",headers:{"X-Review":w0},signal});
   if(!i.file&&!response.ok)throw Error("HTTP "+response.status);
   const buffer=await response.arrayBuffer();mcAbort(signal);
   progress?.("Opening 3D model and textures…");
   const manager=new Bs;manager.setURLModifier(url=>{if(!/^(blob:|data:)/.test(url))throw Error("Embedded GLB required");return url});
   model=(await new lo(manager).parseAsync(buffer,"")).scene;
  }
  if(signal?.aborted){mcDispose(model);mcAbort(signal)}
  const bounds=new Ut().setFromObject(model),size=bounds.getSize(new E),extent=Math.max(...size.toArray());
  if(!Number.isFinite(extent)||extent<=0){mcDispose(model);throw Error("Invalid model bounds")}
  if(Un){cs.remove(Un);mcDispose(Un)}
  const group=new Dt;model.position.sub(bounds.getCenter(new E));group.add(model);group.scale.setScalar(3/extent);
  Un=group;mcLoadedId=i.id;cs.add(group);
 }
 mcAbort(signal);ls.setSize(e?Math.max(360,Math.min(850,Math.round(window.innerWidth*1.3))):420,e?Math.max(360,Math.min(850,Math.round(window.innerWidth*1.3))):420,false);
 pl.position.set(1.75,1.65,6.2);ul.target.set(0,0,0);ul.update();Ru();
}
function mcStatus(text){cn("#inspectStatus").textContent=text}
function mcArmVisible(){if(mcObserver)for(const t of document.querySelectorAll("article>button:first-child"))if(t.mcLoad&&!t.querySelector("img"))mcObserver.observe(t)}
async function mcInspect(i,button){
 mcThumbController?.abort();mcInspectController?.abort();
 const controller=new AbortController();mcInspectController=controller;mcSelected={i,button};
 cn("#title").textContent=i.name;fl.hidden=true;cn("#inspectHelp").hidden=true;cn("#inspectRetry").hidden=true;
 const thumb=button.querySelector("img"),preview=cn("#inspectPreview");preview.hidden=!thumb;if(thumb)preview.src=thumb.src;
 mcStatus("Loading 3D model…");
 if(!ll.open){try{ll.showModal()}catch{ll.setAttribute("open","")}}
 const timer=setTimeout(()=>{controller.abort("timeout");if(mcInspectController===controller&&ll.open){mcStatus("Loading timed out. Tap Retry 3D model.");cn("#inspectRetry").hidden=false}},90000);
 try{
  await Au(i,true,controller.signal,msg=>{if(mcInspectController===controller)mcStatus(msg)});
  if(mcInspectController!==controller||!ll.open||controller.signal.aborted)return;
  preview.hidden=true;fl.hidden=false;cn("#inspectHelp").hidden=false;mcStatus("3D model ready. Drag to rotate.");Ru();
 }catch(err){
  if(mcInspectController!==controller||!ll.open)return;
  if(controller.signal.aborted&&controller.signal.reason!=="timeout")return;
  mcStatus(controller.signal.reason==="timeout"?"Loading timed out. Tap Retry 3D model.":"Unable to open 3D model: "+err.message+". Tap Retry 3D model.");
  cn("#inspectRetry").hidden=false;
 }finally{clearTimeout(timer)}
}
''' + s[b:]
a=s.index('let scheduled=false;\nt.mcLoad=');b=s.index('cn("#save").onclick=',a)
s=s[:a]+'''let scheduled=false;
t.mcLoad=()=>{if(scheduled||t.querySelector("img"))return;scheduled=true;
 Tu=Tu.then(async()=>{
  if(ll.open||!t.isConnected||t.closest("article")?.hidden){scheduled=false;return}
  const rect=t.getBoundingClientRect();
  if(rect.bottom< -180||rect.top>window.innerHeight+180){scheduled=false;if(mcObserver)mcObserver.observe(t);return}
  const controller=new AbortController();mcThumbController=controller;
  let timer=setTimeout(()=>controller.abort("timeout"),35000);
  try{
   t.textContent="Loading preview…";await Au(i,false,controller.signal);
   if(controller.signal.aborted||ll.open)return;
   const f=cl("img");f.src=fl.toDataURL("image/jpeg",.85);f.alt="Inspect "+i.name;
   const label=cl("span");label.className="inspect-label";label.textContent="Open 3D model";t.replaceChildren(f,label);
  }catch(err){t.textContent="Tap to open 3D model"}
  finally{clearTimeout(timer);if(mcThumbController===controller)mcThumbController=null;scheduled=false}
 });
};
if(mcObserver)mcObserver.observe(t);else if(i.id==="mug-v1")t.mcLoad();
t.onclick=()=>mcInspect(i,t);
}
function mcClose(){mcInspectController?.abort();mcInspectController=null;mcSelected=null;fl.hidden=true;if(ll.open){try{ll.close()}catch{ll.removeAttribute("open")}}mcArmVisible()}
cn("#close").onclick=mcClose;
ll.addEventListener("close",()=>{if(ll.open)return;mcInspectController?.abort();mcInspectController=null;mcSelected=null;mcArmVisible()});
cn("#inspectRetry").onclick=()=>{if(mcSelected)mcInspect(mcSelected.i,mcSelected.button)};
fl.addEventListener("webglcontextlost",event=>{event.preventDefault();if(ll.open){mcStatus("3D graphics memory was interrupted. Try opening the model again.");cn("#inspectRetry").hidden=false}});
''' + s[b:]
backup=p.with_name(p.name+'.before-inspect-priority-3')
if not backup.exists():shutil.copy2(p,backup)
tmp=p.with_name(p.name+'.inspect.tmp');tmp.write_text(s,encoding='utf8')
if not p.stat().st_mode&stat.S_IWRITE:p.chmod(p.stat().st_mode|stat.S_IWRITE)
for _ in range(10):
    try:tmp.replace(p);break
    except PermissionError:time.sleep(.4)
else:
    with p.open('r+b') as f:
        f.write(tmp.read_bytes());f.truncate();f.flush();os.fsync(f.fileno())
    if p.read_bytes()!=tmp.read_bytes():raise RuntimeError('Updated page integrity failure')
    try:tmp.unlink()
    except OSError:pass
print('Model inspection priority repair installed; saved feedback untouched')
