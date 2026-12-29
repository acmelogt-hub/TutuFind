"""Prueba bin/tutufind-ventana de punta a punta, en pantallas virtuales y contra un servidor local.

    python3 -I herramientas/probar_ventana.py      # los cuatro tramos a la vez (:70 a :73); necesita Xvfb, xdotool e ImageMagick (import); tarda un minuto
    python3 -I herramientas/probar_ventana.py N    # solo el tramo N (de 0 a 3), en pantalla :70+N
"""

import http.server
import os
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

PROGRAM = Path(__file__).resolve().parent.parent / "bin/tutufind-ventana"
PAGES = {
    "/": '<title>Uno</title><a href="dos">dos</a><p><a href="/x&quot;&#10;output=%2ftmp%2fx">raro</a>'
         '<p><a href="file:///etc/passwd">archivo</a> <a href="tutu://ajustes">ajustes</a>',
    "/dos": "<title>Dos</title><h1>Dos</h1>" + "<p>texto</p>" * 100,
    "/form": "<title>Formulario</title><form action=/eco method=post><p><input name=a><p><input type=password name=c><p>"
             "<input type=checkbox name=d checked><p><button name=b value=1>Mandar</button></form><form action=/eco><p><input type=password name=z><p><button>Mal</button></form>",
    "/fotos": "<title>Fotos</title><p><img src=roja.png><img src=rota.png alt=rota><img src=file:///etc/passwd><img src=punto.gif width=1 height=1>",
    "/guion": "<title>Guion</title><p><button onclick=\"document.title='Tocado'\">Toca</button>"
              "<script>fetch('/dato').then(r => r.text()).then(t => document.title = t); location.href = '/robada'</script>",
    "/colgada": "<title>Colgada</title><h1>Hola</h1><script>for (;;);</script>",
    "/rota": "<title>Rota</title><script>let a = []; for (;;) a.push('x'.repeat(1e6) + a.length)</script>",
    "/dato": "Con datos",
}
PAGES |= {
    "/estilo": "<title>Estilo</title><link rel=stylesheet href=hoja.css><link rel=stylesheet href=papel.css media=print>"
               "<link rel=stylesheet href=file:///etc/passwd><link rel=stylesheet href=texto.txt><p id=a>Hola",
    "/hoja.css": "body { margin: 0; background: #00ff00 } p { margin: 0; width: 200px; height: 200px; background: #ff0000 }"
                 "@media (prefers-color-scheme: dark) { body { background: #000080 } }",
    "/texto.txt": "body { background: #0000ff }",
    "/lento.css": "p { color: red }",
    "/espera": "<title>Espera</title><link rel=stylesheet href=lento.css><p>Hola",
    "/cambia": "<title>Cambia</title><style>.si { background: #ff0000; width: 200px; height: 100px } p { margin: 0 }</style><p id=a>Hola</p>"
               "<script>document.getElementById('a').className = 'si'</script>",
}
ARRIBA = "pestanas.lugar = Arriba\n"
asked, sent, results, lanzados = [], [], [], []


class Site(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        asked.append(self.path)
        sent.append((self.path, self.rfile.read(int(self.headers.get("Content-Length", 0))), self.headers.get("Cookie")))
        if self.path in ("/lenta", "/lento.css"):
            time.sleep(5)
        self.send_response(200)
        self.send_header("Content-Type", f"text/{'css' if self.path.endswith('.css') else 'plain' if self.path.endswith('.txt') else 'html'}; charset=utf-8")
        self.send_header("Set-Cookie", "sesion=abc")
        self.end_headers()
        try:
            self.wfile.write(RED if self.path == "/roja.png" else PAGES.get(self.path, "<p>nada").encode())
        except ConnectionError:
            pass

    do_POST = do_GET

    def log_message(self, *_):
        pass


RED = subprocess.run(["convert", "-size", "200x100", "xc:#ff0000", "png:-"], capture_output=True, check=True).stdout


def preparar(numero):
    """Servidor local, casa temporal y pantalla virtual :70+numero, para un tramo."""
    global site, home, config, env, screen
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Site)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    site = f"http://127.0.0.1:{server.server_port}"
    home = tempfile.TemporaryDirectory()
    config = Path(home.name) / ".config/tutufind/tutufind.conf"
    config.parent.mkdir(parents=True, exist_ok=True)
    display = f":{70 + numero}"
    env = {"PATH": os.environ["PATH"], "HOME": home.name, "DISPLAY": display, "SDL_VIDEODRIVER": "x11", "LC_ALL": "C.UTF-8", "no_proxy": "*"}
    screen = subprocess.Popen(["Xvfb", display, "-screen", "0", "1440x900x24"], stderr=subprocess.DEVNULL)
    time.sleep(1)


