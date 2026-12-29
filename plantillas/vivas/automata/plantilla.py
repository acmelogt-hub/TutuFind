"""Autómata: un escritorio de 1 bit donde vive un mundo de celdas que avanza una generación por segundo; si se aburre, cae un visitante."""
from viva import *
from pixel import *
CADA = 1
AJUSTES = {"titulos.fuente": str(AQUI / "pixel.ttf"), "pestanas.lugar": "Arriba", "barra.forma": "Línea abajo", "interfaz.tamano": "Cómoda",
           "pagina.ancho_columna": "720", "estilo.ascii": "Sí", "pagina.imagenes": "En caracteres", "ascii.donde": "Solo las páginas", "ascii.color": "Un solo color", "ascii.tamano": "Chico", "rojo.uso": "#000000", "ascii.caracteres": " .:+%@#"}
CAMBIA = ("inicio.frase",)
N, B = 1, 2  # negro y blanco
AN, AL = 64, 46  # el mundo, en celdas
# nombre, nace con, sigue con, estados (2: vive o no; más: tarda en apagarse), cuánta vida al empezar
REGLAS = [("Vida", "3", "23", 2, .3), ("Oleaje", "34678", "234", 24, .3), ("Bichitos", "2", "23", 8, .2), ("Vida alta", "36", "23", 2, .3), ("Pradera", "34", "345", 6, .3),
          ("Cerebro", "2", "", 3, .16), ("Marea", "36", "012478", 18, .3), ("Peatones", "38", "23", 2, .3), ("Fogata", "23", "23", 8, .2), ("Lava", "45678", "12345", 8, .3)]
LINEALES = [90, 22, 126, 60, 150, 54, 18, 110, 102, 122, 105]
VISITAS = [("planeador", ".x.|..x|xxx"), ("bellota", ".x.....|...x...|xx..xxx"), ("pentominó", ".xx|xx.|.x."), ("nave", ".x..x|x....|x...x|xxxx."),
           ("terco", "......x.|xx......|.x...xxx"), ("pi", "xxx|x.x|x.x")]
