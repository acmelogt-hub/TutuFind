"""Vela: un reloj de cera que se gasta de 7 a 24; su llama ilumina la mesa de verdad y las sombras crecen cuando baja."""
from viva import *
from pixel import *
CADA = 1
AJUSTES = {"titulos.fuente": "Instrument", "pestanas.lugar": "Arriba", "barra.forma": "Línea abajo", "gota.cae": "No"}
CAMBIA = ("inicio.frase", "pagina.ancho_columna")

W, H = 456, 440
X0, Y0, INCL, PARED = 226, 356, .32, 230      # pie de la vela en pantalla, cuánto se achata el fondo, y a qué distancia está la pared
RX, PASO = 216, 13                            # radio de la mesa; altura de cera que se quema por hora
DIA = ("#F3E5C8", "#21150B", "#6C5337", "#A3430C")
NOCHE = (("#24170D", "#F8E8C8", "#BFA37C", "#F2A93B"), ("#0F0A06", "#F3DDB4", "#AC8F68", "#F08A24"))
APAGADA = ("#101114", "#DDDAD0", "#9A968C", "#C9B48A")
R_ = random.Random(1984); RUIDO = [R_.random() for _ in range(8191)]

# ---- los objetos de la mesa: cada uno es un cuerpo torneado (radio según la altura) o un bulto, en x, altura, fondo
def suave(pts, y):
    for (a, r), (b, s) in zip(pts, pts[1:]):
        if a <= y <= b: f = (y - a) / (b - a or 1); f = f * f * (3 - 2 * f); return r + (s - r) * f
    return 0
PEZ = [(14, 5), (24, 13), (48, 21), (74, 21), (92, 15), (104, 9), (110, 7)]
HUEVO = [(17, 13), (26, 19), (35, 20), (48, 14), (56, 7), (60, .5)]
COPA = [(0, 15), (3, 13), (6, 4), (13, 5), (17, 13), (22, 18), (26, 20)]
def torneado(perfil, tono):
    """[(dx, altura, nx, ny, nz, tono)] de los puntos que se ven."""
    s = []
    for y in range(int(perfil[0][0]), int(perfil[-1][0]) + 1):
        r = suave(perfil, y); k = suave(perfil, min(y + 1, perfil[-1][0])) - suave(perfil, max(y - 1, perfil[0][0]))
        for x in range(-round(r), round(r) + 1):
            u = max(-1, min(1, x / (r + .01))); z = math.sqrt(1 - u * u); m = math.hypot(1, k / 2); s.append((x, y, u / m, -k / 2 / m, z / m, tono(x, y) if callable(tono) else tono))
    return s
def bola(cx, cy, r, tono, ex=1):
    s = []
    for y in range(-r, r + 1):
        for x in range(-int(r * ex), int(r * ex) + 1):
            q = (x / r / ex) ** 2 + (y / r) ** 2
            if q <= 1: s.append((cx + x, cy + y, x / r / ex, y / r, math.sqrt(1 - q), tono))
    return s
def plano(p, tono, n=(0, .3, .95)):
    l = Lienzo(200, 160, ["#000000"]); l.poligono([(x + 100, 150 - y) for x, y in p], 1)
    return [(i - 100, 150 - j, *n, tono) for j, f in enumerate(l.f) for i, c in enumerate(f) if c]
def trazo(p, g, tono):
    s = {}
    for (a, b), (c, d) in zip(p, p[1:]):
        n = int(max(abs(c - a), abs(d - b))) * 2 or 1
        for i in range(n + 1):
            x, y = a + (c - a) * i / n, b + (d - b) * i / n
            for u in range(-g, g + 1):
                for v in range(-g, g + 1):
                    if u * u + v * v <= g * g + .5: s[round(x) + u, round(y) + v] = u / (g + .5), v / (g + .5)
    return [(x, y, u, v, math.sqrt(max(.1, 1 - u * u - v * v)), tono) for (x, y), (u, v) in s.items()]
