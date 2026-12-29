"""Prueba cómo la ventana usa WebKit: cuándo entra, qué le manda y qué pasa si está apagado, falta o se cae.

    python3 -I herramientas/probar_union.py      # pide Xvfb, xdotool e ImageMagick; no pide WebKit

En lugar de bin/tutufind-webkit corre un doble, que pinta verde y anota lo que le llega.
"""

import http.server
import os
import shutil
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOUBLE = r'''#!/usr/bin/env python3
import mmap, os, sys
log = open(os.environ["DOBLE"], "a")
fd = os.memfd_create("doble"); os.ftruncate(fd, 512 << 20); m = mmap.mmap(fd, 512 << 20)
def di(q, s): b = s.encode(); os.write(1, f"{q} {len(b)}\n".encode() + b)
di("m", f"/proc/{os.getpid()}/fd/{fd}")
f = sys.stdin.buffer
while c := f.readline():
    q, n = c[:1].decode(), int(c[1:]); s = f.read(n).decode()
    if q != "l": print(q, s, file=log, flush=True)
    if q == "v" and " -1 " not in s:
        k, num, w, h, e = s.split(); at = int(k) << 28; w, h = int(int(w) * float(e)), int(int(h) * float(e))
        m[at:at + w * h * 4] = b"\x00\xff\x00\xff" * (w * h); di("c", f"{k} {num} {w} {h} 0 0 {w} {h}")
    if q == "a": n, u = s.split(" ", 1); di("u", f"{n} 0 0 1\n{u}\n"); di("u", f"{n} 0 0 0\n{u}\nDe WebKit")
    if s.startswith("0 1 111 "): di("o", "0 50 60 200 30 1\nsUno\nsDos\nnTres")
    if s.startswith("0 1 102 "): di("s", "0 1")
    if s.startswith("0 1 109 "): sys.exit(1)
'''
PAGES = {"/": "<title>Simple</title><h1>Hola</h1>", "/hueca": "<title>Hueca</title><div id=app></div><script>new WebGLRenderingContext()</script>"}
ARRIBA = "pestanas.lugar = Arriba\n"
asked, results = [], []


class Site(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        asked.append(self.path)
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.end_headers()
        self.wfile.write(PAGES.get(self.path, "<p>nada").encode())

    def log_message(self, *_):
        pass


server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Site)
threading.Thread(target=server.serve_forever, daemon=True).start()
site = f"http://127.0.0.1:{server.server_port}"
temp = tempfile.TemporaryDirectory()
base = Path(temp.name)
(base / "bin").mkdir()
for name in ("texto", "tutufind-ventana", "tutufind-guiones"):
    shutil.copy(ROOT / "bin" / name, base / "bin" / name)
    (base / "bin" / name).chmod(0o755)
(base / "recursos").symlink_to(ROOT / "recursos")
helper, log, config = base / "bin/tutufind-webkit", base / "anotado", base / ".config/tutufind/tutufind.conf"
env = {"PATH": os.environ["PATH"], "HOME": temp.name, "DISPLAY": ":78", "SDL_VIDEODRIVER": "x11", "LC_ALL": "C.UTF-8", "no_proxy": "*", "DOBLE": str(log)}
screen = subprocess.Popen(["Xvfb", ":78", "-screen", "0", "1440x900x24"], stderr=subprocess.DEVNULL)
time.sleep(1)


def run(*command):
    return subprocess.run(command, env=env, capture_output=True, text=True).stdout.strip()


def put(text):
    helper.write_text(text)
    helper.chmod(0o755)


def start(*arguments):
    log.write_text("")
    program = subprocess.Popen([base / "bin/tutufind-ventana", *arguments], env=env, stderr=subprocess.PIPE, text=True)
    for _ in range(50):
        time.sleep(0.2)
        if found := run("xdotool", "search", "--onlyvisible", "--pid", str(program.pid)):
            break
    run("xdotool", "windowfocus", found.split()[-1])
    run("xdotool", "windowmove", found.split()[-1], "0", "0")
    time.sleep(1.2)
    return program, found.split()[-1]


def do(*command):
    run("xdotool", *command)
    time.sleep(0.6)


def go(address):
    do("key", "ctrl+l")
    do("type", address)
    do("key", "Return")
    time.sleep(1)


