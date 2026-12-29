"""Lluvia: lo que baja de internet llueve. Sin descargas el cielo está claro; cuanto más rápido baja, más se cierra y más fuerte cae. El cielo es distinto cada día."""
from viva import *
from pixel import Lienzo, BAYER, ancho
from collections import deque
CADA = 1
AJUSTES = {"titulos.fuente": "AQUI/../pixel.ttf", "pestanas.lugar": "Arriba", "barra.forma": "Caja", "pagina.ancho_columna": "720", "rojo.uso": "Sin rojo"}
CAMBIA = ("inicio.frase",)
CLARO, CERRADO = ("#0C4A5E", "#FBF3DC", "#B9D3CF", "#9FE0DC"), ("#121319", "#E9E4D3", "#9AA0A4", "#8FC9CB")
W, H, SUELO = 456, 440, 372
mem = {"dia": None, "s": 0., "caido": 0., "t": None, "serie": deque(maxlen=112)}

# ---- las nubes: bolas sobre bolas, con luz de arriba a la izquierda. Se hacen una vez por día y quedan en una tabla de sombras (0 = nada)
def nube(az, w, h, torres, r0, hijos):
    """`torres` son los bultos grandes: (dónde, de 0 a 1; altura, de 0 a 1; tamaño)."""
    alto, base = [[-999] * w for _ in range(h)], h - 16
    luz_ = [bytearray(w) for _ in range(h)]
    todas = []
    for u, v, q in torres:  # cada torre es una pila de bolas que se angosta para arriba
        r = r0 * q; pisos = max(1, round(v * (h - 2 * r) / (r * .55)))
        for i in range(pisos + 1): k = i / pisos; todas.append((u * w + az.uniform(-.2, .2) * r * k, base - r * .5 - k * v * (h - 1.75 * r - 22), 12 * (1 - k) + az.uniform(-9, 9), r * (1.12 - .34 * k), 0))
    for x, y, z, r, n in todas:  # la lista crece mientras se recorre: cada bola echa brotes en su borde
        if n < 2:
            for i in range(hijos[n]):
                a = -math.pi * (i + az.random()) / hijos[n] if i % 6 else az.uniform(-math.pi, math.pi); b = az.uniform(.35, 1)
                todas.append((x + r * b * math.cos(a), y + r * b * math.sin(a), z + r * .72 * math.sqrt(max(0, 1 - b * b)), r * az.uniform(.26, .42), n + 1))
    f = [az.uniform(0, 6.3) for _ in range(4)]
    for x, y, z, r, n in todas:
        peso = (.30, .25, .20)[n]  # la luz general manda; cada brote solo la muerde un poco
        for j in range(max(0, int(y - r)), min(h, int(y + r) + 1)):
            dy = (j - y) / r; m = 1 - dy * dy
            if m <= 0: continue
            g = r * math.sqrt(m); fa, fl = alto[j], luz_[j]; ny = (j - h * .47) / (h * .5)
            for i in range(max(0, int(x - g)), min(w, int(x + g) + 1)):
                dx = (i + .5 - x) / r; q = m - dx * dx
                if q <= 0 or j > base + 5 * math.sin(i * .06 + f[0]) + 3 * math.sin(i * .17 + f[1]): continue
                nz = math.sqrt(q); zz = z + r * nz
                if zz > fa[i]:
                    fa[i] = zz
                    v = .50 - .36 * ny - .20 * (i / w - .5) + .07 * math.sin(i * .035 + f[2] + 2 * math.sin(j * .03 + f[3])) + peso * (-.62 * dx - .95 * dy + .5 * nz - .22)
                    fl[i] = 1 + int(254 * (0 if v < 0 else 1 if v > 1 else v))
    return luz_

