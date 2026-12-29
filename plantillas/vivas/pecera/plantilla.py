"""Pecera: el agua es la memoria usada y cada programa es un pez inventado a partir de su nombre, tan grande como lo que ocupa. Si se llena, se preocupan."""
from viva import *
from pixel import Lienzo, ancho, _letra
import zlib
CADA = .5
AJUSTES = {"titulos.fuente": "AQUI/letra.ttf", "pestanas.lugar": "Arriba", "barra.forma": "Píldora", "pagina.ancho_columna": "720", "rojo.uso": "Sin rojo"}
CAMBIA = ("inicio.frase",)
PAPEL, LLENA = ("#F6EFDE", "#1B2A5C", "#5B6078", "#00707C"), ("#FBE3D6", "#2A1440", "#6E4A5E", "#C21F4E")
W, H, CX, ARRIBA, ABAJO = 456, 440, 228, 58, 398

# ---- cuatro tintas, cada una en su plancha; al final se imprimen una sobre otra, corridas unos puntos
AGUA, AMARILLO, ROSA, AZUL = 1, 2, 4, 8
TINTAS = {AGUA: "#6CCFC9", AMARILLO: "#FFCB2E", ROSA: "#FF5C77", AZUL: "#23357F"}
CORRIDA = {AGUA: (2, -1), AMARILLO: (-2, 2), ROSA: (2, 2), AZUL: (0, 0)}
def multiplicar(cs, papel):
    r = [255.] * 3
    for c in cs: r = [a * b / 255 for a, b in zip(r, rgb(c))]
    return hexa([a * (.35 + .65 * p / 255) for a, p in zip(r, rgb(papel))])
def paleta(papel): return [multiplicar([c for b, c in TINTAS.items() if k & b], papel) for k in range(1, 16)]

class Planchas:
    def __init__(self): self.p = {t: [bytearray(W) for _ in range(H)] for t in TINTAS}
    def tramos(self, pts):
        """Los renglones que cubre un polígono: (y, desde, hasta)."""
        sal = []
        for y in range(max(0, math.floor(min(q[1] for q in pts))), min(H, math.ceil(max(q[1] for q in pts)) + 1)):
            v = y + .5; k = sorted(a + (v - b) * (c - a) / (d - b) for (a, b), (c, d) in zip(pts, [*pts[1:], pts[0]]) if (b <= v) != (d <= v))
            for a, b in zip(k[::2], k[1::2]):
                a, b = max(0, round(a)), min(W, round(b))
                if b > a: sal.append((y, a, b))
        return sal
    def tinta(self, t, tramos, trama=None):
        """`trama`: función y → renglón de W+ bytes con 0 y 1; sin ella va pleno."""
        for y, a, b in tramos: self.p[t][y][a:b] = bytes([t]) * (b - a) if trama is None else trama(y)[a:b].replace(b"\1", bytes([t]))
    def borrar(self, tramos, menos=()):
        for t, f in self.p.items():
            if t not in menos:
                for y, a, b in tramos: f[y][a:b] = bytes(b - a)
    def poli(self, t, pts, trama=None): self.tinta(t, self.tramos(pts), trama)
    def linea(self, t, pts, g=2, cerrada=False):
        f = self.p[t]; v = bytes([t]) * g; o = g // 2
        for (a, b), (c, d) in zip(pts, pts[1:] + pts[:1] if cerrada else pts[1:]):
            n = int(max(abs(c - a), abs(d - b))) + 1
            for i in range(n + 1):
                x, y = round(a + (c - a) * i / n) - o, round(b + (d - b) * i / n) - o
                if 0 <= x < W - g:
                    for j in range(max(0, y), min(H, y + g)): f[j][x:x + g] = v
    def texto(self, x, y, s, letra):
        w, _, tabla = _letra(letra)
        for q in s:
            for j, v in enumerate(tabla.get(q) or tabla["?"]):
                for i in range(w):
                    if v >> (7 - i) & 1 and 0 <= x + i < W and 0 <= y + j < H: self.p[AZUL][y + j][x + i] = AZUL
            x += w
    def png(self, papel):
        l = Lienzo(W, H, paleta(papel))
        for y in range(H):
            v = 0
            for t, (dx, dy) in CORRIDA.items():
                if 0 <= y - dy < H: f = self.p[t][y - dy]; v |= int.from_bytes(f if not dx else bytes(dx) + f[:-dx] if dx > 0 else f[-dx:] + bytes(-dx), "big")
            l.f[y] = v.to_bytes(W, "big")
        return l.png()

