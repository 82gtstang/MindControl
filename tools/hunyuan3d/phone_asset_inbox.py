"""Local-only asset inbox. Run on MSI; do not port-forward."""
import os, secrets, hashlib, hmac, pathlib, socket, struct
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlsplit
ROOT = pathlib.Path(r"D:\3D\AssetInbox")
ROOT.mkdir(parents=True, exist_ok=True)
TOKEN = secrets.token_urlsafe(24)
PAGE = """<!doctype html><meta name="viewport" content="width=device-width,initial-scale=1"><title>MindControl asset approval</title><style>body{font:18px system-ui;max-width:600px;margin:24px auto;padding:16px;background:#18202a;color:white}button,input{font:inherit;margin:12px 0;padding:12px}img{max-width:100%;max-height:50vh}</style><h1>MindControl asset approval</h1><input id="f" type="file" accept="image/png"><p><img id="p"></p><button id="a" disabled>Approve &amp; queue</button> <button id="d">Deny</button><p id="s"></p><script>const f=document.querySelector('#f'),p=document.querySelector('#p'),a=document.querySelector('#a'),s=document.querySelector('#s');f.onchange=()=>{a.disabled=!f.files.length;if(f.files.length)p.src=URL.createObjectURL(f.files[0]);};document.querySelector('#d').onclick=()=>{f.value='';p.removeAttribute('src');a.disabled=true;s.textContent='Rejected; nothing sent.'};a.onclick=async()=>{a.disabled=true;try{const r=await fetch(location.pathname,{method:'POST',body:f.files[0],headers:{'Content-Type':'application/octet-stream'}});s.textContent=await r.text();}catch(e){s.textContent='Transfer failed';}finally{a.disabled=false;}};</script>"""
class Handler(BaseHTTPRequestHandler):
    def authorized(self):
        return hmac.compare_digest(urlsplit(self.path).path, '/'+TOKEN)
    def reply(self, status, body, kind='text/plain'):
        data=body.encode()
        self.send_response(status); self.send_header('Content-Type',kind+'; charset=utf-8'); self.send_header('Content-Length',str(len(data))); self.send_header('Cache-Control','no-store'); self.send_header('Referrer-Policy','no-referrer'); self.end_headers(); self.wfile.write(data)
    def do_GET(self):
        if not self.authorized(): return self.reply(404,'Not found')
        self.reply(200,PAGE,'text/html')
    def do_POST(self):
        if not self.authorized(): return self.reply(404,'Not found')
        try: n=int(self.headers.get('Content-Length','0'))
        except ValueError: return self.reply(400,'Invalid length')
        if not 33<=n<=20*1024*1024: return self.reply(413,'PNG must be under 20 MB')
        self.connection.settimeout(30)
        data=self.rfile.read(n)
        if len(data)!=n or data[:8]!=b'\x89PNG\r\n\x1a\n' or data[12:16]!=b'IHDR': return self.reply(400,'Select a PNG image')
        w,h=struct.unpack('>II',data[16:24])
        if not 0<w<=8192 or not 0<h<=8192: return self.reply(400,'Invalid image dimensions')
        name='approved-'+hashlib.sha256(data).hexdigest()[:24]+'.png'
        tmp=ROOT/(name+'.'+secrets.token_hex(8)+'.tmp')
        tmp.write_bytes(data); os.replace(tmp,ROOT/name)
        self.reply(200,'Approved and saved to MSI inbox: '+name)
    def log_message(self,*args): pass
if __name__=='__main__':
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as s:
        s.connect(('192.0.2.1',80)); ip=s.getsockname()[0]
    print('Open on trusted home Wi-Fi: http://'+ip+':8765/'+TOKEN,flush=True)
    print('Keep this window open. Do not expose this port to the internet.',flush=True)
    ThreadingHTTPServer((ip,8765),Handler).serve_forever()