def run(*command):
    return subprocess.run(command, env=env, capture_output=True, text=True).stdout.strip()


def start(*arguments):
    program = subprocess.Popen([PROGRAM, *arguments], env=env, stderr=subprocess.PIPE, text=True)
    lanzados.append(program)
    for _ in range(50):
        time.sleep(0.2)
        if found := run("xdotool", "search", "--onlyvisible", "--pid", str(program.pid)):
            break
    ventana = found.split()[-1]
    run("xdotool", "windowfocus", ventana)
    run("xdotool", "windowmove", ventana, "0", "0")
    time.sleep(0.8)
    return program, ventana


def do(*command):
    run("xdotool", *command)
    time.sleep(0.6)


def go(path, wait=0.0):
    asked.clear(), sent.clear()
    do("key", "ctrl+l"); do("type", site + path); do("key", "Return"); time.sleep(wait)


def color(x, y):
    return run("import", "-window", "root", "-depth", "8", "-crop", f"1x1+{x}+{y}", "-format", "%[hex:u.p{0,0}]", "info:")[:6]


def check(what, good):
    results.append(good)
    print("ok   " if good else "FALLA", what, flush=True)


def tramo_0():
    program, window = start()
    title = lambda: run("xdotool", "getwindowname", window)
    check("crea el archivo de ajustes", "modo = Tinta" in config.read_text())
    config.write_text(config.read_text() + ARRIBA); time.sleep(1.2)
    do("type", site + "/"); do("key", "Return")
    check("abre la dirección escrita", asked == ["/"] and title() == "Uno · TutuFind")
    do("mousemove", "430", "140", "click", "1")
    check("sigue un enlace", asked[1:] == ["/dos"] and title() == "Dos · TutuFind")
    do("key", "End"); do("key", "alt+Left")
    check("vuelve sin bajar de nuevo", len(asked) == 2 and title() == "Uno · TutuFind")
    do("mousemove", "435", "184", "click", "1")
    check("un enlace no sale de sus comillas", [p.lower() for p in asked[2:]] == ["/x%22%0aoutput=%2ftmp%2fx"])
    do("key", "alt+Left"); do("mousemove", "450", "228", "click", "1"); do("mousemove", "500", "228", "click", "1")
    check("un enlace no abre archivos ni ajustes", len(asked) == 3 and title() == "Uno · TutuFind")
    do("key", "ctrl+l"); do("type", site + "/lenta"); do("key", "Return"); do("key", "Escape"); time.sleep(0.5)
    check("Esc frena la descarga", asked[-1] == "/lenta" and title() == "Uno · TutuFind")

    check("empieza en Tinta", color(720, 60) == "FFFFFF")
    config.write_text("# mío\n" + config.read_text().replace("modo = Tinta", "modo = noche"))
    time.sleep(1.2)
    check("aplica el archivo de ajustes al guardarlo", color(720, 60) == "0A1230")
    do("key", "ctrl+comma"); do("mousemove", "980", "340", "click", "1")
    text = config.read_text()
    check("el panel cambia solo su línea", "barra.forma = Caja" in text and "# mío" in text and "modo = noche" in text)
    do("key", "ctrl+q")
    check("sale con Ctrl+Q", program.wait(5) == 0)

    config.write_text("modo = Nohce\nestilo.ascii = no\nbasura\n" + ARRIBA)
    program, window = start(site + "/dos")
    check("una línea inválida usa el valor por defecto", color(720, 60) == "FFFFFF" and title() == "Dos · TutuFind")
    program.kill()
    said = program.stderr.read()
    check("y avisa cuál es", "línea 1: «modo = Nohce»" in said and "línea 3: «basura»" in said)