# un azulejo de 4x4 puntos por estado: vivo, lleno; apagándose, cada vez menos trama
def azulejos(n): return [[bytes(N if c == 1 or c > 1 and .62 * (n - c) / max(1, n - 1.5) > (BAYER[y][x] * 64 // 4 + .5) / 16 else B for x in range(4)) for y in range(4)] if c else [bytes([B] * 4)] * 4 for c in range(n)]
DIAS, MESES = "lun mar mié jue vie sáb dom".split(), "ene feb mar abr may jun jul ago sep oct nov dic".split()

class Mundo:
    def __init__(self, dia):
        self.dia = dia; a = self.azar = random.Random(dia * 7919)
        self.nombre, nace, sigue, self.estados, lleno = REGLAS[dia % len(REGLAS)]
        self.rotulo = f"B{nace}/S{sigue}" + (f"/{self.estados}" if self.estados > 2 else "")
        self.nace, self.sigue = {int(c) for c in nace}, {int(c) for c in sigue}
        self.f = [[int(a.random() < lleno) for _ in range(AN)] for _ in range(AL)]; self.rastro = [[9] * AN for _ in range(AL)]
        self.gen = self.nacen = self.mueren = 0; self.viven = sum(map(sum, self.f)); self.serie = [self.viven]; self.quieto = 0
        self.lineal = LINEALES[dia % len(LINEALES)]; k = a.choice((23, 31, 47)); self.r = [i % k == 9 for i in range(1280)]
        self.renglones = [self.r]; self.visita = None
        self.azulejos = azulejos(self.estados); self.registro = [f"{self.nombre} {self.rotulo}", f"mundo de {AN}x{AL}", f"siembra: {self.viven}"]
        for _ in range(11): self.lineas()
    def lineas(self):
        r, k = self.renglones[0], self.lineal
        self.renglones = [[k >> (r[i - 1] * 4 + r[i] * 2 + r[(i + 1) % 1280]) & 1 for i in range(1280)], *self.renglones[:11]]
        if not 20 < sum(self.renglones[0]) < 1260: self.renglones[0] = self.r  # se apagó: otra vez la semilla
    def visitar(self):
        n, p = self.azar.choice(VISITAS); p = p.split("|"); x, y = self.azar.randrange(8, AN - 16), self.azar.randrange(6, AL - 10)
        for vez in range(4):  # llega con compañía
            if vez: x, y = (x + self.azar.randrange(-14, 15)) % AN, (y + self.azar.randrange(-12, 13)) % AL
            else: donde = x, y
            for j, l in enumerate(p):
                for i, c in enumerate(l): self.f[(y + j) % AL][(x + i) % AN] = int(c == "x")
        self.visita = (n, *donde, self.gen); self.quieto = 0
        self.registro.append(f"{self.gen:05d} ¡visita: {n}!")
    def paso(self):
        f, nuevo, nacen, mueren = self.f, [], 0, 0; na, si, es = self.nace, self.sigue, self.estados
        v = [[int(c == 1) for c in r] for r in f]
        for y in range(AL):
            s = [a + b + c for a, b, c in zip(v[y - 1], v[y], v[(y + 1) % AL])]; r = []
            for x, c in enumerate(f[y]):
                k = s[x - 1] + s[x] + s[(x + 1) % AN] - v[y][x]
                if c == 0:
                    if k in na: r.append(1); nacen += 1
                    else: r.append(0)
                elif c == 1:
                    if k in si: r.append(1)
                    else: r.append(2 % es); mueren += 1
                else: r.append((c + 1) % es)
            nuevo.append(r)
        self.f = nuevo; self.gen += 1; self.nacen, self.mueren = nacen, mueren
        self.rastro = [[0 if c else min(9, q + 1) for c, q in zip(r, t)] for r, t in zip(nuevo, self.rastro)]
        self.viven = sum(r.count(1) for r in nuevo); self.serie = [*self.serie[-199:], self.viven]
        self.quieto = self.quieto + 1 if len(self.serie) > 12 and self.serie[-1] == self.serie[-13] else 0
        self.registro = [*self.registro[-11:], f"{self.gen:05d} +{nacen:<3d} -{mueren}"]
        self.lineas()
        if self.quieto >= 20 or self.viven < 150 and self.gen - (self.visita[3] if self.visita else 0) > 40: self.visitar()

_m = None
_az = random.Random(1990)
_ruido = [bytes(_az.randrange(1, 255) for _ in range(256)) for _ in range(256)]

def _escritorio():
    """La trama del fondo, que se deshace hacia los bordes. Se calcula una sola vez."""
    l = Lienzo(440, 440, ["#000000", "#FFFFFF"])
    for y in range(440):
        for x in range(440):
            d = ((abs(x - 220) / 220) ** 3.2 + (abs(y - 220) / 220) ** 3.2)
            t = .5 if d < .62 else .5 * (1 - (d - .62) / .38)
            if t > BAYER[y & 7][x & 7]: l.f[y][x] = N
    return l
_fondo = None

def ventana(l, x, y, w, h, titulo, activa=False):
    """Sombra, doble borde y barra de título. Devuelve la esquina de adentro."""
    for j in range(y + 5, min(l.h, y + h + 5)):
        for i in range(x + 5, min(l.w, x + w + 5)):
            if i >= x + w or j >= y + h: l.f[j][i] = N
    l.rect(x, y, w, h, N); l.rect(x + 1, y + 1, w - 2, h - 2, B); l.rect(x + 2, y + 2, w - 4, h - 4, N); l.rect(x + 3, y + 19, w - 6, h - 22, B)
    if activa:
        l.rect(x + 7, y + 6, 9, 9, B); l.rect(x + 8, y + 7, 7, 7, N); l.rect(x + 10, y + 9, 3, 3, B)
        f = l.texto(x + 22, y + 4, titulo, B, "6x13B") + 5
        for j in range(5, 16, 2): l.rect(f, y + j, x + w - 7 - f, 1, B)
    else:
        l.rect(x + 3, y + 3, w - 6, 15, B); l.texto(x + 7, y + 4, titulo, N)
    return x + 3, y + 19

def v_mundo(l, x, y, m):
    x, y = ventana(l, x, y, AN * 4 + 23, AL * 4 + 42, f"{m.nombre} {m.rotulo}", True)
    for j, (r, t) in enumerate(zip(m.f, m.rastro)):
        for k in range(4): l.f[y + 2 + j * 4 + k][x + 2:x + 2 + AN * 4] = b"".join([m.azulejos[c][k] for c in r])
        if m.estados == 2:  # en los mundos de dos estados, un punto donde hubo vida hace poco
            for i, c in enumerate(r):
                if not c and t[i] < 6: l.f[y + 3 + j * 4][x + 3 + i * 4] = N
    # ascensor: el tamaño del cursor es la parte del mundo que está viva
    a, h = x + AN * 4 + 3, AL * 4 + 4
    l.rect(a, y, 1, h, N)
    for j in range(h):
        for i in range(1, 14): l.f[y + j][a + i] = N if i + j & 1 else B
    p = m.viven / (AN * AL); q = round(16 + (h - 48) * min(1, p * 1.6)); s = 15 + round((h - 30 - q) * (m.gen % 120) / 119)
    for yy, signo in ((y, 1), (y + h - 15, -1)):
        l.rect(a + 1, yy, 13, 15, B); l.rect(a, yy + (14 if signo > 0 else 0), 14, 1, N)
        for k in range(5): l.rect(a + 7 - k, yy + 7 + signo * (k - 2), 2 * k + 1, 1, N)
    l.rect(a + 1, y + s, 13, q, B); l.marco(a, y + s, 14, q, N)
    for k in range(3): l.rect(a + 4, y + s + q // 2 - 3 + k * 3, 7, 1, N)
    # pie: la población de los últimos tres minutos y pico
    l.rect(x, y + h, AN * 4 + 17, 1, N); t = max(m.serie) or 1; f = l.texto(x + 4, y + h + 2, f"viven {m.viven}", N, "6x13") + 8
    l.rect(f - 4, y + h, 1, 16, N)
    for i, v in enumerate(m.serie[-(x + AN * 4 + 14 - f):]): k = max(1, round(13 * v / t)); l.rect(f + i, y + h + 16 - k, 1, k, N)
    if m.visita and m.gen - m.visita[3] < 40:  # la flecha señala dónde cayó el último visitante
        X, Y = x + 2 + m.visita[1] * 4 + 14, y + 2 + m.visita[2] * 4 + 10
        flecha(l, X, Y)

def flecha(l, x, y):
    for g, c in ((1, B), (0, N)):
        for j in range(11):
            l.rect(x - g, y + j - g, (j + 1 if j < 8 else [5, 3, 2][j - 8]) + 2 * g, 1 + 2 * g, c)
        for j in range(5): l.rect(x + 3 + j // 2 - g, y + 9 + j - g, 2 + 2 * g, 1 + 2 * g, c)

def v_esferas(l, x, y, m):
    w, h = 214, 158; x, y = ventana(l, x, y, w, h, "Esferas"); w -= 6; h -= 22
    T = AN * AL; g = lambda v, a, b: a + (b - a) * min(1, math.sqrt(max(0, v)))
    R = [(84, 72, g(m.viven / T * 3.4, 12, 62)), (152, 48, g(m.nacen / T * 10, 6, 46)), (170, 102, g(m.mueren / T * 10, 5, 32))]
    for k in (1, 2, 0):
        cx, cy, r = R[k]; lx, ly = cx + r * .28, cy - r * .34
        for j in range(max(0, int(cy - r - 2)), min(h, int(cy + r + 3))):
            fila, ru = l.f[y + j], _ruido[j + k * 40]
            for i in range(max(0, int(cx - r - 2)), min(w, int(cx + r + 3))):
                d = math.hypot(i - cx, j - cy)
                if d > r + 2: continue
                s = math.hypot(i - lx, j - ly) / (r * 1.42)
                fila[x + i] = B if d > r or s ** .8 * 255 > ru[i] or s > .98 else N
        l.rect(x + round(lx) - 1, y + round(ly) - 1, 3, 3, B)
    for j, (n, v) in enumerate((("viven", m.viven), ("nacen", m.nacen), ("mueren", m.mueren))):
        l.rect(x + 3, y + 3 + j * 9, 5 * 11 + 3, 9, B); l.texto(x + 4, y + 4 + j * 9, f"{n:<7s}{v}", N, "5x8")

def v_registro(l, x, y, m):
    w, h = 176, 128; x, y = ventana(l, x, y, w, h, "Registro")
    for i, s in enumerate(m.registro[-8:]):
        Y = y + 1 + i * 13
        if "¡" in s: l.rect(x, Y, w - 6, 13, N); l.texto(x + 4, Y, s, B)
        else: l.texto(x + 4, Y, s, N)
    l.rect(x + 4 + len(m.registro[-1]) * 6 + 2, y + 1 + (len(m.registro[-8:]) - 1) * 13 + 1, 6, 11, N)

def v_hora(l, x, y, a):
    x, y = ventana(l, x, y, 142, 62, f"{DIAS[a.weekday()]} {a.day} {MESES[a.month - 1]} {a.year}")
    l.texto(x + 8, y + 6, f"{a.hour:02d}:{a.minute:02d}", N, "6x13B", 2); l.texto(x + 74, y + 17, f":{a.second:02d}", N)
    for i in range(12):  # los segundos, de a cinco
        X, Y = x + 113 + 13 * math.sin(i * math.tau / 12), y + 19 - 13 * math.cos(i * math.tau / 12); l.rect(round(X) - 1, round(Y) - 1, 3 if i <= a.second // 5 else 1, 3 if i <= a.second // 5 else 1, N)

def icono(l, x, y, m):
    """El goteo, en miniatura, con el número de su regla."""
    l.rect(x, y, 58, 62, N); l.rect(x + 1, y + 1, 56, 60, B); l.marco(x + 3, y + 3, 52, 40, N)
    for j, r in enumerate(m.renglones[:12]):
        for i in range(16):
            if r[90 + i]: l.rect(x + 5 + i * 3, y + 5 + j * 3, 3, 3, N)
    s = f"regla {m.lineal}"; l.texto(x + 29 - len(s) * 5 // 2, y + 48, s, N, "5x8")

# quién va dónde, según la franja del día; el orden es de atrás para adelante
ACOMODOS = [{"registro": (4, 290), "mundo": (18, 30), "hora": (286, 6), "esferas": (212, 250), "icono": (352, 92)},
            {"registro": (246, 6), "hora": (14, 14), "icono": (30, 366), "mundo": (148, 92), "esferas": (6, 226)},
            {"icono": (40, 354), "hora": (16, 14), "esferas": (216, 6), "registro": (252, 306), "mundo": (92, 108)},
            {"registro": (8, 4), "icono": (24, 146), "hora": (20, 362), "esferas": (218, 18), "mundo": (112, 138)}]

def colgar(m):
    g = Lienzo(3840, 36, ["#000000", "#FFFFFF"]); a = random.Random(m.dia); i = 92
    while i < 1270:
        w = a.choice((5, 9, 13, 17, 21, 25)); alto = min(12, 2 + w // 2 + a.randrange(3)); c = (w - 1) / 2
        g.rect(i * 3, 0, w * 3, 2, N)
        arriba = set(range(w))
        for j in range(alto):  # cada celda cuelga de otra: nada queda flotando
            arriba = {k for k in range(w) if abs(k - c) <= c * (1 - (j / alto) ** 1.5) + .3 and m.renglones[j][(i + k) % 1280] and arriba & {k - 1, k, k + 1}}
            for k in arriba: g.rect((i + k) * 3, j * 3, 3, 3, N)
        i += w + 2 + a.randrange(6)
    return g.png()

def cuadro(e):
    global _m, _fondo
    dia = e.ahora.date().toordinal()
    if _m is None or _m.dia != dia: _m = Mundo(dia)
    else: _m.paso()
    if _fondo is None: _fondo = _escritorio()
    l = Lienzo(440, 440, ["#000000", "#FFFFFF"]); l.f = [bytearray(f) for f in _fondo.f]
    pintar = {"hora": lambda x, y: v_hora(l, x, y, e.ahora), "registro": lambda x, y: v_registro(l, x, y, _m), "mundo": lambda x, y: v_mundo(l, x, y, _m),
              "esferas": lambda x, y: v_esferas(l, x, y, _m), "icono": lambda x, y: icono(l, x, y, _m)}
    for q, (x, y) in ACOMODOS[int(e.hora // 6) % 4].items(): pintar[q](x, y)
    return {"tema": ("#FFFFFF", "#000000", "#4A4A4A", "#000000"), "goteo": colgar(_m), "dibujo": l.png(),
            "ajustes": {"inicio.frase": f"Generación {_m.gen}: viven {_m.viven}"}}