def cielo_del_dia(az):
    def t(n, a, b, alto): return [(.17 + .66 * (i + .5) / n + az.uniform(-.03, .03), max(.02, alto * math.sin(math.pi * (i + .5) / n) ** 1.3 * az.uniform(.55, 1)), az.uniform(a, b)) for i in range(n)]
    pico = az.uniform(.30, .72)
    grande = [(.13, .04, .62), (.27, .22, .85), (.42, .36, 1), (.60, .34, 1), (.76, .20, .85), (.88, .04, .6), (pico, .98, .92), (pico + az.choice((-.16, .16)), .66, .9)]
    capas = [  # sombras, x, y, vaivén en puntos, vueltas por hora
        (nube(az, 200, 104, t(5, .7, 1.1, .8), 25, (11, 5)), 252, 8, 9, 5.0), (nube(az, 134, 66, t(4, 1.1, 1.5, .8), 17, (9, 5)), 6, 40, 6, 7.0),
        (nube(az, 440, 246, grande, 52, (15, 9)), 8, 84, 7, 3.0)]
    halo = [bytearray(W) for _ in range(H)]
    f = [az.uniform(0, 6.3) for _ in range(3)]
    for y in range(SUELO):
        for x in range(W):
            v = 1 - math.hypot((x - 228) / 235, (y - 180) / 195) - .10 * math.sin(x * .021 + f[0] + 1.3 * math.sin(y * .017 + f[1])) - .07 * math.sin(y * .043 + f[2] + x * .013)
            if v > 0: halo[y][x] = 1 + int(min(1, v) * 200)
    return capas, halo

def tablas(curva, colores):
    """Para cada lugar de la trama, a qué color va cada sombra."""
    n = len(colores) - 1
    sal = []
    for j in range(8):
        fila = []
        for i in range(8):
            t = bytearray(256)
            for q in range(1, 256): v = max(0, min(.9999, curva((q - 1) / 254))) * n; t[q] = colores[min(n, int(v) + (v % 1 > BAYER[j][i]))]
            fila.append(bytes(t))
        sal.append(fila)
    return sal
def tramar(l, sombras, x0, y0, tab):
    for j, f in enumerate(sombras):
        y = y0 + j
        if not 0 <= y < l.h: continue
        s = bytearray(len(f))
        for i in range(8): s[i::8] = f[i::8].translate(tab[j & 7][i])
        d = l.f[y]; a, b = max(0, -x0), min(len(s), l.w - x0)
        if a >= b: continue
        nuevo = bytes(s[a:b]); hay = nuevo.translate(TAPA); n = b - a
        v = int.from_bytes(d[x0 + a:x0 + b], "big") & ~int.from_bytes(hay, "big") | int.from_bytes(nuevo, "big") & int.from_bytes(hay, "big")
        d[x0 + a:x0 + b] = v.to_bytes(n, "big")
TAPA = bytes([0] + [255] * 255)
FONDO, AIRE, GRIS, LUZ, TINTA, ACENTO, LOZA, SOMBRA, AGUA = range(1, 10)