def arco(cx, cy, r, a, b, ry=None, n=24): return [(cx + r * math.cos(a + (b - a) * i / n), cy + (ry or r) * math.sin(a + (b - a) * i / n)) for i in range(n + 1)]

def escamas(x, y): return .35 if y > 98 else .55 if 26 < y < 84 and ((x + (y // 8 % 2) * 5) % 10 - 5) ** 2 + (y % 8) ** 2 < 14 and (x + (y // 8 % 2) * 5) % 10 != 5 else 1.05
def pez():
    s = plano([(-5, 14), (-24, -1), (-9, 3), (0, 8), (9, 3), (24, -1), (5, 14)], .9) + plano([(16, 40), (36, 32), (32, 50), (35, 66), (18, 72)], .8, (.4, .2, .9)) + plano([(-16, 44), (-30, 40), (-18, 60)], .8, (-.4, .2, .9))
    s += torneado(PEZ, escamas)
    s += bola(0, 109, 9, 1.1, 1.05) + [(x, y, 0, 0, 1, 0) for x, y, *_ in bola(0, 110, 5, 0, 1.2)]           # la boca abierta
    s += [(x, y, u, v, w, 9) for x, y, u, v, w, _ in bola(-8, 88, 8, 1)] + [(x, y, 0, 0, 1, 0) for x, y, *_ in bola(-7, 89, 3, 1)]   # el ojo
    s += [(x, y, u, v, w, 9) for x, y, u, v, w, _ in bola(10, 87, 6, 1)] + [(x, y, 0, 0, 1, 0) for x, y, *_ in bola(10, 88, 2, 1)]
    return s
def tetera():
    s = trazo(arco(32, 50, 17, -1.9, 1.9, 20), 3, .9)                                                       # asa
    s += plano([(-24, 38), (-46, 60), (-55, 64), (-51, 71), (-42, 68), (-22, 58)], 1, (-.4, .4, .8))          # pico
    for d in (-13, 12):                                                                                       # patas de gallina
        s += trazo([(d, 24), (d + 4, 13), (d, 2)], 1, 1.2) + trazo([(d - 9, 0), (d, 2), (d - 2, -3)], 1, 1.2) + trazo([(d, 2), (d + 8, -1)], 1, 1.2)
    s += bola(0, 47, 27, 1, 1.18) + [(x, y, u, v, w, .3) for x, y, u, v, w, _ in trazo(arco(0, 60, 27, 3.3, 6.12, 7), 1, 1)]
    s += bola(0, 74, 8, .95, 2) + bola(0, 85, 5, 1.1)
    s += [(x, y, u, v, w, .12) for x, y, u, v, w, t in bola(0, 47, 27, 1, 1.18) if abs((x + y) % 14 - 7) + abs((x - y) % 14 - 7) < 3 and 30 < y < 56]
    return s
def huevo():
    s = torneado(COPA, lambda x, y: .4 if y in (20, 21) else .9) + torneado(HUEVO, lambda x, y: 9 if abs(x) < 15 and 32 < y < 52 else 1.15)
    m = trazo([(0, 38), (-5, 40), (-10, 37), (-15, 40), (-19, 45)], 1, 0) + trazo([(0, 38), (5, 40), (10, 37), (15, 40), (19, 45)], 1, 0) + trazo([(-8, 38), (-4, 39), (4, 39), (8, 38)], 2, 0)
    return s + [(x, y, 0, 0, 1, 0) for x, y, *_ in m + trazo([(-8, 50), (-3, 48)], 0, 0) + trazo([(3, 48), (8, 50)], 0, 0) + bola(-5, 45, 1, 0) + bola(5, 45, 1, 0)]
def aceituna(): return trazo([(6, 18), (26, 50)], 1, 1.2) + bola(0, 14, 14, .8, 1.25) + [(x, y, 0, 0, 1, 0) for x, y, *_ in bola(-9, 15, 3, 1)]
def contorno(s):
    """El borde de un objeto, visto de frente: de ahí sale la sombra."""
    f = {}
    for x, y, *_ in s: a, b = f.get(y, (x, x)); f[y] = min(a, x), max(b, x)
    ys = sorted(f)[::2]
    return [(f[y][0] - 1, max(0, y)) for y in ys] + [(f[y][1] + 1, max(0, y)) for y in ys[::-1]]
COSAS = [(x, z, s, contorno(s)) for x, z, s in ((-68, -96, pez()), (82, -112, tetera()), (-116, 88, huevo()), (104, 104, aceituna()))]  # x y fondo, medidos desde la vela

def pantalla(x, y, z): return X0 + x, Y0 + z * INCL - y
EN_MESA = [[None] * W for _ in range(H)]      # dónde se ve la mesa: su fondo z
for j in range(H):
    z = (j - Y0) / INCL
    if abs(z) < RX:
        m = math.sqrt(RX * RX - z * z)
        for i in range(max(0, round(X0 - m)), min(W, round(X0 + m))): EN_MESA[j][i] = z
BORDE = [(i, round(Y0 + math.sqrt(max(0, 1 - ((i - X0) / RX) ** 2)) * RX * INCL)) for i in range(max(0, X0 - RX), min(W, X0 + RX))]
BRILLO = [bytes(min(255, int(255 * 1.05 / (1 + (x * x + (y * 1.0) ** 2) / 19000) ** 1.75)) for x in range(-W, W)) for y in range(0, H + 200)]  # la luz en la pared, para correrla sin volver a calcular
PAPEL = [bytes(0 if (i // 19 % 2 == 0 and abs((i % 19) - 9) + abs((j + i // 38 * 11) % 30 - 15) in (4, 5)) or i % 38 in (28,) else 255 for i in range(W)) for j in range(H)]

# el papel de la pared, y cómo se pierde la luz hacia los bordes del cuadro (para que no se note un rectángulo)
PARED_ = [[(1 if PAPEL[j][i] else .62) * max(0, min(1, (1 - (abs(i - 228) / 232) ** 5) * (1 - (max(0, 150 - j) / 152) ** 4) * 1.6)) for i in range(W)] for j in range(H)]

def sombras(alto, vaiven, luna=None):
    """Máscaras de sombra en la pared y en la mesa, proyectadas desde la llama (o desde la ventana)."""
    pared, mesa = Lienzo(W, H, ["#000000"]), Lienzo(W, H, ["#000000"])
    F = (vaiven, alto + 14, 0)
    for ox, oz, _, borde in COSAS + [(0, 0, None, [(-20, 0), (-20, luna or 0), (20, luna or 0), (20, 0)])] * (luna is not None):
        p, q = [], []
        for dx, y in borde:
            if luna is None:
                L = math.hypot(ox, oz) or 1; ux, uz = -oz / L, ox / L      # de costado respecto de la luz
                if ux < 0: ux, uz = -ux, -uz
                x, z = ox + dx * ux, oz + dx * uz
                t = F[1] / (F[1] - y) if F[1] - y > F[1] / 14 else 14
                p.append(pantalla(F[0] + (x - F[0]) * t, 0, z * t))
                if oz < 0: t = PARED / -oz; q.append(pantalla(F[0] + (ox + dx - F[0]) * t, F[1] + (y - F[1]) * t, -PARED))
            else: p.append(pantalla(ox + dx + y * .9, 0, oz - y * .35))
        mesa.poligono(p, 1)
        if q: pared.poligono(q, 1)
    return pared, mesa

def escena(alto, vaiven, dia, luna, hora):
    """Los tonos de la pared y la mesa (0 a 255) y los puntos ya tramados de los objetos. Solo se rehace cuando la vela baja un punto."""
    ap = alto is None
    pared, mesa = sombras(alto or 0, vaiven, 6 if ap else None)
    h = (alto or 0) + 14
    fx, fy = X0 + vaiven, Y0 - PARED * INCL - h
    base, tonos = Y0 - 60, []
    corr = (hora / 7 - .5) * 150 if ap else 0
    claro = .3 + .7 * luna
    for j in range(H):
        f = bytearray(W); m, P, S, Q = EN_MESA[j], PAPEL[j], pared.f[j], mesa.f[j]
        if ap:
            v = j - 40
            if 0 < v < 210 and v % 104 > 7:      # la ventana que la luna dibuja en la pared
                a = int(X0 - 100 + corr + v * .28)
                for k in (0, 74):
                    for i in range(max(0, a + k), min(W, a + k + 66)): f[i] = int((118 if P[i] else 60) * claro)
        elif j < base + 44:
            B = BRILLO[abs(int(j - fy))]; o = W - fx; b = B[o:o + W]; k = 1 if j < base else max(0, 1 - (j - base) / 44)
            if dia: f = bytearray([max(0, 255 - int(v * k * 1.1)) if s else 255 for v, s in zip(b, S)])
            else: f = bytearray([int(v * k * (p * .1 if s else p)) for v, s, p in zip(b, S, PARED_[j])])
        elif dia: f = bytearray(b"\xff" * W)
        z = (j - Y0) / INCL
        if abs(z) < RX:
            n = math.sqrt(RX * RX - z * z); a, c = max(0, round(X0 - n)), min(W, round(X0 + n))
            if ap: f[a:c] = bytes(int((16 if Q[i] else 44 + (i * 7 + j * 3) % 11) * claro) for i in range(a, c))
            else:
                R2 = (74 + h * .7) ** 2; r = [250 / (1 + ((i - fx) ** 2 + z * z) / R2) ** 1.25 for i in range(a, c)]   # baja: charco de luz chico; alta: toda la mesa
                veta = 1 if int(z + 300) % 43 > 1 else .55                                                               # las tablas de la madera
                if dia: f[a:c] = bytes(int(40 + v * .1) if Q[i] else int((150 + v * .4) * (veta * .5 + .5)) for i, v in zip(range(a, c), r))
                else: f[a:c] = bytes(int(v * (.06 if Q[i] else veta)) for i, v in zip(range(a, c), r))
        tonos.append(bytes(f))
    puntos = {}
    for ox, oz, s, _ in COSAS:
        for dx, y, nx, ny, nz, t in s:
            i, j = round(X0 + ox + dx), round(Y0 + oz * INCL - y)
            if not (0 <= i < W and 0 <= j < H): continue
            if t == 0: puntos[i, j] = 2; continue
            if ap: v = max(0, -.75 * nx + .5 * ny + .3 * nz) * .75 * claro + .02
            else:
                lx, ly, lz = fx - X0 - ox - dx, h - y, -oz + 0.
                d = math.sqrt(lx * lx + ly * ly + lz * lz) + 1
                if oz > 0: lz = -oz * .25                                  # los de adelante están a contraluz: se les ve el filo
                v = max(0, (nx * lx + ny * ly + nz * lz) / d) * 1.5 / (1 + (d / 170) ** 2) + (.42 if dia else .3 if oz > 0 else .06)
            if t == 9: v, t = 1.2, 1
            v = (v * t - .5) * 1.35 + .52
            puntos[i, j] = 1 if v > RUIDO[(i * 131 + j * 977) % 8191] * .92 + .04 else 2
    # filo: una línea de luz (o de tinta) alrededor, para que ningún objeto se pierda
    for (i, j) in list(puntos):
        for q in ((i - 1, j), (i + 1, j), (i, j - 1), (i, j + 1)):
            if q not in puntos and 0 <= q[0] < W and 0 <= q[1] < H: puntos[q] = 2 if dia or tonos[q[1]][q[0]] > 40 else 5
    return tonos, [(i, j, c) for (i, j), c in puntos.items()]

def tablas(dia, g):
    """Para cada lugar de la trama, qué color sale con cada tono: así tramar todo el cuadro cuesta un par de milésimas."""
    r = []
    for j in range(8):
        r.append([bytes((0 if v * g / 255 > BAYER[j][i] * .97 or v > 250 else 2) if dia else (0 if v * g / 255 <= BAYER[j][i] + .015 else 1 if v > 50 + 90 * BAYER[(j + 3) & 7][(i * 3 + 5) & 7] else 4) for v in range(256)) for i in range(8)])
    return r
_guardado = {}
def recordar(k, f, tope=8):
    if k not in _guardado:
        if len(_guardado) > 40: _guardado.clear()
        _guardado[k] = f()
    return _guardado[k]

def cera(l, alto, gastada, az, dia):
    """La vela: rayada por horas, con su charco y sus chorros."""
    y1, y0 = Y0 + 4, Y0 - alto; r = 21
    l_ = lambda i, j, v: l.punto(i, j, 1 if v > BAYER[j & 7][i & 7] else 4 if not dia and v > .3 else 6 if dia else 2)
    # platito
    for k, c in ((0, 2), (2, 1), (5, 2)):
        for j in range(-26, 27):
            m = math.sqrt(max(0, 1 - (j / 26) ** 2)) * (82 - k * 1.6) if abs(j) < 26 - k * .6 else 0
            if m: l.rect(X0 - m, Y0 + 8 + j, 2 * m, 1, c)
    for a in range(-80, 81):
        for b in range(-24, 25):
            q = (a / 74) ** 2 + (b / 21.5) ** 2
            if q < 1: l_(X0 + a, Y0 + 8 + b, .25 + .5 * (1 - q) + (.2 if b < 0 else 0))
    # charco de cera: crece con lo gastado
    G = gastada; ondas = [(az.uniform(3, 9), az.uniform(0, 6)) for _ in range(3)]
    for k in range(int(5 + 17 * G)):
        f = 1 - k / (5 + 17 * G); m = r + 2 + (46 * G + 4) * f ** 1.6
        for a in range(int(-m) - 8, int(m) + 9):
            t = a / m; lado = m + sum(math.sin(t * w + p) for w, p in ondas) * 2.5 * G
            if abs(a) < lado: 
                c = (m - abs(a)) / m; yy = Y0 + 18 - k + int(-11 * (1 - math.sqrt(max(0, 1 - min(1, t * t)))) )
                l.punto(X0 + a, yy, 1 if c > .1 and (k + a) % 9 or c > .25 else 2)
    if gastada:
        for a in range(-int(r + 50 * G), int(r + 50 * G) + 1):
            t = a / (r + 50 * G + 1); yy = Y0 + 19 + int(-11 * (1 - math.sqrt(1 - t * t))); l.punto(X0 + a, yy, 2)
    # cuerpo
    for j in range(int(y0), y1):
        d = j - y0; f = 1.02 - .5 * min(1, d / 120)
        for a in range(-r, r + 1):
            u = a / r; l_(X0 + a, j + int(3 * math.sqrt(1 - u * u)), f - .55 * abs(u + .25) ** 2.2)
    for k in range(8, 24):
        y = Y0 - (24 - k) * PASO
        if y < y0 + 6: continue
        for a in range(-r, r + 1): l.punto(X0 + a, y + int(3 * math.sqrt(1 - (a / r) ** 2)), 2)
        if y < Y0 - 14 * gastada - 6:
            s = str(k); l.rect(X0 + 2 - len(s) * 3, y + 4, len(s) * 5 + 3, 8, 1); l.texto(X0 + 4 - len(s) * 3, y + 4, s, 2, "5x8")
    l.rect(X0 - r - 1, y0 + 1, 1, y1 - y0, 2); l.rect(X0 + r + 1, y0 + 1, 1, y1 - y0, 2)
    # boca y chorros
    for j in range(-5, 6):
        m = r * math.sqrt(1 - (j / 5.5) ** 2); l.rect(X0 - m, y0 + 1 + j, 2 * m + 1, 1, 1)
        if abs(j) < 4: m = (r - 6) * math.sqrt(1 - (j / 4) ** 2); l.rect(X0 - m, y0 + 1 + j, 2 * m + 1, 1, 3 if gastada < 1 else 2)
    for i in range(5):
        x = X0 + (-r - 1, -15, 14, 18, r)[i]; largo = min(alto, 8 + az.random() * 24 + az.random() * alto * .75); g = az.choice((2, 2, 3))
        l.rect(x - g - 1, y0 + 2, g * 2 + 3, largo, 2); l.disco(x, y0 + 2 + largo, g + 2, 2); l.rect(x - g, y0, g * 2 + 1, largo + 2, 1); l.disco(x, y0 + 2 + largo, g + 1, 1)

def llama(l, y, vaiven, estira, dia):
    l.rect(X0, y - 9, 2, 10, 2)
    alto = 36 + estira
    for capa, ancho_, c in ((0, 9.5, 2 if dia else 3), (2, 8, 3), (9, 5, 1)):
        for k in range(int(alto - capa * 1.6)):
            f = k / (alto - capa * 1.6); m = ancho_ * (math.sin(math.pi * min(1, f * .92 + .1) ** .62)) ** .9 if f < .98 else .6
            l.rect(round(X0 + 1 + vaiven * f * f * 3.4 - m), y - 4 - capa * .4 - k, round(2 * m) or 1, 1, c)
    l.rect(X0, y - 11, 2, 9, 2)

def humo(l, n, y0, fuerza):
    """Una cinta que sube, se pliega y se abre; se mueve con los cuadros, sin saltos."""
    t = n * .16; hebras = 7
    for j in range(int(y0), 6, -1):
        k = (y0 - j) / y0; f = l.f[j]; eje = X0 + 1 + k * 34 * math.sin(k * 5.2 - t) + k * k * 46 * math.sin(k * 2.3 - t * .31 + 1)
        xs = [eje + (2 + 44 * k ** 1.2) * math.sin(q * .5 + k * 6 - t * .7) * math.cos(q * .23 + k * 2.2) for q in range(hebras)]
        a, b = max(0, int(min(xs) - 2)), min(W, int(max(xs)) + 3); d = fuerza * (1 - k) ** .8
        for i in range(a, b):
            v = max(1 - abs(i - x) / (1.6 + 7 * k) for x in xs); v = d * (.24 + .8 * max(0, v))
            f[i] = 1 if v > BAYER[j & 7][i & 7] else 2 if v > .16 and k < .8 else f[i]

def chorreado(gastada, tema, az):
    """La cera de la barra: el mismo gasto que la vela."""
    b = barra(tema[3]); l = Lienzo(3840, 36, [b, tema[1] if luz(tema[0]) < 128 else mezcla(tema[3], "#FFF1D0", .72), mezcla(b, "#000000", .35)])
    x = 2
    while x < 3720:
        n = az.choice((1, 1, 2, 3, 4)); fin = x
        for i in range(n):
            g = az.choice((3, 4, 5, 6)); L = 2 + (az.random() ** 1.5 * .8 + .2) * 27 * gastada; c = fin + g + 1
            if i: l.rect(c - g - 5, 0, 8, 2 + 3 * gastada, 1)
            l.rect(c - g, 0, 2 * g + 1, L, 1); l.disco(c, L, g + (L > 12), 1)
            if L > 7:  # la punta, iluminada
                for j in range(int(L * .35), int(L + g + 2)):
                    for i_ in range(c - g - 1, c + g + 2):
                        if 0 <= j < 36 and l.f[j][i_] == 1 and (j - L * .35) / (L * .65 + g) * .95 > BAYER[j & 7][i_ & 7]: l.f[j][i_] = 2
                l.rect(c - g + 1, 2, 1, max(0, L - 3), 2)
            fin = c + g + az.choice((3, 4))
        x = fin + az.choice((4, 9, 16, 26, 40))
    return l.png()

def cuadro(e):
    h = e.hora; ap = h < 7; dia = 7 <= h < 19
    quedan = 0 if ap else 24 - h; gastada = 1 if ap else (h - 7) / 17
    f = min(1, max(0, (h - 19) / 5)); tema = APAGADA if ap else DIA if dia else tuple(mezcla(a, b, f) for a, b in zip(*NOCHE))
    alto = 5 if ap else max(5, round(quedan * PASO))
    t = e.n * .9; v = math.sin(t) * .6 + math.sin(t * .43 + 1) * .4; lado = -1 if v < -.35 else 1 if v > .35 else 0
    luna = (1 - math.cos(e.luna * math.tau)) / 2
    clave_ = (e.dia, None if ap else alto, 0 if ap else lado, dia, round(h * 6) if ap else 0)
    tonos, puntos = recordar(clave_, lambda: escena(None if ap else alto, lado, dia, luna, h))
    g = 0 if ap else round(2 + 2 * math.sin(t * .7) * math.sin(t * 1.9 + .5)); T = recordar((dia, ap, g), lambda: tablas(dia, 1.05 if ap else .92 + g * .04))
    claro = tema[1] if not dia else "#FFF6DF"
    l = Lienzo(W, H, [claro, tema[0] if not dia else tema[1], "#F0791C" if not ap else "#C8472A", mezcla(tema[0], tema[3], .8) if not ap else mezcla(tema[0], tema[1], .6), mezcla(tema[0], tema[3], .55), mezcla(tema[3], "#F3E5C8", .62)])
    for j in range(H):
        for i in range(8): l.f[j][i::8] = tonos[j][i::8].translate(T[j & 7][i])
    for i, y in BORDE:      # canto de la mesa
        l.punto(i, y, 2 if dia else 1 if not ap else 4)
        for k in range(1, 9): l.punto(i, y + k, 2 if dia and (i + k) % 3 else 0 if dia else 4 if (i * 3 + k * 5) % 8 == 0 else 0)
    def cuerpo():
        c = Lienzo(W, H, l.paleta); cera(c, alto, gastada, random.Random(e.ahora.toordinal()), dia); return c
    c = recordar(("cera", e.dia, alto, ap, dia), cuerpo)
    for i, j, q in puntos: l.f[j][i] = q
    for j in range(max(0, Y0 - alto - 8), Y0 + 38):
        o, d = c.f[j], l.f[j]
        for i in range(X0 - 84, X0 + 85):
            if o[i]: d[i] = o[i]
    y = Y0 - alto
    if ap: l.rect(X0, y - 9, 2, 10, 1); l.rect(X0, y - 10, 2, 3, 3); humo(l, e.n, y - 11, .95 - .5 * h / 7)
    else: llama(l, y, v, round(3 * math.sin(t * 1.3)), dia)
    m = int(quedan * 60 + .5) if not ap else int((7 - h) * 60 + .5); r = f"{m // 60} h {m % 60:02d}" if m >= 60 else f"{m} min"
    return {"tema": tema, "dibujo": l.png(), "goteo": recordar(("gota", e.dia, round(gastada * 170), tema), lambda: chorreado(gastada, tema, random.Random(e.ahora.toordinal() + 5))),
            "ajustes": {"inicio.frase": f"Se apagó. Vela nueva en {r}" if ap else f"Quedan {r} de vela" if m >= 60 else f"Queda vela para {r}", "pagina.ancho_columna": "720" if dia else "600"}}