def stop():
    do("key", "ctrl+q")
    program.wait(5)


def title():
    return run("xdotool", "getwindowname", window)


def green(x=700, y=600):
    return run("import", "-window", "root", "-depth", "8", "-crop", f"1x1+{x}+{y}", "-format", "%[hex:u.p{0,0}]", "info:")[:6] == "00FF00"


def check(what, good):
    results.append(bool(good))
    print("ok   " if good else "FALLA", what, flush=True)


try:
    put(DOUBLE)
    program, window = start(site + "/")
    config.write_text(config.read_text() + ARRIBA)
    time.sleep(1.2)
    check("una página simple la abre el núcleo, y WebKit ni arranca", title() == "Simple · TutuFind" and not log.read_text() and not green())
    do("key", "ctrl+e")
    time.sleep(1)
    check("Ctrl+E la pasa a WebKit", green() and title() == "De WebKit · TutuFind" and f"a 0 {site}/\n" in log.read_text())
    do("key", "ctrl+e")
    check("y otra vez al núcleo", title() == "Simple · TutuFind" and not green() and "v 0 -1" in log.read_text())
    go(site + "/hueca")
    time.sleep(1.5)
    check("una página que al núcleo le queda vacía pasa sola", green() and f"a 0 {site}/hueca\n" in log.read_text())
    go("https://m.youtube.com/watch?v=1")
    check("un sitio de la lista va directo a WebKit", "a 0 https://m.youtube.com/watch?v=1\n" in log.read_text() and green())
    go(site + "/")
    check("y al salir de él vuelve el núcleo", title() == "Simple · TutuFind")
    do("key", "alt+Left")
    check("atrás vuelve a WebKit", green())
    log.write_text("")
    do("mousemove", "700", "500", "click", "1")
    do("type", "ñá@")
    text = log.read_text()
    check("la página recibe el mouse y las letras con acento", "m 0 b 700 396 1" in text and all(f"k 0 1 {ord(c)} " in text for c in "ñá@"))
    do("key", "ctrl+t")
    check("Ctrl+T sigue siendo de TutuFind", title() == "Nueva pestaña · TutuFind" and not green())
    do("key", "ctrl+w")
    do("key", "o")
    check("una lista de opciones se dibuja encima", not green(100, 200))
    do("mousemove", "100", "215", "click", "1")
    check("y se elige con el mouse", "o 0\n" in log.read_text() and green(100, 200))
    do("mousemove", "700", "500")
    do("key", "f")
    check("la pantalla completa ocupa todo", green(700, 20) and "s 0 1\n" in log.read_text())
    do("key", "ctrl+t")
    do("key", "ctrl+w")
    do("key", "m")
    check("si WebKit se cae, la ventana sigue y lo dice", program.poll() is None and not green())
    do("key", "F5")
    time.sleep(1)
    check("y al reintentar vuelve", green())
    config.write_text(config.read_text().replace("webkit = Sí", "webkit = No"))
    time.sleep(1.2)
    check("al apagarlo en el archivo se cierra enseguida", not green() and not run("pgrep", "-f", str(helper)))
    log.write_text("")
    go("https://youtube.com/")
    go(site + "/hueca")
    do("key", "ctrl+e")
    check("apagado, no se usa para nada", not log.read_text() and not run("pgrep", "-f", str(helper)))
    stop()

    config.write_text(config.read_text().replace("webkit = No", "webkit = Sí").replace("webkit.sitios = youtube.com", "webkit.sitios = 127.0.0.1"))
    program, window = start(site + "/")
    check("la lista de sitios se cambia en el archivo", green())
    stop()
    config.write_text(config.read_text().replace("pagina.javascript = Sí", "pagina.javascript = No"))
    program, window = start(site + "/")
    check("con el JavaScript apagado no entra solo", not green() and not log.read_text())
    stop()
    config.write_text(config.read_text().replace("pagina.javascript = No", "pagina.javascript = Sí"))

    put("#!/bin/sh\nexit 127\n")
    program, window = start(site + "/")
    time.sleep(1)
    check("si WebKit no está instalado, abre el núcleo", title() == "Simple · TutuFind")
    run("import", "-window", "root", str(base / "falta.png"))
    stop()
finally:
    screen.kill()
sys.exit(0 if all(results) else 1)