def puntos(paso, r):
    """Trama de puntos a 45°, como la de imprenta."""
    filas = []
    for y in range(paso):
        fila = bytes(int(min(math.hypot((x - a + paso / 2) % paso - paso / 2, (y - b + paso / 2) % paso - paso / 2) for a, b in ((0, 0), (paso / 2, paso / 2))) < r) for x in range(paso))
        filas.append(fila * (W // paso + 2))
    return lambda y: filas[y % paso]
TRAMAS = [puntos(6, r) for r in (1.1, 1.6, 2.05, 2.5)]

# ---- la pecera
def mitad(y):
    """Medio ancho de adentro a esa altura."""
    v = abs((y - 222) / 190); return 210 * (1 - min(1, v) ** 3.4) ** (1 / 3.4)

# ---- los peces: todo sale del nombre
def circulo(x, y, r, n=14): return [(x + r * math.cos(math.tau * i / n), y + r * math.sin(math.tau * i / n)) for i in range(n)]
def hacer_pez(nombre):
    a = random.Random(zlib.crc32(nombre.encode())); q = {"cuerpo": a.randrange(7), "alto": a.uniform(.46, .66), "cola": a.randrange(5), "aleta": a.randrange(6), "dientes": a.randrange(5), "dibujo": a.randrange(6), "ojos": a.choice((1, 1, 1, 2, 3)),
        "ojo": a.uniform(.12, .19), "antena": a.random() < .3, "patas": a.random() < .28, "fase": a.uniform(0, 6.3), "boca": a.uniform(.26, .4), "mira": a.choice((-1, 1)), "vivo": a.uniform(.8, 1.3)}
    q["base"], q["segunda"], q["trama"] = a.choice(((AMARILLO, ROSA, None), (AMARILLO, AZUL, None), (ROSA, AZUL, None), (ROSA, AMARILLO, None), (AMARILLO, ROSA, 2), (ROSA, AZUL, 2), (AMARILLO, AGUA, None)))
    q["alto"] *= (1, 1.35, 1.1, 1.5, .62, 1.1, 1.2)[q["cuerpo"]]
    return q
def perfil(k, u):
    """Alto de arriba y de abajo en u, de la cola (-1) a la trompa (1); de 0 a 1."""
    v = max(0, 1 - u * u); s = math.sqrt(v)
    if k == 0: return v ** .7, v ** .7                                             # torpedo
    if k == 1: return s, s                                                         # globo
    if k == 2: r = min(1, (1 - abs(u)) * 5) ** .5; return r * .82, r * .82          # valija
    if k == 3: return s * (.5 + .5 * math.exp(-((u + .1) / .33) ** 2)), s * .72     # montaña
    if k == 4: w = .75 + .25 * math.cos(u * 9); return s ** .6 * w, s ** .6 * w     # gusano
    if k == 5: c = max(0, (u + 1.05) / 2.05) ** .9 * min(1, (1 - u) * 6) ** .5; return c, c * 1.05  # cabezón
    j = .62 + .38 * math.cos((u - .1) * 6.3); return s * j, s * .8                  # dos jorobas

def pez(p, q, x, y, L, mira, n, susto):
    """Un pez de largo L con el centro en (x, y)."""
    A, h = L / 2 * .80, L * q["alto"] / 2 * .92
    onda = math.sin(n * .9 * q["vivo"] + q["fase"])
    cx = x + mira * L * .10; fino = 2 if L > 74 else 1
    def P(u, v): return cx + mira * u * A, y + v * h + (math.sin(u * 3 - n * .7) * h * .12 if q["cuerpo"] == 4 else 0)
    us = [math.cos(math.pi * i / 16) for i in range(17)]
    borde = [P(u, -perfil(q["cuerpo"], u)[0]) for u in us] + [P(u, perfil(q["cuerpo"], u)[1]) for u in reversed(us[1:-1])]
    b2 = q["segunda"] if q["segunda"] != AZUL else ROSA if q["base"] == AMARILLO else AMARILLO
    def parte(pts, t, tr=None): f = p.tramos(pts); p.borrar(f); p.tinta(t, f, tr); p.linea(AZUL, pts, fino, True)
    # cola
    c, w = -.92, .28 * onda; k = q["cola"]; t = -.92 - .55
    r = [[(c, 0), (t, -.85 + w), (t + .18, w), (t, .85 + w)], [(c, 0), (t + .05, -.7 + w), (t - .12, -.3 + w), (t - .12, .3 + w), (t + .05, .7 + w)], [(c, -.1), (t + .1, -.25 + w), (t - .1, -.9 + w), (t - .02, w), (t - .1, .9 + w), (t + .1, .25 + w), (c, .1)],
         [(c, -.12), (t + .22, -.12 + w), (t + .22, -.6 + w), (t - .12, -.6 + w), (t - .12, .6 + w), (t + .22, .6 + w), (t + .22, .12 + w), (c, .12)], [(c, 0), (t, -.95 + w), (t + .2, -.45 + w), (t - .08, -.15 + w), (t + .2, .15 + w), (t - .08, .5 + w), (t + .2, .9 + w)]][k]
    parte([P(*z) for z in r], b2, TRAMAS[3] if k % 2 else None)
    # aleta de arriba
    tapa = lambda u: -perfil(q["cuerpo"], u)[0] + .06; k = q["aleta"]; m = .12 * onda
    if k == 0: parte([P(-.45, tapa(-.45)), P(-.5 + m, -1.5), P(.3, tapa(.3))], b2)
    elif k == 1:
        for u in (-.5, -.2, .1): parte([P(u, tapa(u)), P(u - .05 + m, tapa(u) - .5), P(u + .24, tapa(u + .24))], b2)
    elif k == 2: parte([P(-.5, tapa(-.5)), P(-.62 + m, tapa(-.2) - .62), P(-.3 + m, tapa(-.2) - .4), P(-.12 + m, tapa(0) - .66), P(.12 + m, tapa(.1) - .4), P(.3 + m, tapa(.2) - .6), P(.32, tapa(.32))], b2, TRAMAS[3])
    elif k == 3: a = P(-.05, tapa(-.05) + .04), P(-.05 + m, tapa(-.05) - .42); p.linea(AZUL, list(a), 3); parte(circulo(*a[1], max(3, h * .17)), b2)
    elif k == 4: parte([P(-.3, tapa(-.3)), P(-.3, tapa(-.1) - .38), P(.1, tapa(-.1) - .38), P(.1, tapa(.1))], b2); parte([P(-.42, tapa(-.1) - .38), P(-.42, tapa(-.1) - .5), P(.22, tapa(-.1) - .5), P(.22, tapa(-.1) - .38)], b2)
    if q["patas"]:
        for u in (-.3, .15): a = P(u, perfil(q["cuerpo"], u)[1] - .05); d = 3 * math.sin(n * .9 + u * 9); p.linea(AZUL, [a, (a[0] + d, a[1] + h * .3), (a[0] + d + mira * h * .22, a[1] + h * .3)], 2)
    # cuerpo y su dibujo
    f = p.tramos(borde); p.borrar(f); p.tinta(q["base"], f, TRAMAS[q["trama"]] if q["trama"] else None)
    if q["trama"]: p.tinta(AMARILLO if q["base"] == ROSA else ROSA, f, TRAMAS[0])
    s, d = q["segunda"], q["dibujo"]
    limite = cx + mira * .28 * A
    g = [(y_, a, min(b, round(limite))) if mira > 0 else (y_, max(a, round(limite)), b) for y_, a, b in f]; g = [z for z in g if z[2] > z[1]]
    paso = max(8, round(L * .11)); ox, oy = round(cx), round(y)
    def corrida(fila): o = -ox % paso; return (fila * (W // paso + 3))[o:]
    if d == 0: p.tinta(s, g, lambda _: corrida(bytes([1] * (paso // 2) + [0] * (paso - paso // 2))))
    elif d == 1: p.tinta(s, g, lambda j: corrida(bytes(int(math.hypot(i - paso / 2, (j - oy) % paso - paso / 2) < paso * .3) for i in range(paso))))
    elif d == 2: p.tinta(s, [z for z in g if (z[0] - oy) % paso < paso * .42])
    elif d == 3: p.tinta(s, g, lambda j: corrida(bytes(int(abs(math.hypot(i - paso / 2, (j - oy) % paso) - paso * .5) < 1.1) for i in range(paso))))
    elif d == 4: p.tinta(s, g, lambda j: corrida(bytes(int((i + abs((j - oy) % (2 * paso) - paso)) % paso < paso * .4) for i in range(paso))))
    else: p.tinta(s, g, lambda j: corrida(bytes(int((i < paso / 2) == ((j - oy) % paso < paso / 2)) for i in range(paso))))
    p.linea(AZUL, borde, 3 if L > 90 else fino, True)
    # boca: una cuña que se abre, con sus dientes
    abre = q["boca"] * (.75 + .25 * math.sin(n * .5 * q["vivo"] + q["fase"])) * (1.25 if susto else 1); v0 = .22
    esq, sup, inf = P(.34, v0), P(1.04, v0 - abre), P(1.04, v0 + abre)
    f = p.tramos([esq, sup, (sup[0] + mira * 4, sup[1]), (inf[0] + mira * 4, inf[1]), inf]); p.borrar(f, (AGUA,))
    adentro = {y_: (a, b) for y_, a, b in p.tramos(borde)}
    p.tinta(AZUL, [(y_, max(a, adentro[y_][0]), min(b, adentro[y_][1])) for y_, a, b in f if y_ in adentro and min(b, adentro[y_][1]) > max(a, adentro[y_][0])])
    k = q["dientes"]; cuantos = (5, 3, 6, 2, 4)[k]
    for o, d_ in ((sup, 1), (inf, -1)):
        if k == 1 and d_ < 0 or k == 3 and d_ > 0: continue
        for i in range(cuantos):
            t0, t1 = .30 + .56 * i / cuantos, .30 + .56 * (i + (.92 if k != 1 else .8)) / cuantos
            a, b = [(esq[0] + (o[0] - esq[0]) * t, esq[1] + (o[1] - esq[1]) * t) for t in (t0, t1)]; al = d_ * abre * h * (.62 if k in (1, 3) else .75) * (t0 + .25)
            punta = [(a[0], a[1] + al), (b[0], b[1] + al)] if k in (1, 4) else [((a[0] + b[0]) / 2, (a[1] + b[1]) / 2 + al)]
            p.borrar(p.tramos([a, *punta, b] if len(punta) == 1 else [a, punta[0], punta[1], b]))
    # ojos
    r = max(4, h * q["ojo"] * 2 * (1.25 if susto else 1)); no = q["ojos"]
    for i in range(no):
        ex, ey = P(.42 - i * .34, -.36 - (.12 if i == 1 else 0)); rr = r * (1 - .18 * i)
        c = circulo(ex, ey, rr); p.borrar(p.tramos(c)); p.linea(AZUL, c, fino, True)
        pu = max(1.6, rr * (.24 if susto else .48)); mv = rr * .3
        p.poli(AZUL, circulo(ex + mira * mv, ey + (-mv if susto else mv * math.sin(n * .2 + q["fase"])), pu, 10))
        if susto: p.linea(AZUL, [(ex - mira * rr * .9, ey - rr * 1.15), (ex + mira * rr * .5, ey - rr * 1.5)], 2)
    # aletita del costado
    a = P(-.12, .3); parte([a, (a[0] - mira * L * .15, a[1] - h * .1 + h * .22 * onda), (a[0] - mira * L * .11, a[1] + h * .38 + h * .15 * onda)], b2)

def en_mb(v): return f"{v / 1024:.1f}".replace(".", ",") + " GB" if v >= 1000 else f"{v} MB"
def extension(q, L):
    """Ancho y alto que ocupa, con aletas y rótulo."""
    return L * 1.06, L * q["alto"] * (1.42 if q["aleta"] != 5 else 1.1) + 17
def rotulo_ancho(m, v): return max(len(m) * 6, len(en_mb(v)) * 5) + 8

def acomodar(peces, nivel, k):
    """Busca el tamaño más grande con el que entran todos en el agua sin tocarse, y deja quieto al que puede quedarse. Devuelve {nombre: (x, y, L, vaivén)} y el tamaño."""
    techo, sal = nivel + 6, {}
    def cabe(x, y, w, h, puestas):
        if y - h < techo or y + h > ABAJO - 2 or w + abs(x - CX) > min(mitad(y - h * .85), mitad(y + h * .85)) - 9: return False
        return all(abs(x - u[0]) >= w + u[2] or abs(y - u[1]) >= h + u[3] for u in puestas)
    while True:
        for intento in range(12):
            a, puestas, bien = random.Random(intento), [], True
            for nombre, q, mb, rot in peces:
                L = min(236, max(38, k * math.sqrt(mb))); w, h = extension(q, L); vaiven = 5 + L * .05; w = max(w, rot) / 2 + vaiven * .7; h /= 2
                probar = [mem[nombre][:2]] if nombre in mem and intento < 2 else []
                probar += [(a.uniform(CX - 200 + w, CX + 200 - w), a.uniform(techo + h, max(techo + h, ABAJO - 2 - h))) for _ in range(45)]
                lugar = next((z for z in probar if cabe(*z, w, h, puestas)), None)
                if not lugar: bien = False; break
                puestas.append((*lugar, w, h)); sal[nombre] = *lugar, L, vaiven
            if bien: return sal, k
        if k < .8:  # ni así: se enciman
            for i, z in enumerate(peces): sal[z[0]] = CX + (i % 5 - 2) * 62, (techo + ABAJO) / 2 + (i % 2) * 20 - 10, 40, 4
            return sal, k
        k *= .9

mem = {}   # dónde estaba cada pez en el cuadro anterior, para que naden y no salten
fijos, quieto = {}, {}

def cuadro(e):
    n = e.n; m = max(0, min(1, e.memoria)); susto = m > .85
    tema = fo, ti, gr, ac = LLENA if susto else PAPEL
    b = barra(ac); p = Planchas()
    nivel = ABAJO - 4 - (ABAJO - 4 - ARRIBA - 8) * m
    ola = 5 if susto else 2.5
    def cresta(x): return nivel + ola * math.sin(x * .045 + n * .55) + ola * .5 * math.sin(x * .11 - n * .4)
    # agua: puntos más gordos cuanto más hondo
    if m > .01:
        for y in range(max(ARRIBA, int(nivel - 9)), ABAJO + 13):
            g = mitad(y) - 5
            if g <= 0: continue
            hondo = (y - nivel) / 340; t = TRAMAS[min(3, max(0, int(hondo * 5) + 1 - ((y // 2) % 2 and hondo * 5 % 1 < .3)))]
            x0, x1 = round(CX - g), round(CX + g)
            if y > nivel + 9: p.tinta(AGUA, [(y, x0, x1)], t)
            else:
                for x in range(x0, x1):
                    c = cresta(x)
                    if y >= c: p.p[AGUA][y][x] = AGUA if y < c + 4 else AGUA * t(y)[x]
        p.linea(AZUL, [(x, cresta(x)) for x in range(round(CX - mitad(nivel)) + 6, round(CX + mitad(nivel)) - 5, 6)], 2)
    # piedritas y el tapón, con su cadena
    az = random.Random(11)
    for i in range(90): x = az.uniform(48, 408); y = 409 - az.random() ** 1.5 * 11; abs(x - CX) < mitad(y) - 8 and p.poli(az.choice((AMARILLO, ROSA, ROSA, AZUL)), circulo(x, y, az.uniform(1.5, 3.4), 7))
    for i in range(38): t = i / 37; x, y = 300 + 118 * t ** .8 + 5 * math.sin(t * 9 + n * .15) * (1 - t), 400 - (400 - ARRIBA) * t ** 1.25; p.poli(AZUL, circulo(x, y, 1.6 if i % 2 else 1, 6))
    f = p.tramos([(286, 398), (314, 398), (310, 409), (290, 409)]); p.borrar(f); p.tinta(ROSA, f); p.linea(AZUL, [(286, 398), (314, 398), (310, 409), (290, 409)], 2, True)
    # burbujas
    for i in range(int(4 + 14 * m)):
        a = random.Random(i + 50); x = a.uniform(60, 396); r = a.uniform(2, 5); y = 402 - ((a.random() + n * a.uniform(.02, .05)) % 1) * (396 - nivel)
        if abs(x - CX) < mitad(y) - 12 and y > nivel + 8: p.linea(AZUL, circulo(x + 3 * math.sin(n * .4 + i), y, r, 10), 1, True)
    # peces: los programas que más memoria usan, sumando los del mismo nombre
    suma = {}
    for nombre, mb in e.procesos: suma[nombre] = suma.get(nombre, 0) + mb
    tope = sorted(suma.items(), key=lambda z: (-z[1], z[0]))
    vivos = []
    for nombre, mb in tope[:9]:
        if mb < 8: continue
        v = fijos.get(nombre)
        if v is None or abs(mb - v) > v * .12: v = fijos[nombre] = mb  # el tamaño cambia de a escalones, para que no tiemblen
        vivos.append((nombre, hacer_pez(nombre), v, rotulo_ancho(nombre[:14], mb)))
    vivos.sort(key=lambda z: (-z[2], z[0]))
    for nombre in [k for k in fijos if k not in suma]: del fijos[nombre]
    clave = tuple((z[0], z[2]) for z in vivos), round(m * 40)
    if clave != quieto.get("clave"):  # se reacomodan solo si cambió algo que se note
        lugares, cuantos = {}, len(vivos); k = min(8, quieto.get("k", 8) * 1.08)
        while cuantos and m > .03:
            lugares, k = acomodar(vivos[:cuantos], nivel + ola, k)
            if k > 1.5 or cuantos <= 3: break
            cuantos -= 1  # con poca agua se ven menos peces, pero se ven
            k = 8
        quieto.update(clave=clave, lugares=lugares, k=k)
    lugares = quieto["lugares"]
    for nombre in [k for k in mem if k not in lugares]: del mem[nombre]
    dibujar = []
    for nombre, q, _, rot in vivos:
        if nombre not in lugares: continue
        x, y, L, A = lugares[nombre]
        if nombre in mem: a = mem[nombre]; x, y, L = (u + (v - u) * .18 for u, v in zip(a, (x, y, L)))
        elif n: y = min(y, nivel + L * .3); L *= .6  # recién abierto: entra por arriba
        mem[nombre] = x, y, L
        if susto: x, y, L = CX + (x - CX) * .87, 236 + (y - 236) * .92, L * 1.1  # apretujados
        t = n * .11 * q["vivo"] + q["fase"]; mira = q["mira"]
        if A > 7: mira = 1 if math.cos(t) > 0 else -1
        x += A * math.sin(t) + (1.5 * math.sin(n * 2.4 + q["fase"]) if susto else 0); dibujar.append((nombre, q, x, y + 2 * math.sin(n * .35 + q["fase"]), L, mira, rot))
    for nombre, q, x, y, L, mira, rot in dibujar: pez(p, q, x, y + (L * q["alto"] * .15 if q["aleta"] != 5 else 0) - 8, L, mira, n, susto)
    for nombre, q, x, y, L, mira, rot in dibujar:  # rótulos arriba de todo, para que se lean
        h = L * q["alto"]; s, v = nombre[:14], en_mb(suma[nombre]); yb = round(y + (h * .15 if q["aleta"] != 5 else 0) - 8 + h * .5)
        grande = L > 62; w = (len(s) * (6 if grande else 5) + len(v) * 5 + 11) if grande else max(len(s), len(v)) * 5 + 5; x0 = round(x - w / 2); al = 13 if grande else 17
        g = mitad(min(ABAJO, yb + al)) - 7; x0 = round(max(CX - g, min(CX + g - w, x0)))
        caja = [(j, x0, x0 + w) for j in range(yb, min(H, yb + al))]; p.borrar(caja); p.linea(AZUL, [(x0, yb), (x0 + w, yb), (x0 + w, yb + al), (x0, yb + al)], 1, True)
        if grande: p.texto(x0 + 4, yb, s, "6x13B"); p.texto(x0 + 8 + len(s) * 6, yb + 3, v, "5x8")
        else: p.texto(x0 + 3, yb + 1, s, "5x8"); p.texto(x0 + 3, yb + 9, v, "5x8")
    # el vidrio, su boca y su pie
    ys = list(range(ARRIBA + 6, 412, 6)); izq = [(CX - mitad(y), y) for y in ys]; der = [(CX + mitad(y), y) for y in ys]
    p.linea(AZUL, [*izq, (CX - 120, 413), (CX + 120, 413), *reversed(der)], 4)
    g = mitad(ARRIBA + 6); labio = [(CX - g - 9, ARRIBA - 3), (CX + g + 9, ARRIBA - 3), (CX + g + 9, ARRIBA + 7), (CX - g - 9, ARRIBA + 7)]
    f = p.tramos(labio); p.borrar(f); p.tinta(AGUA, f); p.linea(AZUL, labio, 2, True)
    for a, c in ((104, 176), (190, 204)): p.linea(AGUA, [(CX - mitad(y) + 11, y) for y in range(a, c, 6)], 5)
    # la escala, en el vidrio
    for i in range(1, 20):
        y = ABAJO - 4 - (ABAJO - 4 - ARRIBA - 8) * i / 20; x = CX + mitad(y) - 4
        p.linea(AZUL, [(x - (12 if i % 5 == 0 else 5), y), (x, y)], 2 if i % 5 == 0 else 1)
    if susto:  # se vuelca
        for i, lado in enumerate((-1, 1, -1, 1, 1, -1)):
            t = (n * .09 + i * .37) % 1; y = ARRIBA + 10 + 350 * t * t; x = CX + lado * (mitad(y) + 7); r = 4 + i % 3
            f = p.tramos([*circulo(x, y, r, 10)[:6], (x, y - r * 2.4)]); p.tinta(AGUA, p.tramos([*circulo(x, y, r, 12)])); p.linea(AZUL, circulo(x, y, r, 12), 1, True)
    s = f"{round(m * 100)}% LLENA"; p.texto(8, 424, s, "6x13B")
    if e.giga: s = f"{m * e.giga:.1f} DE {e.giga:.1f} GB".replace(".", ","); p.texto(448 - len(s) * 6, 424, s, "6x13B")
    # de la barra chorrea agua, o suben burbujas a buscarla
    l = Lienzo(3840, 36, [b, TINTAS[AGUA], TINTAS[ROSA], fo]); az = random.Random(9); x = 4
    while x < 3820:
        d = az.randrange(6, 15); q = az.random(); r = d / 2; v = az.uniform(.05, .1)
        if q < m * m * 1.05:
            largo = (4 + 20 * m * az.uniform(.4, 1.1)) * (1 + .12 * math.sin(n * .6 + x)); g = d - 1
            for j in range(int(largo) + 1): c = max(0, 1 - j / 4) * 2.5; l.rect(round(x + r - g / 2 - c), j, round(g + 2 * c), 1, 1)
            l.disco(x + r - .5, min(35 - r, largo), g / 2, 1); l.rect(round(x + r - 1), 2, 2, max(1, int(min(28, largo) * .6)), 2)
        elif q < .55 + .3 * m:
            y = 34 - ((az.random() + n * v) % 1) * 34; R = max(2, r * .7); l.disco(x + r, y, R, 1); R > 2.5 and l.disco(x + r, y, R - 1.6, 4 if q < .4 else 2)
        x += d + az.randrange(6, 16)
    if tope: a, v = tope[0]; q = f"{a} come {en_mb(v)}"; q2 = f"{q} de {e.giga:.1f} GB".replace(".", ","); frase = q2 if len(q2) <= 31 and e.giga else q
    else: frase = "No hay peces a la vista"
    return {"tema": tema, "goteo": l.png(), "dibujo": p.png(fo), "ajustes": {"inicio.frase": frase}}
