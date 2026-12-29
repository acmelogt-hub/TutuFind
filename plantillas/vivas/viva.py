#!/usr/bin/env python3
"""Plantillas vivas de TutuFind: un programa chico que redibuja la plantilla mientras navegás.

  python3 viva.py NOMBRE      la pone y la deja andando
  python3 viva.py quitar      la frena y vuelve a lo que tenías
  python3 viva.py             muestra las que hay

Solo lee datos de esta PC (hora, memoria, uso del procesador y de la red). No usa internet y no guarda nada tuyo.
"""
import datetime, importlib.util, math, os, pathlib, random, re, signal, subprocess, sys, tempfile, time

AQUI = pathlib.Path(__file__).resolve().parent
CONF = pathlib.Path(os.environ.get("XDG_CONFIG_HOME") or pathlib.Path.home() / ".config") / "tutufind"
ARCHIVO, ANTES, PID = CONF / "tutufind.conf", CONF / "antes-de-la-viva.conf", CONF / "viva.pid"
LINEA = re.compile(r"^\s*([^#=\s][^=]*?)\s*=")


# ---- herramientas para las plantillas

def rgb(c): return tuple(int(c[i:i + 2], 16) for i in (1, 3, 5))
def hexa(c): return "#%02X%02X%02X" % tuple(max(0, min(255, round(v))) for v in c)
def mezcla(a, b, f): return hexa([x + (y - x) * f for x, y in zip(rgb(a), rgb(b))])
def luz(c): r, g, b = rgb(c); return (r * 299 + g * 587 + b * 114) / 1000
def contraste(a, b):
    def l(c): return sum(k * (v / 12.92 if v <= .03928 else ((v + .055) / 1.055) ** 2.4) for k, v in zip((.2126, .7152, .0722), (x / 255 for x in rgb(c))))
    x, y = sorted((l(a), l(b)), reverse=True)
    return (x + .05) / (y + .05)
def barra(acento):
    """El color que TutuFind le da a la barra: el acento, oscurecido hasta que se lea el blanco."""
    c = [int(v) for v in rgb(acento)]
    while (c[0] * 299 + c[1] * 587 + c[2] * 114) // 1000 > 95: c = [int(v - v * .08) for v in c]
    return hexa(c)
def svg(ancho, alto, cuerpo): return f'<svg xmlns="http://www.w3.org/2000/svg" width="{ancho}" height="{alto}" viewBox="0 0 {ancho} {alto}">{cuerpo}</svg>'
def dibujo(cuerpo): return svg(960, 960, cuerpo)
def goteo(cuerpo): return svg(3840, 36, cuerpo)


# ---- lo que pasa en la PC

def _leer(ruta):
    try: return pathlib.Path(ruta).read_text()
    except (OSError, UnicodeDecodeError): return ""

