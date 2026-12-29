"""Prueba bin/tutufind-webkit solo, hablándole como la ventana, contra un servidor local.

    python3 -I herramientas/probar_webkit.py     # pide wpewebkit y ffmpeg; tarda un minuto

Los casos de la red de la casa piden que publico.test sea 127.0.0.1 en /etc/hosts; si no, se saltean.
"""

import base64
import hashlib
import http.server
import mmap
import os
import select
import signal
import socket
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

PROGRAM = os.environ.get("WEBKIT") or str(Path(__file__).resolve().parent.parent / "bin/tutufind-webkit")
temp = tempfile.TemporaryDirectory()
home = Path(temp.name) / "casa"
home.mkdir()


def video(name, *codecs):
    out = Path(temp.name) / name
    subprocess.run(["ffmpeg", "-loglevel", "error", "-f", "lavfi", "-i", "color=c=0x00c000:s=320x180:r=30:d=6", "-f", "lavfi", "-i", "sine=440:d=6",
                    "-pix_fmt", "yuv420p", *codecs, "-shortest", str(out)], check=True)
    return out.read_bytes()


FILES = {"/v.mp4": ("video/mp4", video("v.mp4", "-c:v", "libx264", "-c:a", "aac", "-movflags", "+frag_keyframe+empty_moov+default_base_moof")),
         "/v.webm": ("video/webm", video("v.webm", "-c:v", "libvpx-vp9", "-deadline", "realtime", "-c:a", "libopus"))}
CSS = "<!doctype html><meta charset=utf-8><style>*{margin:0;font:20px sans-serif}</style>"
PAGES = {
    "/": CSS + "<title>Uno</title><body style='background:#123456'><a href=/dos style='display:block;height:50px;background:#fff'>dos</a>",
    "/dos": CSS + "<title>Dos</title><h1>Dos</h1><div style='height:5000px'></div><script>onscroll=()=>document.title='bajó '+(scrollY>0)</script>",
    "/escribir": CSS + "<title>Escribir</title><input id=i style='width:400px;height:40px' oninput='document.title=i.value'><textarea id=j style='display:block;width:400px;height:40px'></textarea>"
                 "<script>i.onkeydown=e=>console.log(e.code);onkeydown=e=>{if(e.key=='F2')document.title=codes.join()};var codes=[];addEventListener('keydown',e=>codes.push(e.code+':'+e.key))</script>",
    "/lista": CSS + "<title>Lista</title><select style='width:200px;height:40px' onchange='document.title=value'><option>uno<option>dos<option disabled>tres<option>cuatro</select>",
    "/nueva": CSS + "<title>Nueva</title><a href=/dos target=_blank style='display:block;height:50px'>x</a><script>window.open('/sola')</script>",
    "/bajar": CSS + "<title>Bajar</title><a href=/archivo.zip style='display:block;height:50px'>x</a>",
    "/buscar": CSS + "<title>Buscar</title><a href=/dos style='display:block;height:50px'>hola</a><p>Hola, hola<script>document.title+=' '+innerWidth</script>",
    "/anuncios": CSS + "<title>Anuncios</title><script>var n=0;function ya(r){document.title=r}var s=document.createElement('script');s.src='http://ads.anuncio.test:1/x.js';"
                 "s.onerror=()=>ya('cortado');document.head.append(s)</script>",
    "/permisos": CSS + "<title>Permisos</title><script>navigator.geolocation.getCurrentPosition(()=>document.title='sí',()=>document.title='no')</script>",
    "/camara": CSS + "<title>Camara</title><script>navigator.mediaDevices?navigator.mediaDevices.getUserMedia({video:true}).then(()=>document.title='sí',()=>document.title='no'):document.title='no'</script>",
    "/archivos": CSS + "<title>Archivos</title><iframe src=file:///etc/passwd></iframe><a href=file:///etc/passwd style='display:block;height:50px'>x</a>"
                 "<script>fetch('file:///etc/passwd').then(()=>document.title='leyó',()=>document.title='no pudo')</script>",
    "/galleta": CSS + "<title>Galleta</title><script>localStorage.a=1</script>",
    "/noche": CSS + "<title>x</title><script>document.title=matchMedia('(prefers-color-scheme: dark)').matches?'noche':'día'</script><img src=/foto.png>",
    "/completa": CSS + "<title>Completa</title><div id=d style='height:100px' onclick='d.requestFullscreen()'>x</div><script>document.onfullscreenchange=()=>document.title='completa '+!!document.fullscreenElement</script>",
    "/videos": CSS + "<title>Videos</title><video src=/v.mp4 width=320 height=180 muted autoplay id=a></video><video src=/v.webm width=320 height=180 muted autoplay id=b></video>"
               "<script>setInterval(()=>{if(a.currentTime>1&&b.currentTime>1)document.title='andan'},100)</script>",
    "/mse": CSS + "<title>Mse</title><video id=a width=320 height=180 muted></video><script>var m=new MediaSource;a.src=URL.createObjectURL(m);m.onsourceopen=async()=>{"
            "var s=m.addSourceBuffer('video/mp4; codecs=\"avc1.64000d,mp4a.40.2\"');s.appendBuffer(await(await fetch('/v.mp4')).arrayBuffer());s.onupdateend=()=>{a.play();setInterval(()=>{if(a.currentTime>1)document.title='anda'},100)}}</script>",
    "/dialogos": CSS + "<title>Dialogos</title><script>alert('hola');document.title=confirm('¿seguro?')+' '+prompt('¿nombre?')</script>",
    "/subir": CSS + "<title>Subir</title><input type=file style='width:300px;height:50px' onchange='document.title=files.length'>",
    "/casa": CSS + "<title>Casa</title><script>var r={},p='http://127.0.0.1:'+location.port;function ya(k,v){r[k]=v;if(Object.keys(r).length==4)document.title=JSON.stringify(r)}"
             "var i=new Image;i.onload=()=>ya('foto',1);i.onerror=()=>ya('foto',0);i.src=p+'/foto.png';"
             "fetch(p+'/dato',{mode:'no-cors'}).then(()=>ya('dato',1),()=>ya('dato',0));"
             "var w=new WebSocket(p.replace('http','ws')+'/ws');w.onopen=()=>ya('ws',1);w.onerror=()=>ya('ws',0);"
             "var f=document.createElement('iframe');f.src=p+'/marco';document.documentElement.append(f);setTimeout(()=>ya('marco',0),1500)</script>",
    "/glotona": CSS + "<title>Glotona</title><script>setTimeout(()=>{var a=[];for(;;)a.push(new Uint8Array(1<<24).fill(7))},500)</script>",
    "/irse": CSS + "<title>Irse</title><script>location.href='http://127.0.0.1:'+location.port+'/robada'</script>",
}
asked, cookies, results = [], [], []
PNG = base64.b64decode("iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mP8z8BQDwAEhQGAhKmMIQAAAABJRU5ErkJggg==")


