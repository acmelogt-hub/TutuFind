"""Prueba lo del uso diario: descargas, búsqueda, zoom, pestañas, vista dividida, paleta, teclas, temas y marcadores.

    python3 -I herramientas/probar_uso.py        # pide Xvfb, xdotool e ImageMagick; WebKit solo para un tramo

Cuatro tramos independientes, cada uno con su pantalla virtual y su carpeta personal de mentira.
"""

import http.server
import os
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
lenta = [0]
BLOB = bytes(range(256)) * 8000
LARGA = "<title>Larga</title><style>body{color:#000}</style>" + "<p>relleno</p>" * 60 + "<p>aguja uno</p>" + "<p>relleno</p>" * 60 + "<p>AGUJA dos</p>"
PAGES = {"/": "<title>Uno</title><p><a href='/dos'>dos</a></p>", "/dos": "<title>Dos</title><p>dos</p>", "/tres": "<title>Tres</title><p>tres</p>", "/larga": LARGA, "/lenta": "<title>Lenta</title>al fin"}


class Site(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/frenar":  # de acá en más, /lenta tarda
            lenta[0] = 8
        path = self.path.split("?")[0].lower()
        if path == "/lenta":
            time.sleep(lenta[0])
        kind, body = "text/html; charset=utf-8", PAGES.get(path, "<title>Nada</title>nada").encode()
        if path in ("/cosa.zip", "/..%2f..%2f.bashrc"):
            kind, body = "application/zip", BLOB
        self.send_response(200)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        try:
            self.wfile.write(body)
        except OSError:
            pass

    def log_message(self, *_):
        pass


class Uso:
    def __init__(self, n, conf=""):
        self.temp = tempfile.TemporaryDirectory()
        self.home = Path(self.temp.name)
        self.config = self.home / ".config/tutufind/tutufind.conf"
        self.datos = self.home / ".local/share/tutufind"
        self.bajadas = self.home / "Descargas"
        self.config.parent.mkdir(parents=True)
        self.config.write_text("estilo.ascii = No\n" + conf)
        self.env = {"PATH": os.environ["PATH"], "HOME": self.temp.name, "DISPLAY": f":{n}", "SDL_VIDEODRIVER": "x11", "LC_ALL": "C.UTF-8", "no_proxy": "*"}
        self.screen = subprocess.Popen(["Xvfb", f":{n}", "-screen", "0", "1440x900x24"], stderr=subprocess.DEVNULL)
        time.sleep(1)

    def run(self, *command):
        return subprocess.run(command, env=self.env, capture_output=True, text=True).stdout.strip()

    def start(self, *arguments):
        self.program = subprocess.Popen([ROOT / "bin/tutufind-ventana", *arguments], env=self.env, stderr=subprocess.PIPE, text=True)
        for _ in range(50):
            time.sleep(0.2)
            if found := self.run("xdotool", "search", "--onlyvisible", "--pid", str(self.program.pid)):
                break
        self.window = found.split()[-1]
        self.run("xdotool", "windowfocus", self.window)
        self.run("xdotool", "windowmove", self.window, "0", "0")
        time.sleep(1)

    def do(self, *command, wait=0.45):
        self.run("xdotool", *command)
        time.sleep(wait)

    def go(self, address, wait=0.5):
        self.do("key", "ctrl+l"); self.do("type", address); self.do("key", "Return", wait=wait)

    def stop(self):
        self.do("key", "ctrl+q")
        try:
            return self.program.wait(5)
        except subprocess.TimeoutExpired:
            self.program.kill()
            return "no cerró"

    def title(self):
        return self.run("xdotool", "getwindowname", self.window).removesuffix(" · TutuFind")

    def color(self, x, y):
        return self.run("import", "-window", "root", "-depth", "8", "-crop", f"1x1+{x}+{y}", "-format", "%[hex:u.p{0,0}]", "info:")[:6]

    def foto(self, area="1440x900+0+0"):
        return self.run("import", "-window", "root", "-crop", area, "+repage", "-format", "%#", "info:")

    def carpeta(self):
        return sorted(p.name for p in self.bajadas.iterdir()) if self.bajadas.exists() else []


def check(what, good):
    results.append(bool(good))
    print("ok   " if good else "FALLA", what, flush=True)


def descargas(site):
    u = Uso(80)
    u.start(site + "/")
    u.go(site + "/cosa.zip", 1)
    check("un archivo no se baja sin preguntar", u.carpeta() == [] and u.title() == "Uno")
    u.do("key", "Escape")
    check("Esc dice que no", u.carpeta() == [])
    u.go(site + "/cosa.zip", 1)
    u.do("key", "Return", wait=1)
    check("Enter no alcanza para aceptar", u.carpeta() == [])
    SI = si_de(u)
    u.do("mousemove", *SI, "click", "1", wait=1.5)
    check("con Bajar llega entero", u.carpeta() == ["cosa.zip"] and (u.bajadas / "cosa.zip").read_bytes() == BLOB)
    check("y sin permiso para correr", not (u.bajadas / "cosa.zip").stat().st_mode & 0o111)
    u.go(site + "/cosa.zip", 1)
    u.do("mousemove", *si_de(u), "click", "1", wait=1.5)
    check("no pisa uno que ya está", u.carpeta() == ["cosa (1).zip", "cosa.zip"])
    u.go(site + "/..%2f..%2f.bashrc", 1)
    u.do("mousemove", *si_de(u), "click", "1", wait=1.5)
    check("un nombre con trampa no sale de la carpeta", len(u.carpeta()) == 3 and not (u.home / ".bashrc").exists() and not any(n.startswith(".") for n in u.carpeta()))
    otra = u.home / "otro disco"
    (u.home / ".config/user-dirs.dirs").write_text(f'XDG_DOWNLOAD_DIR="{otra}"\n')
    otra.mkdir()
    u.stop(); u.start(site + "/")
    u.go(site + "/cosa.zip", 1)
    u.do("mousemove", *si_de(u), "click", "1", wait=1.5)
    check("respeta la carpeta de Descargas del sistema", [p.name for p in otra.iterdir()] == ["cosa.zip"])
    u.do("key", "ctrl+j")
    check("Ctrl+J las muestra", u.title() == "Descargas")
    check("cierra bien", u.stop() == 0)
    u.screen.kill()


def si_de(u):  # dónde está «Bajar»: el último texto en negrita de la tira de avisos, en azul
    image = subprocess.run(["import", "-window", "root", "-depth", "8", "-crop", "1100x18+240+64", "+repage", "rgb:-"], env=u.env, capture_output=True).stdout
    blue = [i // 3 % 1100 for i in range(0, len(image) - 2, 3) if image[i + 2] > 180 and image[i] < 90 and image[i + 1] < 120]
    return (str(240 + sum(blue) // len(blue)), "74") if blue else ("5", "890")


def pestanas(site):
    u = Uso(81)
    u.start(site + "/")
    for path in ("/dos", "/tres"):
        u.do("key", "ctrl+t"); u.go(site + path)
    u.do("key", "ctrl+1")
    check("Ctrl+1 va a la primera", u.title() == "Uno")
    u.do("key", "ctrl+9")
    check("Ctrl+9 va a la última", u.title() == "Tres")
    u.do("key", "ctrl+w")
    check("Ctrl+W la cierra", u.title() == "Dos")
    u.do("key", "ctrl+shift+t", wait=1)
    check("Ctrl+Mayús+T la reabre", u.title() == "Tres")
    u.do("mousemove", "100", "73", "click", "1")
    check("la barra lateral cambia de pestaña", u.title() == "Uno")
    u.do("mousemove", "100", "120", "click", "2")
    check("y con la rueda la cierra", (u.do("key", "ctrl+2"), u.title())[1] == "Tres")
    u.do("key", "ctrl+shift+p"); u.do("key", "ctrl+1")
    check("una fijada pasa al principio", u.title() == "Tres")
    u.do("key", "ctrl+shift+d")
    u.go(site + "/dos")
    left, right = u.foto("500x700+240+70"), u.foto("500x700+850+70")
    check("la vista se divide", u.title() == "Dos" and left != right)
    u.do("key", "F6")
    check("F6 pasa al otro lado", u.title() == "Tres")
    u.do("mousemove", "1200", "600", "click", "1")
    check("y un clic también", u.title() == "Dos")
    u.do("key", "ctrl+shift+d")
    check("y se junta", u.title() == "Dos")
    check("cierra bien", u.stop() == 0)
    check("de fábrica no guarda la sesión", not (u.datos / "sesion").exists())
    u.config.write_text(u.config.read_text() + "al_abrir = Recuperar todo\n")
    u.start(site + "/")
    u.do("key", "ctrl+t"); u.go(site + "/dos", 2.5)
    u.stop()
    u.start()
    check("si se elige, vuelven", u.title() == "Dos" and (u.do("key", "ctrl+1"), time.sleep(1), u.title())[2] == "Uno")
    u.stop()
    (u.datos / "sesion").write_text(f"F*\t{site}/lenta\tLenta\n--\t{site}/dos\tDos\n")
    u.run("curl", "-s", site + "/frenar")
    u.start()
    u.do("key", "Escape")
    u.stop()
    check("una que no llegó a cargar no se pierde", "/lenta" in (u.datos / "sesion").read_text())
    u.screen.kill()


def lectura(site):
    u = Uso(82, "tecla.historial = Ctrl+Y\ntecla.marcar = Ctrl+Y\nbuscar.x = " + site + "/dos?q=\ntecla.nada = Ctrl+U\n")
    u.start(site + "/larga")
    before = u.foto("1100x700+240+140")
    u.do("key", "ctrl+f"); u.do("type", "aguja", wait=0.8)
    found = u.foto("1100x700+240+140")
    check("Ctrl+F va a la primera", found != before)
    u.do("key", "Return")
    second = u.foto("1100x700+240+140")
    check("Enter sigue", second != found)
    u.do("key", "Return")
    check("y da la vuelta", u.foto("1100x700+240+140") == found)
    u.do("key", "Escape"); u.do("key", "Home")
    check("Esc saca las marcas", u.foto("1100x700+240+140") == before)
    u.do("key", "ctrl+plus")
    check("Ctrl++ agranda", u.foto("1100x700+240+140") != before)
    u.do("key", "ctrl+0")
    check("y Ctrl+0 vuelve", u.foto("1100x700+240+140") == before)
    u.go("x hola")
    check("una búsqueda corta va a su sitio", u.title() == "Dos")
    u.do("key", "ctrl+k"); u.do("type", "ajus", wait=0.6); u.do("key", "Return")
    check("la paleta cumple órdenes", u.title() == "Ajustes")
    u.go(site + "/dos"); u.do("key", "ctrl+y")
    check("una tecla se cambia en el archivo", "/dos" in (u.datos / "marcadores").read_text())
    u.do("key", "ctrl+shift+s"); u.do("mousemove", "700", "500", wait=1)
    check("el modo compacto esconde las barras", u.color(3, 600) != "2453C4" and "modo_compacto = Sí" in u.config.read_text())
    u.do("mousemove", "1", "500", wait=1)
    check("y vuelven al acercar el mouse", u.color(20, 600) == "2453C4")
    u.do("key", "ctrl+q")
    err = u.program.communicate(timeout=5)[1]
    check("avisa por los choques y las que no existen", "Ctrl+Y" in err and "tecla.nada" in err)
    u.screen.kill()


def cosas(site):
    u = Uso(83)
    u.home.joinpath("m.html").write_text("<!DOCTYPE NETSCAPE-Bookmark-file-1>\n<DL><p>\n<DT><H3>Carpeta</H3>\n<DT><A HREF=\"https://ejemplo.com/a?b=1&amp;c=2\" ADD_DATE=\"1\">Uno &amp; dos</A>\n<DT><A HREF=\"javascript:alert(1)\">malo</A>\n<DT><A HREF=\"file:///etc/passwd\">local</A>\n</DL>")
    u.start(site + "/")
    u.do("key", "ctrl+b"); u.do("key", "ctrl+k"); u.do("type", "traer marc", wait=0.6); u.do("key", "Return")
    u.do("type", str(u.home / "m.html")); u.do("key", "Return", wait=1)
    marks = (u.datos / "marcadores").read_text() if (u.datos / "marcadores").exists() else ""
    check("trae marcadores de otro navegador", "https://ejemplo.com/a?b=1&c=2\tUno & dos" in marks)
    check("pero no los peligrosos", "javascript" not in marks and "passwd" not in marks)
    u.do("key", "ctrl+k"); u.do("type", "llevar los", wait=0.6); u.do("key", "Return", wait=1)
    out = [p for p in u.bajadas.glob("*.html")] if u.bajadas.exists() else []
    check("y los lleva a un archivo", len(out) == 1 and "a?b=1&amp;c=2" in out[0].read_text())
    for name, bar in (("Papel cálido", None), ("Terminal", None), ("Alto contraste", None)):
        u.config.write_text(f"estilo.ascii = No\nmodo = {name}\n"); time.sleep(1.4)
        check(f"tema {name}", u.color(100, 700) not in ("2453C4", "FFFFFF"))
    (u.config.parent / "temas").mkdir(exist_ok=True)
    (u.config.parent / "temas/mio.tema").write_text("fondo = #102030\ntinta = #F0F0F0\ngris = #909090\nacento = #FF8800\n")
    u.config.write_text("estilo.ascii = No\nmodo = mio\n"); time.sleep(1.4)
    check("un tema propio", u.color(1400, 700) == "102030")
    (u.config.parent / "temas/mio.tema").write_text("fondo = #302010\ntinta = #F0F0F0\ngris = #909090\nacento = #FF8800\n"); time.sleep(1.4)
    check("que cambia con el navegador abierto", u.color(1400, 700) == "302010")
    u.go(site + "/")
    u.do("mousemove", "700", "600", "click", "3")
    menu = u.foto("200x100+700+600")
    u.do("key", "Escape")
    check("el botón derecho abre su menú", menu != u.foto("200x100+700+600"))
    check("cierra bien", u.stop() == 0)
    u.screen.kill()


TRAMOS = [descargas, pestanas, lectura, cosas]
results = []
if len(sys.argv) > 1:
    TRAMOS[int(sys.argv[1])](sys.argv[2])
    sys.exit(0 if all(results) else 1)
server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Site)
threading.Thread(target=server.serve_forever, daemon=True).start()
site = f"http://127.0.0.1:{server.server_port}"
parts = [subprocess.Popen([sys.executable, "-I", __file__, str(i), site], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) for i in range(len(TRAMOS))]
out = "".join(part.communicate()[0] for part in parts)
print(out, end="")
good, bad = out.count("ok   "), out.count("FALLA")
print(f"total: {good} ok, {bad} fallas")
sys.exit(1 if bad or any(part.returncode for part in parts) else 0)
