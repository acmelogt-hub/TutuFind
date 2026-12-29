"""Tablero: tu PC entera sobre un escritorio de ventanitas, con cañerías que crecen y un gato que controla el procesador."""
import random
from viva import *
from pixel import *
CADA = 1
AJUSTES = {"pestanas.lugar": "Arriba", "barra.forma": "Caja", "titulos.fuente": "AQUI/../pixel.ttf", "pagina.ancho_columna": "720"}
CAMBIA = ("inicio.frase",)
DIAS = "lunes martes miércoles jueves viernes sábado domingo".split()
MESES = "enero febrero marzo abril mayo junio julio agosto septiembre octubre noviembre diciembre".split()
#        fondo      tinta      gris       acento     hoja       ocre       turquesa   ladrillo   rosa       verde      sobre ocre
DIA   = ("#F1E3B8", "#241F18", "#695D43", "#1C6A66", "#FBF3D9", "#E09F1F", "#2A8C86", "#B23A20", "#D98A6A", "#8A8420", "#241F18")
NOCHE = ("#1B1A17", "#F0E3C0", "#A99E82", "#7DB8AC", "#262420", "#E2A44A", "#6FB0A5", "#D8583C", "#C98A8E", "#A7A552", "#1B1A17")
FO, TI, GR, AC, HO, OC, TU, LA, RO, VE, SO, NEG, FAN, OJO, BOR = range(1, 16); SOM = 16  # y desde ahí, 8 pasos de sombra
W, H = 456, 440

def paleta(p, noche):
    return [*p, "#0E0D0B" if noche else p[1], mezcla(p[4], p[1], .07), "#F2C14E", mezcla(p[4], p[1], .45) if noche else p[4], *(mezcla(p[0], "#000000" if noche else "#6B4E12", .06 + i * (.09 if noche else .055)) for i in range(8))]

# ---- ventanas

def rotulo(l, x, y, s, c):
    for i, q in enumerate(s): l.texto(x + i * 7, y, q, c)

