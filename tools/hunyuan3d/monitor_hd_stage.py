"""Run one generation/render subprocess with durable local telemetry."""
from pathlib import Path
import datetime
import json
import os
import subprocess
import sys
import threading
import time
import shutil

work = Path(os.environ["HUNYUAN3D_WORK"])
logs = Path(os.environ["HUNYUAN3D_LOGS"])
name, stage, *command = sys.argv[1:]
logs.mkdir(parents=True, exist_ok=True)
refs = json.loads(Path("assets/pub-exterior/hd-reference-hashes.json").read_text(encoding="utf-8"))
started = time.monotonic()
stop = threading.Event()
def utc():
    return datetime.datetime.now(datetime.timezone.utc).isoformat()
def gpu():
    try:
        p = subprocess.run(["nvidia-smi", "--query-gpu=name,utilization.gpu,memory.used,memory.free,memory.total,temperature.gpu", "--format=csv,noheader,nounits"], capture_output=True, text=True, timeout=8, check=True)
        return [{"name": a[0].strip(), "utilization_percent": int(a[1]), "vram_used_mib": int(a[2]), "vram_free_mib": int(a[3]), "vram_total_mib": int(a[4]), "temperature_c": int(a[5])} for a in (row.split(",") for row in p.stdout.splitlines()) if len(a)==6]
    except Exception as e:
        return {"unavailable": str(e)}
def status(state, code=None):
    completed = [k for k in refs if (work/"exterior"/k/(k+".glb")).is_file()]
    previews = [k for k in refs if (work/"individual"/k/"front.png").is_file() and (work/"individual"/k/"three-quarter.png").is_file()]
    row = {"utc":utc(),"model":name,"stage":stage,"state":state,"exit_code":code,"stage_elapsed_seconds":round(time.monotonic()-started),"completed_models":completed,"total_models":len(refs),"batch_percent":round(100*len(completed)/len(refs),1),"previewed_models":previews,"gpu":gpu(),"work":str(work)}
    payload = json.dumps(row)
    with (logs/"telemetry.jsonl").open("a",encoding="utf-8") as f:
        f.write(payload+"\n")
    tmp = logs/"status.tmp"
    tmp.write_text(json.dumps(row,indent=2),encoding="utf-8")
    try:
        tmp.replace(logs/"status.json")
    except OSError:
        pass
    print("PROGRESS "+payload,flush=True)
def heartbeat():
    while not stop.is_set():
        try:
            status("running")
        except Exception as exc:
            print("Telemetry warning: "+str(exc),flush=True)
        stop.wait(15)
if (work/"stop-generation.txt").is_file() and stage=="generate":
    print("Skipping GPU request after previous timeout",flush=True)
    sys.exit(1)
thread = threading.Thread(target=heartbeat,daemon=True)
thread.start()
code = 1
try:
    with (logs/(name+"-"+stage+".log")).open("a",encoding="utf-8") as log:
        proc = subprocess.Popen(command,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,encoding="utf-8",errors="replace",env={**os.environ,"PYTHONUNBUFFERED":"1","PYTHONIOENCODING":"utf-8"})
        for line in proc.stdout:
            log.write(line)
            log.flush()
            print(line,end="",flush=True)
        code = proc.wait()
finally:
    stop.set()
    thread.join(timeout=12)
    status("success" if code==0 else "failed",code)
sys.exit(code)
