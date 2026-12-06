import hashlib,json,sys,time,zipfile
from pathlib import Path
work=Path(sys.argv[1])
source=Path(r"D:\3D\GildedCrown-HD-References.zip")
expected=json.loads(Path("assets/pub-exterior/hd-reference-hashes.json").read_text())
dest=work/"references";dest.mkdir(parents=True,exist_ok=True)
deadline=time.monotonic()+1800
last=""
while time.monotonic()<deadline:
    try:
        with zipfile.ZipFile(source) as z:
            verified={}
            for name,sha in expected.items():
                item=name+".png"
                if z.getinfo(item).file_size>12_000_000:raise ValueError("Unexpected image size")
                data=z.read(item)
                if hashlib.sha256(data).hexdigest()!=sha:raise ValueError("Checksum mismatch: "+item)
                verified[item]=data
            for item,data in verified.items():(dest/item).write_bytes(data)
            print("VERIFIED ALL 8 FULL-RESOLUTION REFERENCES",flush=True)
            sys.exit(0)
    except (OSError,zipfile.BadZipFile,KeyError,ValueError) as exc:
        msg=str(exc)
        if msg!=last:print("Awaiting exact HD ZIP at",source,"—",msg,flush=True);last=msg
        time.sleep(10)
raise SystemExit("HD reference ZIP missing or invalid. Copy it to "+str(source)+" and rerun.")