class Site(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        asked.append(self.path)
        cookies.append((self.path, self.headers.get("Cookie")))
        if self.path == "/ws":
            key = base64.b64encode(hashlib.sha1((self.headers["Sec-WebSocket-Key"] + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest()).decode()
            self.wfile.write(f"HTTP/1.1 101 x\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: {key}\r\n\r\n".encode())
            time.sleep(1)
            return
        kind, body = FILES.get(self.path) or ("text/html; charset=utf-8", PAGES.get(self.path, "<p>nada").encode())
        if self.path == "/foto.png":
            kind, body = "image/png", PNG
        if self.path == "/archivo.zip":
            kind, body = "application/zip", b"PK"
        first, code = 0, 200
        if (want := self.headers.get("Range", "")).startswith("bytes="):
            a, _, b = want[6:].partition("-")
            first, last, code = int(a), int(b or len(body) - 1), 206
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Accept-Ranges", "bytes")
        if code == 206:
            self.send_header("Content-Range", f"bytes {first}-{last}/{len(body)}")
            body = body[first:last + 1]
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Set-Cookie", "sesion=abc; Max-Age=9999")
        self.end_headers()
        try:
            self.wfile.write(body)
        except ConnectionError:
            pass

    def log_message(self, *_):
        pass


server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Site)
threading.Thread(target=server.serve_forever, daemon=True).start()
site = f"http://127.0.0.1:{server.server_port}"


class Motor:
    def __init__(self, *arguments, **more):
        env = {**os.environ, "HOME": str(home), "no_proxy": "*", "LC_ALL": "C.UTF-8", **more}
        for name in ("XDG_CACHE_HOME", "XDG_DATA_HOME", "XDG_CONFIG_HOME"):
            env.pop(name, None)
        self.p = subprocess.Popen([PROGRAM, *arguments], env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=open(temp.name + "/errores", "ab"))
        self.b, self.heard, self.title, self.url, self.sizes, self.frames, self.at = b"", [], {}, {}, {}, 0, 0
        path = self.wait(lambda: next((s for q, s in self.heard if q == "m"), None), 20)
        self.m = mmap.mmap(os.open(path, os.O_RDONLY), 512 << 20, prot=mmap.PROT_READ)
        self.say("c", "110")

    def say(self, what, s):
        s = str(s).encode()
        self.p.stdin.write(f"{what} {len(s)}\n".encode() + s)
        self.p.stdin.flush()

    def listen(self, seconds):
        end = time.time() + seconds
        while (left := end - time.time()) > 0 and select.select([self.p.stdout], [], [], left)[0]:
            data = os.read(self.p.stdout.fileno(), 65536)
            if not data:
                return
            self.b += data
            while b"\n" in self.b[:32]:
                head, rest = self.b.split(b"\n", 1)
                size = int(head[1:])
                if len(rest) < size:
                    break
                what, s, self.b = head[:1].decode(), rest[:size].decode(), rest[size:]
                if what == "c":
                    slot = int(s.split()[0])
                    self.sizes[slot], self.frames = tuple(map(int, s.split()[2:4])), self.frames + 1
                    self.say("l", slot)
                elif what == "u":
                    first, url, title = s.split("\n")
                    n = int(first.split()[0])
                    self.url[n], self.title[n] = url, title
                    self.nav = tuple(map(int, first.split()[1:]))
                else:
                    self.heard.append((what, s))
            return

    @property
    def size(self):
        return self.sizes.get(0)

    def wait(self, ready, seconds=8):
        end = time.time() + seconds
        while not (value := ready()) and time.time() < end and self.p.poll() is None:
            self.listen(0.1)
        return value

    def open(self, path, n=0, where=None):
        self.heard.clear()
        self.title.pop(n, None)
        self.say("v", f"0 {n} 800 600 1")
        self.say("f", f"{n} 1")
        self.at = n
        self.say("a", f"{n} {(where or site) + path}")
        self.wait(lambda: self.title.get(n) and not self.nav[2])
        self.listen(0.3)
        self.wait(lambda: False, 0.4)

    def titled(self, wanted, seconds=8, n=0):
        return bool(self.wait(lambda: self.title.get(n) == wanted, seconds))

    def got(self, what, piece="", seconds=5):
        return self.wait(lambda: next((s or "." for q, s in self.heard if q == what and piece in s), None), seconds)

    def click(self, x, y, button=1):
        self.say("m", f"{self.at} m {x} {y} 0 0 0 0")
        self.say("m", f"{self.at} b {x} {y} {button} 16 0 0")
        self.say("m", f"{self.at} s {x} {y} {button} 16 0 0")

    def key(self, symbol, code=0, mods=0):
        self.say("k", f"{self.at} 1 {symbol} {code} {mods}")
        self.say("k", f"{self.at} 0 {symbol} {code} {mods}")

    def color(self, x, y, slot=0):
        at = slot * (256 << 20) + (y * self.sizes[slot][0] + x) * 4
        return self.m[at:at + 3][::-1].hex()


def check(what, good):
    results.append(bool(good))
    print("ok   " if good else "FALLA", what, flush=True)


X = 1 << 31
w = Motor()
w.open("/")
check("muestra una página", w.title.get(0) == "Uno" and w.size == (800, 600) and w.wait(lambda: w.color(400, 300) == "123456"))
w.click(100, 20)
check("sigue un enlace", w.titled("Dos") and w.got("g") is not None)
w.say("m", "0 r 100 300 0 0 0 -3")
check("la rueda baja la página, con su JavaScript", w.titled("bajó true"))
w.say("z", "0 -1")
check("vuelve atrás", w.titled("Uno"))
w.say("v", "0 0 800 600 2")
check("en una pantalla de doble escala, el doble de puntos", w.wait(lambda: w.size == (1600, 1200) and w.color(800, 600) == "123456"))

w.open("/escribir")
w.click(50, 20)
w.wait(lambda: False, 0.3)
for c in "año, á€@":
    w.key(ord(c))
check("se escribe, con acentos", w.titled("año, á€@"))
w.key(X | 0xFF08, 22)
check("borra", w.titled("año, á€"))
w.key(ord("a"), 38, 1)
w.key(ord("x"), 53, 1)
check("Ctrl+A y Ctrl+X llegan al portapapeles", w.got("t") == "año, á€")
w.say("p", "pegado")
w.key(ord("v"), 55, 1)
check("Ctrl+V pega lo que mandó la ventana", w.titled("pegado"))
w.key(ord("q"), 24)
w.key(X | 0xFFBF, 68)
check("la página sabe qué tecla es", w.wait(lambda: "KeyQ:q" in w.title.get(0, "")))

w.open("/lista")
w.click(50, 20)
menu = w.got("o")
check("una lista de opciones se abre en la ventana", menu and menu.startswith("0 ") and menu.split("\n")[1:] == ["suno", "sdos", "ntres", "scuatro"])
w.say("o", 3)
check("y se elige", w.titled("cuatro"))

w.open("/nueva")
check("una ventana que nadie pidió no se abre", not w.got("n", seconds=0.5))
w.click(50, 20)
check("un enlace a otra ventana va a otra pestaña", w.got("n") == site + "/dos")
w.open("/bajar")
w.click(50, 20)
ask = w.got("d")
check("antes de bajar un archivo, pregunta", ask and ask.split("\n")[1:] == ["archivo.zip", site + "/archivo.zip"] and ask.split()[1] == "2")
saved = Path(temp.name) / "guardado.zip"
w.say("d", ask.split()[0] + " " + str(saved))
check("y lo guarda donde le dicen", w.wait(lambda: any(q == "p" and s.split()[2] == "1" for q, s in w.heard)) and saved.read_bytes() == b"PK")
w.open("/bajar")
w.click(50, 20)
ask = w.got("d")
w.say("d", ask.split()[0] + " ")
check("si le dicen que no, no baja nada", w.wait(lambda: any(q == "p" and s.split()[2] == "2" for q, s in w.heard)))
w.open("/buscar")
w.say("b", "0 0 hola")
check("busca en la página y cuenta", w.got("b") == "0 3")
w.say("b", "0 0 nadie")
check("y dice si no hay nada", w.got("b", "0 0") == "0 0")
w.say("b", "0 0 ")
w.say("e", "0 2")
w.open("/buscar")
check("agranda la página", w.titled("Buscar 400"))
w.say("e", "0 1")
w.click(20, 10, 3)
menu = w.got("M")
check("el botón derecho dice qué enlace hay debajo", menu and menu.split("\n")[1] == site + "/dos")
w.open("/subir")
w.click(50, 20)
check("no sube archivos, y avisa", w.got("a", "sube"))
w.open("/permisos")
check("no da la ubicación", w.titled("no") and w.got("a", "ubicación"))
w.open("/camara")
check("no da la cámara", w.titled("no"))
w.open("/archivos")
w.click(50, 160)
check("no llega a archivos de la PC", w.titled("no pudo") and w.url[0] == site + "/archivos")
w.open("/dialogos")
check("alert avisa, y a lo demás contesta que no", w.titled("false null") and w.got("a", "hola"))
w.open("/completa")
w.click(50, 50)
if w.got("s") == "0 1":
    w.say("s", "0 1")
check("un video puede pedir la pantalla completa", w.titled("completa true"))
w.key(X | 0xFF1B, 9)
if w.wait(lambda: ("s", "0 0") in w.heard):
    w.say("s", "0 0")
check("y Esc la deja", w.titled("completa false"))

w.open("/videos")
check("video H.264 con AAC y VP9 con Opus", w.titled("andan", 15) and w.wait(lambda: w.color(100, 90)[0] == "0" and w.color(100, 90)[2] in "bc"))
before = w.frames
w.wait(lambda: False, 1)
print("     cuadros por segundo, con dos videos de 30:", w.frames - before)
w.open("/mse")
check("video por partes, como el de YouTube", w.titled("anda", 15))

w.open("/noche")
check("sigue el modo Noche", w.title[0] == "día" and "/foto.png" in asked)
asked.clear()
w.say("c", "101")
w.open("/noche?2")
PAGES["/noche2"] = PAGES["/noche"].replace("/foto.png", "/foto2.png")
w.open("/noche2")
check("y no pide imágenes si están apagadas", w.titled("noche") and "/foto2.png" not in asked)
w.say("c", "010")
w.open("/dialogos")
check("sin JavaScript, nada corre", w.title[0] == "Dialogos" and not w.got("a", seconds=0.5))
w.say("c", "110")

w.open("/galleta")
w.open("/dos", 1)
check("las cookies valen para todas las pestañas", cookies[-1] == ("/dos", "sesion=abc") or ("/dos", "sesion=abc") in cookies)
w.say("v", "0 0 800 600 1")
w.open("/", 0)
check("dos pestañas, cada una con lo suyo", w.wait(lambda: w.color(400, 300) == "123456") and w.title[1] == "Dos")

w.say("v", "0 0 400 600 1")
w.say("v", "1 1 400 600 1")
check("dos páginas a la vez, una al lado de la otra", w.wait(lambda: w.sizes.get(0) == w.sizes.get(1) == (400, 600) and w.color(200, 300) == "123456" and w.color(200, 300, 1) == "ffffff"))
w.at = 1
w.say("m", "1 r 100 300 0 0 0 -3")
check("y cada una recibe su mouse", w.titled("bajó true", n=1) and w.title[0] == "Uno")
w.say("v", "1 -1 0 0 1")
w.say("v", "0 1 800 600 1")
check("una puede pasar de un lado al otro", w.wait(lambda: w.size == (800, 600) and w.color(400, 300) == "ffffff"))

try:
    publico = socket.gethostbyname("publico.test") == "127.0.0.1"
except OSError:
    publico = False
if publico:
    fuera = f"http://publico.test:{server.server_port}"
    asked.clear()
    w.open("/casa", 0, fuera)
    check("una página de internet no llega a la red de la casa", w.titled('{"foto":0,"dato":0,"ws":0,"marco":0}') and not {"/foto.png", "/dato", "/ws", "/marco"} & set(asked))
    w.open("/irse", 0, fuera)
    w.wait(lambda: False, 1)
    check("ni te lleva ahí sola", "/robada" not in asked)
    asked.clear()
    w.open("/casa")
    w.wait(lambda: {"/foto.png", "/dato", "/ws", "/marco"} <= set(asked), 3)
    check("una de la casa, sí", {"/foto.png", "/dato", "/ws", "/marco"} <= set(asked))
else:
    print("     sin publico.test: la red de la casa queda sin probar")

w.say("a", "0 http://no-existe.invalid/")
check("un sitio que no existe da error", w.got("e", "no-existe"))


def children(pid):
    found = []
    for task in Path("/proc").glob("[0-9]*/stat"):
        try:
            text = task.read_text()
        except OSError:
            continue
        if int(text.rsplit(")", 1)[1].split()[1]) == pid:
            child = int(task.parent.name)
            found += [child, *children(child)]
    return found


w.open("/")
kids = children(w.p.pid)
web = [k for k in kids if "WebProcess" in Path(f"/proc/{k}/cmdline").read_text().split("\0")[0]]
closed = web and all(os.readlink(f"/proc/{k}/ns/mnt") != os.readlink("/proc/self/ns/mnt") for k in web)
check("las páginas corren encerradas por WebKit (bubblewrap)", closed)
for k in web:
    os.kill(k, signal.SIGKILL)
check("si se cae una página, avisa y sigue", w.wait(lambda: any(q == "e" and s[0] == "0" and "se cerró" in s for q, s in w.heard)))
w.open("/dos")
check("y se puede volver a abrir", w.titled("Dos"))
w.open("/glotona")
check("una página que se come la memoria se corta", w.got("e", "memoria", 40))
w.p.stdin.close()
w.p.wait(10)
time.sleep(1)
check("al cerrar la ventana no queda nada corriendo", not [k for k in kids if Path(f"/proc/{k}").exists() and "State:\tZ" not in Path(f"/proc/{k}/status").read_text()])
left = [str(f.relative_to(home)) for f in home.rglob("*") if f.is_file()]
data = b"".join((home / f).read_bytes() for f in left)
check("no deja cookies ni páginas en el disco", b"sesion" not in data and site.encode() not in data and not any("cookie" in f.lower() for f in left))
print("     archivos que quedaron:", left[:8])

data_dir, cache_dir = Path(temp.name) / "datos", Path(temp.name) / "cache"
for turn in range(2):
    w = Motor("--recordar", str(data_dir), str(cache_dir), "--memoria", "512")
    cookies.clear()
    w.open("/galleta")
    time.sleep(1)
    w.p.stdin.close()
    w.p.wait(10)
check("con --recordar, la sesión sigue después de cerrar", cookies and cookies[0] == ("/galleta", "sesion=abc"))
sys.exit(0 if all(results) else 1)