def banera(l, x, y, n, abierto):
    """La bañadera voladora: va a remo y, si llueve, abre el paraguas."""
    X, Y = round(x), round(y)
    def p(q, c): l.poligono([(X + a, Y + b) for a, b in q], c)
    # caño y paraguas
    l.rect(X + 77, Y - 52, 5, 60, FONDO); l.rect(X + 78, Y - 51, 3, 58, LOZA)
    if abierto > .15:
        r = 16 + 24 * min(1, abierto * 1.6); a = r * .62
        def arco(k): return [(79.5 + (r + k) * math.cos(math.pi + math.pi * i / 16), -46 + (a + k) * math.sin(math.pi + math.pi * i / 16)) for i in range(17)]
        p([*arco(2), (79.5 + r + 2, -43), (79.5 - r - 2, -43)], FONDO); p(arco(0), ACENTO)
        for i in range(4):  # gajos
            u, w = -1 + i * .5, -.5 + i * .5
            if i % 2: p([(79.5, -46 - a), *((79.5 + r * (u + (w - u) * k / 4), -46 - a * math.sqrt(max(0, 1 - (u + (w - u) * k / 4) ** 2)) * .98) for k in range(5)), (79.5 + r * w, -46), (79.5 + r * u, -46)], LOZA)
        l.rect(X + 78, Y - 50 - a, 3, 5, FONDO)
    else:
        l.rect(X + 70, Y - 54, 19, 6, FONDO); l.rect(X + 71, Y - 53, 17, 4, ACENTO)
        for i in range(5): l.rect(X + 72 + i * 4, Y - 46 + (n * 5 + i * 9) % 34, 1, 4, LOZA)
    # dos pies que asoman, espuma
    for k in (8, 20): p([(k, 4), (k - 2, -12), (k + 1, -17), (k + 7, -16), (k + 7, 4)], FONDO); p([(k + 1.5, 4), (k, -11), (k + 2, -15), (k + 5.5, -14), (k + 5, 4)], ACENTO)
    for i, (a, b, r) in enumerate(((34, 0, 7), (45, -3, 9), (57, 0, 8), (67, 1, 6))): l.disco(X + a, Y + b + (n + i) % 2, r + 1.5, FONDO); l.disco(X + a, Y + b + (n + i) % 2, r, LUZ); l.disco(X + a - 2, Y + b - 2 + (n + i) % 2, r * .4, LOZA)
    # la loza
    p([(-7, 0), (97, 0), (97, 9), (91, 11), (86, 32), (74, 43), (18, 43), (6, 32), (0, 11), (-7, 9)], FONDO)
    p([(-5, 2), (95, 2), (95, 7), (-5, 7)], LOZA); p([(2, 10), (89, 10), (84, 31), (73, 41), (19, 41), (8, 31)], LOZA)
    l.tramar(X + 2, Y + 10, 88, 32, lambda i, j: None if l.f[j][i] != LOZA else max(0, ((i - X) - 40 + (j - Y - 10) * 1.3) / 95), SOMBRA)
    for k in (20, 66): p([(k, 42), (k + 9, 42), (k + 7, 49), (k + 11, 54), (k - 3, 54), (k + 2, 49)], FONDO); p([(k + 2, 42), (k + 7, 42), (k + 5, 49), (k + 7, 52), (k, 52), (k + 4, 49)], ACENTO)
    # el remo, en cuatro posiciones
    a = (-.9, -.35, .35, -.2)[n % 4]; ca, sa = math.cos(math.pi / 2 + a), math.sin(math.pi / 2 + a); ox, oy = 46, 12
    def r_(u, v): return ox + ca * u - sa * v, oy + sa * u + ca * v
    p([r_(-20, -3), r_(42, -3), r_(44, -8), r_(66, -7), r_(66, 7), r_(44, 8), r_(42, 3), r_(-20, 3)], FONDO)
    p([r_(-18, -1.2), r_(43, -1.2), r_(46, -5.5), r_(64, -5), r_(64, 5), r_(46, 5.5), r_(43, 1.2), r_(-18, 1.2)], ACENTO)

def escala(b): return max(0, min(1, math.log10(max(b, 1) / 2e3) / 4))  # 2 KB/s → 0, 20 MB/s → 1
def en_palabras(b): return f"{b / 1e6:.1f}".replace(".", ",") + " MB/s" if b >= 1e6 else f"{b / 1e3:.0f} KB/s"