def tramo_1():
    config.write_text("estilo.ascii = No\n" + ARRIBA)
    asked.clear(), sent.clear()
    program, window = start(site + "/form")
    title = lambda: run("xdotool", "getwindowname", window)
    state = lambda kind: Path(home.name, ".local/share/tutufind", kind).read_text()
    do("mousemove", "500", "154", "click", "1"); do("type", "a & b=ç"); do("key", "Tab"); do("type", "clave!")
    do("mousemove", "460", "310", "click", "1")
    check("un envío sin cifrar avisa antes", asked == ["/form"])
    do("mousemove", "524", "117", "click", "1"); time.sleep(0.5)
    check("manda lo escrito y la cookie", sent[1:] == [("/eco", b"a=a+%26+b%3D%C3%A7&c=clave%21&d=on&b=1", "sesion=abc")])
    check("la contraseña no queda en el historial", "/eco" in state("historial") and "clave" not in state("historial"))
    go("/form")
    do("mousemove", "500", "366", "click", "1"); do("type", "clave"); do("mousemove", "440", "422", "click", "1"); do("mousemove", "524", "117", "click", "1")
    check("no pone una contraseña en la dirección", asked == ["/form"])
    go("/fotos", 1)
    check("baja solo las imágenes que se ven", sorted(asked) == ["/fotos", "/roja.png", "/rota.png"])
    check("muestra una imagen", color(450, 150) == "FF0000")
    go("/guion", 1)
    check("el guion pide datos y cambia la página", asked[:2] == ["/guion", "/dato"] and title() == "Con datos · TutuFind")
    check("pero no se va solo a otra", "/robada" not in asked)
    do("key", "Escape"); do("mousemove", "440", "154", "click", "1")
    check("y responde al mouse", title() == "Tocado · TutuFind")


def tramo_2():
    config.write_text("estilo.ascii = No\n" + ARRIBA)
    program, window = start(site + "/dos")
    title = lambda: run("xdotool", "getwindowname", window)
    go("/estilo", 0.5)
    check("pide las hojas de estilo que le tocan", sorted(asked) == ["/estilo", "/hoja.css", "/texto.txt"])
    check("y las usa, hasta la barra", color(100, 280) == "FF0000" and color(300, 110) == "00FF00")
    check("el resto de la ventana sigue igual", color(720, 60) == "FFFFFF")
    config.write_text("estilo.ascii = No\nmodo = Noche\n" + ARRIBA); time.sleep(1.5)
    check("en Noche, usa los colores que el sitio tiene para eso", color(300, 400) == "000080")
    config.write_text("estilo.ascii = No\n" + ARRIBA); time.sleep(1.2)
    go("/cambia", 1)
    check("un guion cambia el estilo", color(150, 190) == "FF0000")
    go("/espera", 2.6)
    check("una hoja lenta no frena la página", asked == ["/espera", "/lento.css"] and color(720, 60) == "FFFFFF")
    config.write_text("estilo.ascii = No\npagina.css = No\n" + ARRIBA); time.sleep(1.2)
    go("/estilo", 0.5)
    check("sin estilo, no se pide ni se usa", asked == ["/estilo"] and color(100, 280) == color(300, 110) == "FFFFFF")


def tramo_3():
    config.write_text("estilo.ascii = No\n" + ARRIBA)
    program, window = start(site + "/dos")
    title = lambda: run("xdotool", "getwindowname", window)
    config.write_text("estilo.ascii = No\nwebkit = No\n" + ARRIBA); time.sleep(1.2)
    for page, name in (("/colgada", "Colgada"), ("/rota", "Rota")):
        go(page, 7)
        check(f"un guion que no termina no traba nada: {page}", title() == f"{name} · TutuFind" and program.poll() is None)
    go("/dos")
    check("y se puede seguir", title() == "Dos · TutuFind")
    config.write_text("estilo.ascii = No\npagina.javascript = No\npagina.imagenes = No\n" + ARRIBA); time.sleep(1.2)
    go("/guion", 1)
    check("sin JavaScript, nada corre", asked == ["/guion"] and title() == "Guion · TutuFind")
    go("/fotos", 1)
    check("sin imágenes, no se piden", asked == ["/fotos"])
    program.kill()


TRAMOS = [tramo_0, tramo_1, tramo_2, tramo_3]


def correr(tramo):
    try:
        tramo()
    finally:
        for programa in lanzados:
            programa.kill()
        screen.kill()
    sys.exit(0 if all(results) else 1)


def todos():
    """Lanza un subproceso por tramo (cada uno con su pantalla) y junta lo que dice cada uno."""
    procesos = [subprocess.Popen([sys.executable, "-I", __file__, str(n)], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
                for n in range(len(TRAMOS))]
    salidas, codigos = [], []
    for proceso in procesos:
        salida, error = proceso.communicate()
        print(salida, end="", flush=True)
        print(error, end="", file=sys.stderr, flush=True)
        salidas.append(salida)
        codigos.append(proceso.returncode)
    lineas = "".join(salidas).splitlines()
    print(f"total: {sum(l.startswith('ok') for l in lineas)} ok, {sum(l.startswith('FALLA') for l in lineas)} fallas")
    return 0 if not any(codigos) else 1


if __name__ == "__main__":
    if len(sys.argv) > 1:
        numero = int(sys.argv[1])
        preparar(numero)
        correr(TRAMOS[numero])
    sys.exit(todos())