def ventana(l, x, y, w, h, titulo="", der="", doble=False, fondo=HO, cinta=None):
    for i in range(8): k = 7 - i; l.rect(x - k + 1, y - k + 8 + abs(k // 3), w + 2 * k - 2, h + 2 * k - 6, SOM + i)
    l.rect(x + 1, y, w - 2, h, TI); l.rect(x, y + 1, w, h - 2, TI)
    l.rect(x + 1, y + 1, w - 2, h - 2, fondo)
    if doble: l.rect(x + 2, y + 2, w - 4, h - 4, TI); l.rect(x + 4, y + 4, w - 8, h - 8, fondo); l.marco(x + 7, y + 11, w - 14, h - 18, TI)
    if titulo:  # el título corta el marco, como en las terminales
        ty = y + 5
        if doble: l.rect(x + 14, ty, len(titulo) * 7 + 7, 13, fondo)
        rotulo(l, x + (18 if doble else 11), ty, titulo, TI)
        if der:
            a = ancho(der); l.rect(x + w - a - 22, ty, a + 8, 13, fondo) if doble else None
            l.texto(x + w - a - (18 if doble else 11), ty, der, GR)

def coma(v, d=1): return f"{v:.{d}f}".replace(".", ",")
def peso(mb): return f"{coma(mb / 1024)} GB" if mb >= 1000 else f"{mb} MB"
def tasa(b): return (coma(b / 1048576), "MB/s") if b >= 1048576 else (str(int(b / 1024)), "KB/s")

# ---- números de siete barras

SEG = {"0": "abcdef", "1": "bc", "2": "abged", "3": "abgcd", "4": "fgbc", "5": "afgcd", "6": "afgedc", "7": "abc", "8": "abcdefg", "9": "abcdfg"}
def digito(l, x, y, q, c, apagado=0, w=46, h=74, g=11):
    """Cada barra se pinta fila por fila, con las puntas a 45 grados y dos puntos de aire entre barras."""
    m = h // 2
    for s in "abcdefg":
        t = c if s in SEG[q] else apagado
        if not t: continue
        for k in range(g):
            if s == "a": l.rect(x + k + 1, y + k, w - 2 * k - 2, 1, t)
            elif s == "d": l.rect(x + k + 1, y + h - 1 - k, w - 2 * k - 2, 1, t)
            elif s == "g": d = abs(k - g // 2) + g // 2 + 2; l.rect(x + d, y + m - g // 2 + k, w - 2 * d, 1, t)
            else:
                xx = x + (k if s in "fe" else w - 1 - k); d = max(0, k - g // 2)
                l.rect(xx, y + k + 2, 1, m - 2 * 0 - k - 3 - d, t) if s in "fb" else l.rect(xx, y + m + 1 + d, 1, h - m - k - 3 - d, t)

# ---- cañerías: cada una sigue derecho mientras puede, dobla cuando quiere, y si cruza a otra pasa por abajo

class Canos:
    CW, CH, P = 27, 29, 6  # celdas y puntos por celda
    def __init__(self, semilla): self.r = random.Random(semilla); self.quieto = 0; self.t = 0; self.vaciar()
    def vaciar(self): self.uso = {}; self.f = []; self.v = [None] * 5; self.lleno = False
    def libre(self, x, y): return 0 <= x < self.CW and 0 <= y < self.CH and (x, y) not in self.uso
    def nueva(self):
        lib = [(x, y) for x in range(self.CW) for y in range(self.CH) if (x, y) not in self.uso and sum(self.libre(x + a, y + b) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))) >= 2]
        if len(lib) < self.CW * self.CH * .13: return None
        borde = [q for q in lib if q[0] in (0, self.CW - 1) or q[1] in (0, self.CH - 1)]
        x, y = self.r.choice(borde or lib); d = self.r.choice([(1, 0), (-1, 0), (0, 1), (0, -1)])
        self.uso[x, y] = None; self.t += 1; return [x, y, d, (TU, OC, LA, TI, TU, RO, VE)[self.t % 7], self.r.randint(5, 16), True]
    def paso(self):
        if self.lleno:
            self.quieto += 1
            if self.quieto > 8: self.quieto = 0; self.vaciar()
            return
        vivas = 0
        for i, c in enumerate(self.v):
            if not c: c = self.v[i] = self.nueva()
            if not c: continue
            vivas += 1
            for _ in range(4):
                x, y, d, col, recto, _ = c
                gira = [(d[1], d[0]), (-d[1], -d[0])]; self.r.shuffle(gira)
                for e in ([d, *gira] if recto > 0 else [*gira, d]):
                    n = 1  # cuántas celdas avanza: más de una si pasa por abajo de otras
                    while self.uso.get((x + e[0] * n, y + e[1] * n)) == ("v" if e[0] else "h") and n < (3 if c[5] else 1): n += 1
                    if self.libre(x + e[0] * n, y + e[1] * n): break
                else: self.v[i] = None; break
                if e != d: recto = self.r.randint(3, 14)
                self.f.append((x, y, e, n, col)); self.uso[x, y] = (("h" if e[0] else "v") if e == d else "x")
                x, y = x + e[0] * n, y + e[1] * n; self.uso[x, y] = "x"; self.v[i] = c = [x, y, e, col, recto - n, n == 1]
        self.lleno = not vivas
    def dibujar(self, l, x0, y0):
        P = self.P; c = lambda v: v * P + 2
        for x, y, (a, b), n, col in self.f:
            if n == 1: l.rect(x0 + c(x) + min(0, a) * P, y0 + c(y) + min(0, b) * P, 2 + abs(a) * P, 2 + abs(b) * P, col)
            else:  # el cruce: se corta dos puntos antes y sigue dos después
                for k in (0, n):
                    s = 1 if k == 0 else -1; lx, ly = x0 + c(x + a * k), y0 + c(y + b * k)
                    l.rect(lx - (2 if a * s < 0 else 0), ly - (2 if b * s < 0 else 0), 2 + abs(a) * 2, 2 + abs(b) * 2, col)
        for v in self.v:
            if v: l.rect(x0 + c(v[0]) - 1, y0 + c(v[1]) - 1, 4, 4, v[3])

# ---- el gato: duerme con la PC tranquila, mira cuando trabaja

def gato(destino, x0, y0, cpu, n):
    """`x0, y0`: donde apoya la panza. Va en un lienzo aparte para ponerle borde: se lee igual sobre las cañerías que de noche."""
    l, x, y, C, despierto = Lienzo(90, 100, []), 28, 60, NEG, cpu > .35
    if despierto:  # sentado, de frente
        l.disco(x + 24, y - 13, 13, C); l.rect(x + 11, y - 13, 27, 13, C); l.disco(x + 24, y - 32, 11, C)
        l.poligono([(x + 13, y - 33), (x + 13, y - 48), (x + 24, y - 40)], C); l.poligono([(x + 35, y - 33), (x + 35, y - 48), (x + 24, y - 40)], C)
        mira = (0, 1, 1, 0, -1, -1)[n % 6]; r = 3 if cpu > .7 else 2
        if n % 7 == 6: l.rect(x + 17, y - 32, 5, 1, OJO); l.rect(x + 27, y - 32, 5, 1, OJO)
        else:
            for ex in (19, 29): l.disco(x + ex, y - 32, r + 1, OJO); l.rect(x + ex + mira, y - 33 - (r > 2), 2, 3 + (r > 2), C)
        l.rect(x + 23, y - 27, 3, 1, RO); l.rect(x + 24, y - 26, 1, 1, RO)
        for s in (-1, 1): l.linea(x + 24 + s * 8, y - 26, x + 24 + s * 15, y - 28, GR); l.linea(x + 24 + s * 8, y - 24, x + 24 + s * 15, y - 23, GR)
        l.rect(x + 24, y - 9, 1, 9, SOM + 7)
        puntas = [(x + 38, y - 3), (x + 46, y - 3), (x + 51, y + 4), (x + 50 - n % 2 * 4, y + 15), (x + 53 - n % 2 * 8, y + 22)]  # la cola cuelga por delante de la ventana
    else:
        l.disco(x + 34, y - 9, 11, C); l.disco(x + 26, y - 8, 9, C); l.rect(x + 8, y - 8, 36, 8, C); l.disco(x + 11, y - 9, 8, C)
        l.poligono([(x + 4, y - 11), (x + 3, y - 21), (x + 11, y - 16)], C); l.poligono([(x + 11, y - 16), (x + 18, y - 21), (x + 19, y - 10)], C)
        for ex in (6, 13): l.rect(x + ex, y - 9, 1, 1, OJO); l.rect(x + ex + 1, y - 8, 3, 1, OJO); l.rect(x + ex + 4, y - 9, 1, 1, OJO)
        puntas = [(x + 43, y - 4), (x + 50, y - 1), (x + 51, y + 10), (x + 48 - n // 2 % 2 * 2, y + 18)]
        z = n % 4
        for i in range(min(z, 3)): l.texto(x - 6 - i * 8, y - 26 - i * 9, "z", TI if i == z - 1 else GR, "6x13")
    for a, b in zip(puntas, puntas[1:]): l.linea(*a, *b, C, 4)
    for j in range(100):
        for i in range(90):
            c = l.f[j][i]
            if not c and any(l.f[v][u] == C for u, v in ((i - 1, j), (min(89, i + 1), j), (i, j - 1), (i, min(99, j + 1)))): c = BOR
            if c: destino.punto(x0 - 28 + i, y0 - 60 + j, c)

# ---- lo que cuelga de la barra: cañerías con codos y canillas que gotean

_goteo = {}
def cuelgan(p, b, moja, fase):
    k = (p[0], moja, fase)
    if k in _goteo: return _goteo[k]
    r = random.Random(7); l = Lienzo(3840, 36, [b, p[5], p[6], p[7], p[8], p[1], mezcla(p[6], "#FFFFFF", .5), p[2]])
    x = 272
    i = 0
    def tubo(x, y, w, h, c): l.rect(x, y, w, h, c)
    while x < 3800:
        c = (2, 3, 4, 5)[(i * 3 + i // 4) % 4]; t = i % 5; L = r.randint(8, 13)
        if t == 0:  # baja, dobla y vuelve a bajar
            w = r.randint(18, 40); tubo(x + 1, 0, 4, L, 1); tubo(x + 1, L, 4, 4, c); tubo(x + 1, L + 3, w, 4, c); tubo(x + w - 3, L + 3, 4, 10, c); l.rect(x, L - 1, 6, 2, 6); l.rect(x + w - 5, L + 12, 8, 3, 6); boca = x + w - 1; by = L + 16; fin = x + w + 3
        elif t == 1:  # caño corto con tapa
            tubo(x + 1, 0, 4, L + 6, 1); l.rect(x, L + 5, 6, 3, c); fin = x + 6; boca = None
        elif t == 2:  # canilla
            tubo(x + 6, 0, 4, 7, 1); l.rect(x + 4, 6, 8, 2, 6); tubo(x + 6, 8, 4, 5, c); tubo(x + 6, 11, 14, 4, c); tubo(x + 16, 11, 4, 8, c); l.rect(x, 11, 4, 4, 6); l.rect(x + 4, 12, 2, 2, 6); l.rect(x + 15, 18, 6, 2, 6); boca = x + 18; by = 21; fin = x + 21
        elif t == 3:  # manómetro
            tubo(x + 6, 0, 4, 8, 1); l.disco(x + 8, 16, 8, 6); l.disco(x + 8, 16, 6, 7); l.linea(x + 8, 16, x + 8 + (3 if moja else -3), 13, 4, 2); fin = x + 17; boca = None
        else:  # la U
            w = r.randint(22, 46); d = L + r.randint(4, 12); tubo(x + 1, 0, 4, d, 1); tubo(x + w - 5, 0, 4, d, 1); tubo(x + 1, d - 4, w - 2, 4, c); l.rect(x, d - 9, 6, 2, 6); l.rect(x + w - 6, d - 9, 6, 2, 6); fin = x + w; boca = None
        if boca and moja > i % 3:
            y = by + (fase + i) % 4 * 3
            if y < 34: l.rect(boca - 1, y, 2, 3, 3)
        x = fin + r.choice((7, 11, 16, 24)); i += 1
    if len(_goteo) > 40: _goteo.clear()
    _goteo[k] = l.png(); return _goteo[k]

_hist, _canos = [], []

def cuadro(e):
    a = e.ahora; noche = not 7 <= e.hora < 19.5; p = NOCHE if noche else DIA
    cpu = min(1, max(0, e.cpu)); mem = min(1, max(0, e.memoria))
    if not _canos:
        _canos.append(Canos(a.toordinal()))
        for _ in range(11): _canos[0].paso()
    _canos[0].paso(); _hist.append(cpu); del _hist[:-49]
    l = Lienzo(W, H, paleta(p, noche))

    # hora
    x, y, w, h = 172, 6, 276, 118
    ventana(l, x, y, w, h)
    c = VE if not noche else OC
    hm = f"{a.hour:02d}{a.minute:02d}"
    for i, q in enumerate(hm): digito(l, x + 18 + i * 57 + (i > 1) * 22, y + 13, q, c, FAN)
    for yy in (33, 60): l.rect(x + 134, y + yy, 9, 9, c)
    l.rect(x + 1, y + 97, w - 2, 1, TI)
    for i in range(60): l.rect(x + 19 + i * 4, y + 101, 2, 3 if i % 5 else 5, TI if i <= a.second else FAN)

    # fecha y memoria, sin ventana: la jerarquía la hace el tamaño
    f = str(a.day); rotulo(l, 4, 0, DIAS[a.weekday()], LA); l.texto(1, 6, f, TI, "6x13", 4); l.texto(5 + ancho(f, "6x13", 4), 39, MESES[a.month - 1], GR, "6x13")
    rotulo(l, 4, 66, "memoria", TI); s = f"{mem * 100:.0f}%"; l.texto(148 - ancho(s), 66, s, TI)
    for i in range(18): l.rect(4 + i * 8, 82, 6, 14, (LA if i > 14 else OC if i > 10 else TU) if i < round(mem * 18) else FAN if noche else SOM + 1)
    l.texto(4, 101, f"{coma(mem * e.giga)} de {coma(e.giga)} GB", GR)

    # programas
    x, y, w, h = 8, 130, 254, 206
    grupos = {}
    for n, mb in e.procesos: grupos[n] = grupos.get(n, 0) + mb
    filas = sorted(grupos.items(), key=lambda q: (-q[1], q[0]))[:12]; tope = max((m for _, m in filas), default=1) or 1
    ventana(l, x, y, w, h, "programas", f"{len(grupos)} abiertos", doble=True)
    for i, (n, mb) in enumerate(filas):
        yy = y + 25 + i * 14
        if yy > y + h - 40: break
        if i == 0: l.rect(x + 11, yy - 1, w - 22, 14, OC)
        t = SO if i == 0 else TI
        l.texto(x + 16, yy, n[:16], t)
        s = peso(mb); l.texto(x + w - 18 - ancho(s), yy, s, t, "6x13B" if i == 0 else "6x13")
        if i:
            for k in range(max(1, round(mb / tope * 14))): l.rect(x + 126 + k * 4, yy + 4, 3, 5, TU if i < 4 else GR)

    # cañerías
    x, y, w, h = 276, 140, 172, 184
    ventana(l, x, y, w, h); _canos[0].dibujar(l, x + 6, y + 6)

    # bajada
    x, y, w, h = 8, 352, 116, 78
    ventana(l, x, y, w, h, fondo=LA)
    cl = FO if noche else HO; v, u = tasa(e.bajada)
    rotulo(l, x + 11, y + 5, "bajada", cl); l.texto(x + 11, y + 60, u, cl); xx = x + 11
    for q in v:
        if q == ",": l.rect(xx, y + 51, 4, 4, cl); l.rect(xx + 2, y + 55, 2, 2, cl); xx += 8
        else: digito(l, xx, y + 21, q, cl, w=19, h=34, g=4); xx += 23
    for i in range(3): yy = y + 8 + (e.n % 3 + i * 3) % 9 if e.bajada > 20000 else y + 11 + i * 3; l.rect(x + w - 22 + i * 2, yy - i, 9 - i * 4, 2, cl)

    # procesador
    x, y, w, h = 142, 322, 306, 108
    ventana(l, x, y, w, h, "procesador")
    l.texto(x + 92, y + 5, f"{cpu * 100:.0f}%", GR)
    for v in (27, 64): [l.rect(x + 7 + i * 6, y + v, 2, 1, GR) for i in range(49)]
    for i in range(49):
        q = _hist[i - 49 + len(_hist)] if i >= 49 - len(_hist) else 0
        z = max(2, round(q * 74)); l.rect(x + 7 + i * 6, y + h - 7 - z, 5, z, LA if i == 48 else TI)
    gato(l, x + 236, y, cpu, e.n)

    b = barra(p[3]); moja = 0 if e.bajada < 5000 else 1 if e.bajada < 3e5 else 2 if e.bajada < 2e6 else 3
    hh = f"{a.hour}:{a.minute:02d}"
    if cpu > .85: frase = f"{hh}. El procesador va al {cpu * 100:.0f}%"
    elif mem > .85: frase = f"{hh}. Quedan {coma((1 - mem) * e.giga)} GB de memoria"
    elif filas: frase = f"{hh}. {filas[0][0]}: {peso(filas[0][1])}"
    else: frase = f"{hh}. Quedan {coma((1 - mem) * e.giga)} GB de memoria"
    return {"tema": p[:4], "goteo": cuelgan(p, b, moja, e.n % 4 if moja else 0), "dibujo": l.png(), "ajustes": {"inicio.frase": frase}}