def cuadro(e):
    global CADA
    if mem["dia"] != e.dia: mem["dia"], mem["cielo"] = e.dia, cielo_del_dia(random.Random(e.ahora.toordinal()))
    capas, halo = mem["cielo"]
    ya = time.monotonic(); paso = ya - mem["t"] if mem["t"] else 0; mem["t"] = ya; mem["caido"] += e.bajada * min(paso, 10)
    f = escala(e.bajada); mem["serie"].append(f)
    s = mem["s"] = f if e.n == 0 else mem["s"] + (f - mem["s"]) * (.35 if f > mem["s"] else .12)  # se nubla rápido y despeja de a poco
    if s < .01: s = 0
    CADA = .5 if s > .03 else 1
    n = e.n; k = round(s * 20) / 20
    tema = fo, ti, gr, ac = tuple(mezcla(a, b, min(1, k * 1.25)) for a, b in zip(CLARO, CERRADO))
    P = [fo, mezcla(fo, mezcla("#2E8C96", "#39424E", k), .75), mezcla("#8FB9B4", "#4A5058", k), mezcla("#FFF6DE", "#A9A89F", k), ti, mezcla("#F6C64F", "#D9A93C", k), mezcla("#FFFBEF", "#E4DFD0", k), mezcla("#7FA6A6", "#6A6F78", k), "#9FE0DC"]
    l = Lienzo(W, H, P)
    if mem.get("k") != k:
        mem["k"] = k
        mem["tab"] = [tablas(lambda v: v * .42, (0, AIRE)), tablas(lambda v: (v - .1) * (.95 - .25 * k), (FONDO, AIRE, GRIS, LUZ)), tablas(lambda v: (v - .16) * (1.55 - .42 * k) - .05 * k, (FONDO, AIRE, GRIS, LUZ))]
    tramar(l, halo, 0, 0, mem["tab"][0])
    h = e.hora
    pos = [(c, x + round(v * math.sin(h * vueltas * math.tau)), y) for c, x, y, v, vueltas in capas]
    for c, x, y in pos[:2]: tramar(l, c, x, y, mem["tab"][1])
    bx, by = 40 + 150 * (1 + math.sin(h * 9)), 84 + 5 * math.sin(n * .5)
    c, x0, y0 = pos[2]
    tramar(l, c, x0, y0, mem["tab"][2]); banera(l, bx, by, n, k)
    # la lluvia, en puntos: cada gota tiene su columna y su paso
    if k:
        az = random.Random(5)
        for i in range(int(12 + 330 * k ** 1.3)):
            x, fase, v, largo = az.randrange(20, W - 16), az.random(), az.uniform(.13, .22), az.randrange(2, 5 + int(9 * k))
            techo = y0 + 222; y = techo + ((fase + n * v) % 1) * (SUELO - techo + 10)
            if not 0 <= x - x0 < 440 or not any(c[r][x - x0] for r in (228, 220, 210)): continue
            gordo = 2 if i % 3 == 0 else 1
            for j in range(0, largo * 2, 2): l.rect(x - j // 5, min(y + j, SUELO - 2), gordo, 1 + (i % 2), AGUA if i % 4 else TINTA)
            if y > SUELO - 9: l.rect(x - 4, SUELO - 3, 2, 1, AGUA); l.rect(x + 4, SUELO - 3, 2, 1, AGUA)
    # el pluviómetro: lo que cayó en los últimos cuadros, en escala logarítmica
    serie = mem["serie"]
    l.rect(4, SUELO, 448, 1, TINTA)
    for i in range(112):
        q = serie[i - 112] if i >= 112 - len(serie) else 0
        x = 4 + i * 4; a = round(q * 40)
        l.rect(x, SUELO + 2, 3, 1 + a, AGUA if a else GRIS)
        if a: l.rect(x, SUELO + 2 + a, 3, 2, TINTA)
    for v, r in ((1e5, "100 KB"), (1e6, "1 MB"), (1e7, "10 MB")):
        y = SUELO + 2 + round(escala(v) * 40)
        for x in range(4, 452, 8): l.rect(x, y, 2, 1, GRIS if l.f[y][x] != AGUA else FONDO)
    def rot(x, t, c=TINTA): return l.texto(x, 424, t, c, "6x13")
    rot(4, "BAJA " + en_palabras(e.bajada))
    m = mem["caido"]; t = "CAYERON " + (f"{m / 1e9:.1f} GB".replace(".", ",") if m >= 1e9 else f"{m / 1e6:.0f} MB"); rot(452 - ancho(t), t)
    # la barra gotea: cada gota se junta, se estira, se corta y cae
    b = barra(ac); g = Lienzo(3840, 36, [b, ti, "#9FE0DC", mezcla(b, "#000000", .25)]); az = random.Random(3); x = 6
    while x < 3830:
        w = az.choice((7, 9, 11, 13)); fase, v = az.random(), az.uniform(.07, .13); r = w / 2; activa = az.random() < .08 + .92 * k
        t = (fase + n * v) % 1 if activa else 0; m = x + r
        def cuello(largo, fino):
            for j in range(int(largo) + 1): q = r - (r - fino) * min(1, j / 5) ** .6; g.rect(round(m - q), j, max(1, round(2 * q)), 1, 1)
        if not activa: pass
        elif t < .55: q = t / .55; cuello(3 + 13 * q, r - (r - 1) * q); g.disco(m - .5, 4 + 13 * q, 1.5 + (r - 1.5) * q, 1); q > .5 and g.rect(m - r * .4, 3 + 13 * q, 1, 3, 2)
        elif t < .95: q = (t - .55) / .4; cuello(4 - 2 * q, r - 1); y = 18 + (17 - r) * q * q; g.disco(m - .5, y, r - 1, 3); g.poligono([(m - r * .6, y - 2), (m - .5, y - 9), (m + r * .5, y - 2)], 3)
        else: cuello(2, r)
        x += w + az.randrange(3, 16)
    q = "Nada baja: cielo claro" if e.bajada < 2e3 else f"Bajan {en_palabras(e.bajada)}: " + ("llovizna" if e.bajada < 6e4 else "llueve" if e.bajada < 1e6 else "llueve fuerte" if e.bajada < 8e6 else "diluvia")
    return {"tema": tema, "goteo": g.png(), "dibujo": l.png(), "ajustes": {"inicio.frase": q}}
