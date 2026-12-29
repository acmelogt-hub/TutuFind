"""Prueba bin/tutufind contra un servidor local: python3 -I herramientas/probar_red.py [CARPETA_DE_BIN]"""

import http.server
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

PROGRAM = Path(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).parent.parent / "bin") / "tutufind"
HTML = "text/html; charset=utf-8"
PAGES = {
    "/": (200, HTML, "<title>no</title><h1>Hola</h1><p>ñandú &amp; más".encode()),
    "/nada": (404, HTML, b"<p>No esta"),
    "/vieja": (200, "text/html; charset=iso-8859-1", "<p>El Ñandú &aacute;gil, “así” a 5 €".encode("cp1252")),
    "/pdf": (200, "application/pdf", b"%PDF-1.4"),
    "/nada.json": (403, "application/json", b"{}"),
    "/sin-tipo": (200, None, b"<p>texto"),
    "/terminal": (200, HTML, b"<p>a\x1b[31mb\x07c\x7fd\xc2\x9b31me\xc2\xa0f"),
    "/grande": (200, HTML, b"a" * 10_000_001),
    "/sin-largo": (200, HTML, b"a" * 12_000_000),
    "/cierres": (200, HTML, b"<b>" * 100_000 + b"</i>" * 100_000 + b"fin"),
    "/falso": (200, HTML, b"<p>uno\n0 200 text/html"),
}
MOVES = {"/ir": "/", "/archivo": "file:///etc/passwd", "/ftp": "ftp://127.0.0.1/x", "/vueltas": "/vueltas"}


class Site(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/lento":
            time.sleep(40)
            return
        if self.path in MOVES:
            self.send_response(302)
            self.send_header("Location", MOVES[self.path])
            self.send_header("Content-Length", "0")
            self.end_headers()
            return
        if self.path == "/cortado":
            self.send_response(200)
            self.send_header("Content-Length", "100")
            self.end_headers()
            self.wfile.write(b"<p>medio")
            return
        status, kind, body = PAGES[self.path.split("?")[0]]
        self.send_response(status)
        if kind:
            self.send_header("Content-Type", kind)
        if self.path != "/sin-largo":
            self.send_header("Content-Length", str(len(body)))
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

# dirección, código de salida, texto, parte del mensaje
CASES = [
    (site, 0, "Hola\nñandú & más\n", ""),
    (site + "/?a=[1-3]{x,y}", 0, "Hola\nñandú & más\n", ""),
    (site + "/ir", 0, "Hola\nñandú & más\n", ""),
    (site + "/sin-tipo", 0, "texto\n", ""),
    (site + "/vieja", 0, "El Ñandú ágil, “así” a 5 €\n", ""),
    (site + "/falso", 0, "uno 0 200 text/html\n", ""),
    (site + "/terminal", 0, "a [31mb c d\xc2\xa031me\xa0f\n".replace("\xc2\xa0", "\xa0"), ""),
    (site + "/cierres", 0, "fin\n", ""),
    (site + "/nada", 1, "No esta\n", "error 404"),
    (site + "/nada.json", 1, "", "error 403"),
    (site + "/pdf", 1, "", "no es una página"),
    (site + "/grande", 1, "", "demasiado grande"),
    (site + "/sin-largo", 1, "", "demasiado grande"),
    (site + "/cortado", 1, "", "la descarga falló"),
    (site + "/archivo", 1, "", "no es http ni https"),
    (site + "/ftp", 1, "", "no es http ni https"),
    (site + "/vueltas", 1, "", "demasiadas veces"),
    (site + "/lento", 1, "", "tardó demasiado"),
    ("http://127.0.0.1:1", 1, "", "no se pudo conectar"),
    ("http://127.0.0.1:99999", 1, "", "dirección no es válida"),
    ("--version", 1, "", ""),
    ("-K/etc/passwd", 1, "", ""),
    ("file:///etc/passwd", 2, "", "dirección no es válida"),
    ('a.com"\nurl = "file:///etc/passwd', 2, "", "dirección no es válida"),
    ("$(id)", 2, "", "dirección no es válida"),
    ("", 2, "", "dirección no es válida"),
]


def check(case):
    address, status, text, message = case
    start = time.time()
    ran = subprocess.run([PROGRAM, address], capture_output=True)
    good = ran.returncode == status and ran.stdout.decode() == text and message in ran.stderr.decode()
    good = good and (ran.stderr != b"") == (status != 0)
    detail = "" if good else f": {ran.returncode} {ran.stdout[:200]!r} {ran.stderr.decode()!r}"
    print(f"{'ok   ' if good else 'FALLA'} {time.time() - start:5.1f}s {address!r}{detail}", flush=True)
    return good


with ThreadPoolExecutor(8) as pool:
    results = list(pool.map(check, CASES))
sys.exit(not all(results))