class Estado:
    """Lo que ve una plantilla: ahora, hora (0 a 24), dia (1 a 366), luna (0 nueva, .5 llena), cpu y memoria (0 a 1), nucleos (lista de 0 a 1), giga (memoria total),
    bajada (bytes por segundo), procesos [(nombre, MB)], abierto (minutos con TutuFind abierto), n (cuadros) y azar (fijo por día)."""
    def __init__(self): self._cpu = self._red = None; self._nucleos = {}; self.nucleos = []; self.abierto = 0.; self.n = 0; self.cpu = self.bajada = 0.; self._t = time.monotonic(); self.mirar()

    def mirar(self):
        self.ahora = a = datetime.datetime.now()
        self.hora = a.hour + a.minute / 60 + a.second / 3600
        self.dia = a.timetuple().tm_yday
        self.luna = ((a - datetime.datetime.fromtimestamp(947182440)).total_seconds() / 86400 / 29.530588) % 1  # nueva: 6/1/2000 18:14 UTC
        self.azar = random.Random(a.date().toordinal())
        paso, self._t = max(.001, time.monotonic() - self._t), time.monotonic()
        c = [int(v) for v in _leer("/proc/stat").split("\n")[0].split()[1:9]]
        if len(c) == 8:
            if self._cpu and sum(c) > sum(self._cpu): self.cpu = 1 - (c[3] + c[4] - self._cpu[3] - self._cpu[4]) / (sum(c) - sum(self._cpu))
            self._cpu = c
        self.nucleos = []  # el uso de cada núcleo, de 0 a 1
        for l in _leer("/proc/stat").split("\n"):
            if re.match(r"cpu\d", l):
                k, *v = l.split(); v = [int(x) for x in v[:8]]; w = self._nucleos.get(k, v); d = sum(v) - sum(w)
                self.nucleos.append(max(0, 1 - (v[3] + v[4] - w[3] - w[4]) / d) if d > 0 else 0.); self._nucleos[k] = v
        m = dict(re.findall(r"^(MemTotal|MemAvailable):\s+(\d+)", _leer("/proc/meminfo"), re.M))
        self.memoria = 1 - int(m["MemAvailable"]) / int(m["MemTotal"]) if len(m) == 2 else 0.
        self.giga = int(m.get("MemTotal", 0)) / 1048576
        red = sum(int(l.split(":")[1].split()[0]) for l in _leer("/proc/net/dev").split("\n")[2:] if ":" in l and l.split(":")[0].strip() != "lo")
        if self._red is not None: self.bajada = max(0, red - self._red) / paso
        self._red = red
        self.procesos, self.tutufind = [], False
        for p in pathlib.Path("/proc").glob("[0-9]*"):
            nombre = _leer(p / "comm").strip()
            if nombre.startswith("tutufind-venta"): self.tutufind = True
            rss = re.search(r"VmRSS:\s+(\d+)", _leer(p / "status"))
            if nombre and rss: self.procesos.append((nombre, int(rss[1]) // 1024))
        self.procesos.sort(key=lambda x: -x[1])
        if self.tutufind: self.abierto += paso / 60


# ---- poner y quitar

def escribir(ruta, texto):
    ruta.parent.mkdir(parents=True, exist_ok=True)
    n = ruta.with_name(ruta.name + ".nuevo")
    n.write_text(texto) if isinstance(texto, str) else n.write_bytes(texto)
    os.replace(n, ruta)

def clave(linea): m = LINEA.match(linea); return m and m[1]
def cambiar(nuevas, claves):
    """Cambia solo esas claves de tutufind.conf; el resto queda como estaba."""
    destino = pathlib.Path(os.path.realpath(ARCHIVO))  # puede ser un enlace a otra carpeta
    escribir(destino, "".join(l + "\n" for l in [*(l for l in _leer(ARCHIVO).splitlines() if clave(l) not in claves), *nuevas]))

def cargar(nombre):
    ruta = AQUI / nombre / "plantilla.py"
    if not re.fullmatch(r"[a-z0-9-]+", nombre) or not ruta.is_file(): sys.exit(f"No existe «{nombre}». Las que hay: " + ", ".join(hay()))
    sys.path.insert(0, str(AQUI))
    e = importlib.util.spec_from_file_location("plantilla", ruta); m = importlib.util.module_from_spec(e); e.loader.exec_module(m)
    return m
def hay(): return sorted(p.parent.name for p in AQUI.glob("*/plantilla.py"))

def aplicar(m, nombre, e, puesto):
    """Pide un cuadro a la plantilla y lo escribe. `puesto` recuerda lo último, para no reescribir de más."""
    c = m.cuadro(e)
    casa, tocar = CONF / "vivas", False
    rutas = {q: casa / f"{q}.{'png' if isinstance(c[q], bytes) else 'svg'}" for q in ("goteo", "dibujo")}  # un dibujo es un SVG, o un PNG en bytes
    ajustes = {"modo": "viva", "pestanas.goteo": str(rutas["goteo"]), "inicio.ilustracion": str(rutas["dibujo"]), "estilo.ascii": "No",
               **getattr(m, "AJUSTES", {}), **c.get("ajustes", {})}
    ajustes = {k: v.replace("AQUI", str(AQUI / nombre)) for k, v in ajustes.items()}
    tema = "".join(f"{k} = {v}\n" for k, v in zip(("fondo", "tinta", "gris", "acento"), c["tema"]))
    for ruta, texto in ((CONF / "temas/viva.tema", tema), (rutas["goteo"], c["goteo"]), (rutas["dibujo"], c["dibujo"])):
        if puesto.get(ruta) != texto: escribir(ruta, texto); puesto[ruta] = texto; tocar = True
    if puesto.get("ajustes") != ajustes:
        todas = set(ajustes) | set(puesto.get("ajustes", {}))
        cambiar([f"{k} = {v}" for k, v in ajustes.items()], todas); puesto["ajustes"] = ajustes
    elif tocar: os.utime(ARCHIVO)  # TutuFind relee todo cuando cambia la fecha de tutufind.conf

def frenar():
    """Frena la que esté andando, si de verdad es este programa."""
    pid = _leer(PID).strip()
    if pid.isdigit() and "viva.py" in _leer(f"/proc/{pid}/cmdline"):
        os.kill(int(pid), signal.SIGTERM)
        for _ in range(50):
            if not os.path.exists(f"/proc/{pid}"): break
            time.sleep(.1)
    PID.unlink(missing_ok=True)

def quitar():
    frenar()
    if not ANTES.exists(): return False
    marca, *lineas = _leer(ANTES).splitlines()
    cambiar(lineas, set(marca[2:].split("|"))); ANTES.unlink()
    return True

def andar(nombre):
    m, e, puesto = cargar(nombre), Estado(), {}
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(0))
    fallas = 0
    while True:
        try:
            e.mirar()
            if e.tutufind or not puesto: aplicar(m, nombre, e, puesto); e.n += 1
            fallas = 0
        except Exception as x:
            fallas += 1
            print(f"viva: {nombre}: {x!r}", file=sys.stderr, flush=True)
            if fallas == 5: raise
        time.sleep(max(.5, getattr(m, "CADA", 5)) if e.tutufind else 5)

def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--andar": return andar(sys.argv[2])
    if len(sys.argv) != 2: sys.exit(__doc__ + "\nLas que hay: " + ", ".join(hay()))
    if sys.argv[1] == "quitar": sys.exit(print("Listo: volvió lo que tenías antes.") if quitar() else "No hay ninguna puesta.")
    nombre = sys.argv[1]; m = cargar(nombre)
    quitar()
    CONF.mkdir(parents=True, exist_ok=True); ARCHIVO.touch()
    claves = {"modo", "pestanas.goteo", "inicio.ilustracion", "estilo.ascii", *getattr(m, "AJUSTES", {}), *getattr(m, "CAMBIA", ())}
    escribir(ANTES, "\n".join(["# " + "|".join(sorted(claves)), *(l for l in _leer(ARCHIVO).splitlines() if clave(l) in claves)]) + "\n")
    with open(CONF / "viva.log", "w") as log:
        p = subprocess.Popen([sys.executable, str(AQUI / "viva.py"), "--andar", nombre], stdin=subprocess.DEVNULL, stdout=log, stderr=log, start_new_session=True)
    escribir(PID, str(p.pid))
    time.sleep(1)
    if p.poll() is not None: quitar(); sys.exit("No arrancó:\n" + _leer(CONF / "viva.log"))
    print(f"Listo: «{nombre}» está andando. Para sacarla: sh poner.sh quitar")

if __name__ == "__main__": main()
