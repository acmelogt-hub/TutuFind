"""Prueba los procesos aparte de la ventana, la descarga y las imágenes: python3 -I herramientas/probar_aparte.py

Necesita ImageMagick (convert). Las direcciones de adentro se prueban contra un servidor en esta misma PC.
"""

import http.server
import os
import random
import struct
import subprocess
import sys
import threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

PROGRAM = Path(__file__).resolve().parent.parent / "bin/tutufind-ventana"
asked = []


class Site(http.server.BaseHTTPRequestHandler):
    def answer(self):
        body = self.rfile.read(int(self.headers.get("Content-Length", 0)))
        asked.append((self.command, self.path, body, self.headers.get("Cookie"), self.headers.get("Content-Type")))
        self.send_response(302 if self.path == "/ir" else 404 if self.path == "/no" else 200)
        if self.path == "/ir":
            self.send_header("Location", "/")
        self.send_header("Set-Cookie", "a=1; HttpOnly")
        self.send_header("Content-Type", "text/html")
        self.end_headers()
        try:
            self.wfile.write(b"x" * 11_000_000 if self.path == "/grande" else b"hola")
        except ConnectionError:
            pass

    do_GET = do_POST = answer

    def log_message(self, *_):
        pass


server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Site)
threading.Thread(target=server.serve_forever, daemon=True).start()
port = server.server_port
clean = {"PATH": os.environ["PATH"], "no_proxy": "*"}


def fetch(kind, url, rest=b"", cookies=b""):
    """Lo que baja, lo que dice de cómo fue, cómo terminó y las cookies que devuelve."""
    out, into = os.pipe()
    request = b"%d\n" % len(cookies) + cookies + b'url = "' + url.encode() + b'"\n' + rest
    ran = subprocess.run(["sh", "-c", f'exec "$0" --bajar {kind} 3>&{into}', PROGRAM], input=request, capture_output=True, env=clean, pass_fds=[into])
    os.close(into)
    with os.fdopen(out, "rb") as pipe:
        back = pipe.read()
    body, *end = ran.stdout.rsplit(b"\n", 2)
    return body, (end[1].decode() if end[1:] else ""), ran.returncode, back


def picture(data):
    ran = subprocess.run([PROGRAM, "--imagen"], input=data, capture_output=True, env=clean)
    if ran.returncode or len(ran.stdout) < 16:
        return ran.returncode
    size = struct.unpack("4I", ran.stdout[:16])
    return size if len(ran.stdout) == 16 + size[2] * size[3] * 4 else "puntos de más o de menos"


def make(*what):
    return subprocess.run(["convert", *what], capture_output=True, check=True).stdout


site = f"http://127.0.0.1:{port}"
page = fetch("p", site + "/ir")
CASES = [
    ("baja y sigue la redirección", page[:2], (b"hola", "0 200 text/html")),
    ("avisa que la página es de adentro", page[2], 10),
    ("devuelve las cookies", b"a\t1" in page[3], True),
    ("404", fetch("p", site + "/no")[1], "0 404 text/html"),
    ("demasiado grande", fetch("p", site + "/grande")[1].split()[0], "63"),
    ("file://", fetch("p", "file:///etc/passwd")[:2], (b"", "1 000 ")),
    ("una imagen que no está", fetch("i", site + "/no")[0], b""),
]
asked.clear()
fetch("p", site + "/f", b"application/x-www-form-urlencoded\n" + b"a=%40b&c=1", page[3])
CASES.append(("manda un formulario con su cookie", asked, [("POST", "/f", b"a=%40b&c=1", "a=1", "application/x-www-form-urlencoded")]))
asked = []
inside = ["127.0.0.1", "localhost", "[::1]", "2130706433", "0x7f.1", "0", "[::ffff:127.0.0.1]", "10.0.0.1", "192.168.0.1", "172.16.5.4", "169.254.169.254",
          "100.64.0.1", "[fe80::1]", "[fd00::1]"]
for host in inside:
    CASES.append((f"una página pública no llega a {host}", fetch("r", f"http://{host}:{port}/")[1].split()[0] in ("7", "6"), True))
CASES.append(("y no se conectó nunca", asked, []))

png, jpg = make("-size", "300x200", "plasma:red-blue", "png:-"), make("-size", "3300x90", "plasma:red-blue", "jpg:-")
CASES += [
    ("PNG", picture(png), (300, 200, 300, 200)),
    ("JPG grande, más chico", picture(jpg), (3300, 90, 1100, 30)),
    ("GIF", picture(make("-size", "9x9", "xc:red", "gif:-")), (9, 9, 9, 9)),
    ("WebP", picture(make("-size", "20x10", "xc:red", "webp:-")), (20, 10, 20, 10)),
    ("SVG", picture(b'<svg xmlns="http://www.w3.org/2000/svg" width="30" height="20"><circle r="9"/></svg>'), (30, 20, 30, 20)),
    ("SVG que lee un archivo", picture(b'<!DOCTYPE s [<!ENTITY x SYSTEM "file:///etc/passwd">]><svg width="9" height="9"><text>&x;</text></svg>'), (9, 9, 9, 9)),
    ("HTML no es una imagen", picture(b"<html>hola"), 1),
    ("vacía", picture(b""), 1),
]


def broken(seed):
    """Una imagen con bytes cambiados puede no verse, pero no puede colgarse ni dar otra cosa."""
    rnd = random.Random(seed)
    data = bytearray(rnd.choice([png, jpg[:20_000], small_webp, small_gif]))
    for _ in range(rnd.randint(1, 30)):
        data[rnd.randrange(len(data))] = rnd.randrange(256)
    got = picture(bytes(data))
    return isinstance(got, (tuple, int))


small_webp, small_gif = make("-size", "80x80", "plasma:red-blue", "webp:-"), make("-size", "80x80", "plasma:red-blue", "gif:-")
with ThreadPoolExecutor(4) as pool:
    CASES.append(("400 imágenes rotas", all(pool.map(broken, range(400))), True))

for name, got, expected in CASES:
    print("ok   " if got == expected else "FALLA", name, "" if got == expected else f": {got!r}")
sys.exit(any(got != expected for _, got, expected in CASES))
