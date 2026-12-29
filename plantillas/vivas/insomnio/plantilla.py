"""Insomnio: un juego de terror cómico donde los atributos son los de tu PC y la ventana se va quedando dormida, por pasos, de 23 a 7."""
from viva import *
from pixel import *
CADA = 2
AJUSTES = {"titulos.fuente": str(AQUI / "pixel.ttf"), "barra.forma": "Caja", "gota.cae": "No", "lateral.lado": "Derecha", "lateral.forma": "Solo íconos",
           "ascii.donde": "Solo las páginas", "ascii.color": "Un solo color", "ascii.caracteres": "···::::--=|"}
CAMBIA = ("inicio.frase", "pestanas.lugar", "pagina.ancho_columna", "estilo.ascii", "pagina.imagenes")
#          chillona, 7 a 19                            tensa, 19 a 23                              23 a 1                                      1 a 3                                       3 a 7
PASOS = [("#F3E755", "#17120B", "#5A5120", "#B80055"), ("#E9DDB2", "#1B1610", "#655A3B", "#A32A1E"), ("#1E1A16", "#F0E4B8", "#A99E7B", "#EDB53C"),
         ("#171513", "#CBC19B", "#928A6C", "#B79D5C"), ("#111111", "#ABA796", "#858175", "#918D7E")]
W, H = 456, 440
DIAS, MESES = "LUN MAR MIÉ JUE VIE SÁB DOM".split(), "ENE FEB MAR ABR MAY JUN JUL AGO SEP OCT NOV DIC".split()

def suave(f): f = max(0, min(1, f)); return f * f * (3 - 2 * f)
def corrida(h): return (h - 23) % 24                          # horas desde las 23
def paso(h): return 4 if 3 <= h < 7 else 3 if 1 <= h < 3 else 2 if h >= 23 or h < 1 else 1 if h >= 19 else 0
def parpado(h):
    """Cuánto tapan los párpados: nada de 7 a 23, y casi todo a las 5."""
    c = corrida(h); return 0 if c >= 8 else .16 + .5 * c / 4 if c < 4 else .66 + .22 * suave((c - 4) / 2)

_guardado = {}
def recordar(k, f):
    if k not in _guardado:
        if len(_guardado) > 30: _guardado.clear()
        _guardado[k] = f()
    return _guardado[k]

def luna(l, cx, cy, r, fase, claro, oscuro):
    """La luna de hoy, como se ve desde el sur: creciente, la luz va del lado izquierdo."""
    l.disco(cx, cy, r + 2, oscuro)
    for j in range(-r, r + 1):
        m = math.sqrt(r * r - j * j); t = m * math.cos(fase * math.tau)
        a, b = (-m, -t) if fase < .5 else (t, m)
        l.rect(round(cx + a), cy + j, max(0, round(b - a)), 1, claro)
    for x, y, q in ((-4, -5, 2), (5, 2, 3), (-3, 6, 2)):
        for i, j in ((q, 0), (-q, 0), (0, q), (0, -q)):
            if l.f[cy + y + j][cx + x + i] == claro: l.punto(cx + x + i, cy + y + j, oscuro)

# ---- la criatura: una almohada que no puede dormir
EW, EH = 300, 262
def medio(y):  # medio ancho de la almohada a cada altura (0 arriba, 1 abajo): panza y cuatro puntas
    u = abs(2 * y - 1); return 104 + 8 * (1 - u * u) + 24 * max(0, u - .74) ** 1.4 * 6 - 46 * max(0, u - .93) * 3
def escena(p, abre, lid, mira, boca, az, fase, tic):
    # 1 claro, 2 oscuro, 3 acento, 4 intermedio
    l = Lienzo(EW, EH, ["#FFFFFF"] * 4, 2); cx, cy = 150, 142; noche = p >= 2
    if not noche:            # rayos de susto
        for i in range(36):
            a, b = i * math.tau / 36 + .04, (i + (.62 if p == 0 else .35)) * math.tau / 36
            l.poligono([(cx, cy - 10), (cx + 420 * math.cos(a), cy + 420 * math.sin(a)), (cx + 420 * math.cos(b), cy + 420 * math.sin(b))], 1 if p else 3 if i % 2 else 1)
    else:                    # el cuarto: empapelado, ventana y luna
        f = .3 - .08 * (p - 2)
        l.tramar(0, 0, EW, 190, lambda x, y: f * (1.15 if x // 12 % 2 else .35) * (1.1 - y / 300), 1)
        for x in range(6, EW, 24):
            for y in range(12 + x // 24 % 2 * 14, 186, 28): l.rect(x - 1, y, 3, 1, 1); l.rect(x, y - 1, 1, 3, 1)
        l.rect(206, 10, 82, 96, 2); l.marco(208, 12, 78, 92, 1, 2); l.rect(245, 12, 4, 92, 1); l.rect(208, 54, 78, 3, 1)
        luna(l, 229, 36, 13, fase, 1, 2)
        for _ in range(16): x, y = az.randrange(212, 282), az.randrange(16, 100); l.punto(x, y, 1 if l.f[y][x] == 2 else l.f[y][x])
        l.rect(202, 104, 90, 4, 1); l.rect(202, 108, 90, 2, 2)
    # respaldo de la cama
    l.rect(8, 150, 284, 90, 2); l.marco(8, 150, 284, 90, 1, 2)
    for x in range(22, 290, 22): l.rect(x, 154, 2, 80, 1)
    for x in (10, 290): l.disco(x, 146, 8, 2); l.disco(x, 146, 6, 1); l.disco(x + 1, 148, 3, 2)
    # pelos: de punta de día, vencidos de noche
    caido = lid
    for i in range(9):
        a = -1.57 + (i - 4) * .19; x0 = cx + (i - 4) * 9; L = 24 + (i * 7 % 5) * 3; pt = [(x0, 60)]
        for k in range(1, 7):
            q = k / 6; pt.append((x0 + math.cos(a) * L * q * 1.5 + caido * q * q * (18 if i > 3 else -18) + (0 if noche else 2.5 * (-1) ** k), 60 + math.sin(a) * L * q * (1.25 - 1.0 * caido * q)))
        for u, v in zip(pt, pt[1:]): l.linea(*u, *v, 2, 5)
        for u, v in zip(pt, pt[1:]): l.linea(*u, *v, 1, 2)
    # cuerpo
    y0, alto = 52, 172
    for j in range(alto):
        q = j / alto; m = medio(q); y = y0 + j; corre = 3 * math.sin(q * 5); f = l.f[y]
        for x in range(int(cx - m + corre) - 2, int(cx + m + corre) + 3):
            u = (x - cx - corre) / m
            if not 0 <= x < EW: continue
            if abs(u) > 1 or j < 3 or j > alto - 3: f[x] = 2; continue
            s = .98 - .75 * max(0, u * .55 + q * .5 - .22) ** 1.3 - .42 * abs(u) ** 5 - (.35 if abs(abs(u) - .86) < .018 and j % 9 < 6 else 0)
            raya = abs((u * 7.5 + 40) % 1 - .5) < .055 and abs(u) < .82
            f[x] = 2 if raya or s < BAYER[y & 7][x & 7] else 1
    for sx in (-1, 1):       # borlas de las puntas
        for y in (56, 218): l.disco(cx + sx * 116, y, 7, 2); l.disco(cx + sx * 116, y, 5, 1); [l.rect(cx + sx * 116 + k, y + 1, 1, 5, 2) for k in (-3, 0, 3)]
    # ojos
    for n, (ox, oy, r) in enumerate(((cx - 48, 112, 47), (cx + 47, 108, 43))):
        rr = round(r * (1 + .07 * abre)); l.disco(ox, oy, rr + 4, 2); l.disco(ox, oy, rr + 1, 1)
        for k in range(rr - 7, rr):   # sombra del globo
            for i in range(80): a = .3 + i / 80 * 2.2; x, y = ox + k * math.cos(a), oy + k * math.sin(a); (int(x) + int(y)) % 2 or l.punto(x, y, 2)
        for i in range(11):           # venitas
            a = i * .571 + n; d = rr - 1; x, y = ox + d * math.cos(a), oy + d * math.sin(a)
            for k in range(4):
                a2 = a + (.16 if k % 2 else -.14); d -= 4 + (i + k) % 3; u, v = ox + d * math.cos(a2), oy + d * math.sin(a2); l.linea(x, y, u, v, 3 if not noche else 2); x, y = u, v
        px, py = ox + mira[0] * 13, oy + mira[1] * 9 + 8 * lid; ir = round(r * (.4 + .1 * lid)); pu = round(ir * (.34 if p == 0 else .5 + .22 * lid))
        l.disco(px, py, ir + 2, 2)
        for j in range(-ir, ir + 1):
            for i in range(-ir, ir + 1):
                d = math.hypot(i, j)
                if d <= ir: l.punto(int(px + i), int(py + j), (1 if p >= 2 else 3) if (math.atan2(j, i) * 13 + d * .1) % 2 < .35 + 1.1 * d / ir and d < ir - 2 else 2)
        l.disco(px, py, pu + 2, 1); l.disco(px, py, pu, 2); l.disco(px - pu * .5 - 2, py - pu * .5 - 2, max(3, ir // 5), 1); l.disco(px + ir * .4, py + ir * .4, 2, 1)
        # párpados: bajan con la noche; el derecho siempre queda espiando un poco más
        L = max(0, lid - (.14 if n else 0))
        if L > 0:
            borde = -rr + 2 * rr * L
            for j in range(-rr - 1, rr + 2):
                m = math.sqrt(max(0, (rr + 1) ** 2 - j * j))
                for i in range(int(-m), int(m) + 1):
                    c = borde + 7 * (1 - (i / rr) ** 2) - 5 + i * .1 * (1 if n else -1)
                    if j <= c:
                        g = c - j; y, x = oy + j, ox + i
                        l.punto(x, y, 2 if g < 3 or (g > 6 and (g + (i * i) / 90) % 11 < 1.3) or .92 - .5 * (i / rr + .3) ** 2 * .8 < BAYER[y & 7][x & 7] else 1)
                    elif j < c + 5 and (i + j) % 2: l.punto(ox + i, oy + j, 2)
            for k in range(-3, 4):    # pestañas
                i = k * rr * .24; c = oy + borde + 7 * (1 - (i / rr) ** 2) - 5 + i * .1 * (1 if n else -1); l.linea(ox + i, c, ox + i * 1.16, c + 8, 2, 2)
        for k in range(int(1 + 5 * lid) if noche else p):   # ojeras
            for i in range(46): a = .75 + i / 45 * 1.65; q = rr + 8 + k * 5; i % 9 != 8 and l.rect(ox + q * math.cos(a), oy + q * math.sin(a), 2, 1, 2)
        # cejas
        if not noche: s = 1 if n else -1; l.linea(ox - s * 20, oy - rr - 6 - 4 * abre, ox + s * 24, oy - rr - 15 + 2 * p * 8, 2, 7)
    # boca
    bx, by = cx, 186
    if p == 0:
        a, b = 50, 17 + round(6 * boca)
        l.poligono([(bx + (a + 4) * math.cos(t * .2), by + (b + 4) * math.sin(t * .2)) for t in range(32)], 2)
        l.poligono([(bx + 4 + a * .5 * math.cos(t * .2), by + b * .75 + b * .42 * math.sin(t * .2)) for t in range(32)], 3)
        for i, (x, w, k) in enumerate(((-38, 11, 8), (-26, 13, 12), (-12, 12, 9), (2, 14, 13), (17, 10, 7), (28, 11, 9))):
            y = by - b * math.sqrt(1 - ((x + w / 2) / a) ** 2); l.poligono([(bx + x, y + 1), (bx + x + w, y + 1), (bx + x + w - 1, y + k), (bx + x + 2, y + k + 1)], 1)
        for x, w, k in ((-24, 10, 6), (-9, 9, 8), (12, 11, 6)): y = by + b * math.sqrt(1 - ((x + w / 2) / a) ** 2); l.rect(bx + x, y - k, w, k, 1); 
    elif lid < .6:           # apretada, con los dientes desparejos
        a = 46 - round(16 * lid); y = lambda x: by - 2 + 3 * math.sin(x * .16 + 1) + (x / a) ** 2 * (-7 if p == 1 else 5)
        for x in range(-a, a + 1): l.rect(bx + x, y(x) - 7, 1, 15, 2)
        for x in range(-a + 2, a - 1):
            if (x + 60) % 9 not in (0, 1): k = ((x + 60) // 9) * 5 % 3; l.rect(bx + x, y(x) - 5 + k % 2, 1, 5, 1); l.rect(bx + x, y(x) + 2, 1, 4 - k, 1)
    else:                    # floja, con un hilo de baba
        for x in range(-17, 18): l.rect(bx + x, by + 2 - 5 * math.sqrt(1 - (x / 18) ** 2), 1, 11 * math.sqrt(1 - (x / 18) ** 2), 2)
        l.rect(bx - 9, by - 2, 7, 5, 1); l.rect(bx + 13, by + 4, 3, 16 + tic * 2, 2); l.rect(bx + 14, by + 4, 1, 15 + tic * 2, 1); l.disco(bx + 14, by + 21 + tic * 2, 4, 2); l.disco(bx + 14, by + 21 + tic * 2, 2, 1)
    # frazada, con parches, y las manos que la agarran
    for x in range(EW):
        t = 212 + round(4 * math.sin(x * .045) + 2 * math.sin(x * .13 + 1)); l.rect(x, t - 1, 1, EH - t + 1, 2)
        for y in range(t + 1, EH):
            k = y - t
            if k < 11: l.f[y][x] = 1 if k < 9 or x % 4 < 2 else 2
            else: q = (x // 24 + (k - 11) // 20) % 3; l.f[y][x] = 1 if (q == 0 and (x + y) % 6 < 2 or q == 1 and (x % 6 < 2 and y % 6 < 2) or q == 2 and (x // 3 + y // 3) % 2) and x % 24 and (k - 11) % 20 else 2
    for s in (-1, 1):
        for k in range(4): x = cx + s * (64 + k * 11); y = 211 + (k in (0, 3)) * 2; l.disco(x, y, 6, 2); l.rect(x - 6, y, 13, 14, 2); l.disco(x, y, 4, 1); l.rect(x - 4, y, 9, 12, 1); l.rect(x - 2, y - 2, 4, 1, 2)
    return l

def panel(l, x, y, w, h, titulo, der=""):
    l.rect(x, y, w, h, 2); l.marco(x + 2, y + 2, w - 4, h - 4, 1); l.rect(x + 2, y + 2, w - 4, 13, 1); l.texto(x + 6, y + 2, titulo, 2, "6x13B")
    if der: l.texto(x + w - 6 - ancho(der), y + 2, der, 2)
def medidor(l, x, y, w, v, n=12):
    for i in range(n):
        a, b = x + i * w // n, x + (i + 1) * w // n - 2
        if i < round(max(0, min(1, v)) * n): l.rect(a, y, b - a, 8, 3 if i >= n * .8 else 1)
        else: l.marco(a, y, b - a, 8, 4)
def peso(b): return f"{b / 1e6:.1f} MB/s" if b >= 1e5 else f"{b / 1e3:.0f} KB/s"
def mb(m): return f"{m / 1024:.1f} GB" if m >= 1000 else f"{m} MB"
OVEJA = ["..####....", ".######.##", "########o#", "##########", ".######...", ".#..#....."]

def interfaz(e, l, p):
    h, a = e.hora, e.ahora; faltan = int(((7 - h) % 24) * 60 + .5) or 1440
    l.rect(0, 0, W, 18, 2); l.texto(8, 3, "INSOMNIO", 1, "6x13B"); s = f"{DIAS[a.weekday()]} {a.day} {MESES[a.month - 1]}"; l.texto(W - 8 - ancho(s), 3, s, 1)
    for i in range(4, 15, 3): l.rect(66, i, W - 84 - ancho(s), 1, 1)
    for i in range(5): l.rect(204 + i * 12, 2, 10, 14, 2); (l.disco(208 + i * 12, 8, 4, 1) if i <= p else l.disco(208 + i * 12, 8, 2, 4))
    x, w = 306, 150
    panel(l, x, 22, w, 72, "HORA", ("chillona", "tensa", "pesada", "floja", "babeando")[p]); l.texto(x + 15, 35, a.strftime("%H:%M"), 1, "6x13B", 4)
    panel(l, x, 98, w, 186, "ATRIBUTOS", "NV " + str(a.day)); y = 116
    nuc = list(e.nucleos)[:32]; pico = max(range(len(nuc)), key=nuc.__getitem__) if nuc else 0
    for t, v, f in (("SUEÑO", f"{faltan} min a 7", 1 - faltan / 1440), ("CABEZA", f"{e.memoria * 100:.0f}% llena", e.memoria), ("PULSO", f"{e.cpu * 100:.0f}%", e.cpu)):
        l.texto(x + 7, y, t, 1, "6x13B"); l.texto(x + w - 7 - ancho(v), y, v, 1); medidor(l, x + 7, y + 14, w - 12, f); y += 28
    l.texto(x + 7, y, "NERVIOS", 1, "6x13B"); s = f"{len(nuc)} núcleos"; l.texto(x + w - 7 - ancho(s), y, s, 1); y += 14
    if nuc:
        g = (w - 14) / len(nuc); l.rect(x + 7, y + 24, w - 14, 1, 1)
        for i, v in enumerate(nuc): k = 1 + round(max(0, min(1, v)) * 22); l.rect(x + 7 + i * g, y + 24 - k, max(1, int(g) - 2), k, 3 if i == pico and v > .5 else 1)
    y += 29; l.texto(x + 7, y, "SUSURRO", 1, "6x13B"); s = peso(e.bajada); l.texto(x + w - 7 - ancho(s), y, s, 1)
    l.texto(x + 7, y + 14, "MEMORIA", 1, "6x13B"); s = f"{e.memoria * e.giga:.1f}/{e.giga:.0f} GB"; l.texto(x + w - 7 - ancho(s), y + 14, s, 1)
    # ovejas: una por minuto con TutuFind abierto
    procesos = sorted(e.procesos, key=lambda q: -q[1])[:4]; n = int(e.abierto); panel(l, x, 288, w, 152, "OVEJAS", str(n) if n < 10000 else "9999+")
    for i in range(48):
        ox, oy = x + 9 + i % 6 * 23, 307 + i // 6 * 14
        if i < (n if n < 48 else (n - 1) % 48 + 1):
            for j, f in enumerate(OVEJA):
                for k, c in enumerate(f):
                    if c != ".": l.punto(ox + 2 + k, oy + 2 + j, 2 if c == "o" else 3 if i == (n - 1) % 48 else 1)
        else: l.rect(ox + 6, oy + 7, 2, 1, 4)
    l.texto(x + 8, 422, "1 por minuto abierto", 1, "5x8")
    # lo que da vueltas en la cabeza: los procesos más pesados
    panel(l, 0, 288, 302, 152, "LO QUE DA VUELTAS EN LA CABEZA"); tope = max([m for _, m in procesos] + [1])
    for i, (q, m) in enumerate(procesos):
        y = 306 + i * 16; l.texto(8, y, ">" if i == 0 else " ", 3, "6x13B"); l.texto(18, y, q[:15], 1, "6x13B" if i == 0 else "6x13"); s = mb(m); l.texto(294 - ancho(s), y, s, 1)
        l.rect(114, y + 5, 118, 1, 4); l.rect(114, y + 2, max(2, 118 * m // tope), 7, 3 if i == 0 else 1)
    l.rect(6, 371, 290, 1, 4); hh = a.strftime("%H:%M")
    dice = (["La almohada grita. No pasó nada.", "La almohada se escuchó a sí misma."] if p == 0 else ["La almohada recordó algo de 2009.", "La almohada oyó la heladera."] if p == 1 else
            ["La almohada probó del otro lado.", "La almohada quiere agua."] if p == 2 else ["La almohada cuenta el techo.", "La almohada cerró un ojo."] if p == 3 else ["La almohada babea. Es un avance.", "La almohada resiste, sin motivo."])
    nucleo = f"Núcleo {pico + 1} inquieto: {nuc[pico] * 100:.0f}%." if nuc else f"Pulso: {e.cpu * 100:.0f}%."
    for i, s in enumerate((f"[{hh}] {len(e.procesos)} procesos despiertos.", f"[{hh}] {nucleo}", f"[{hh}] Quedan {faltan // 60} h {faltan % 60:02d} hasta las 7.", f"[{hh}] {dice[a.hour % 2]}")):
        l.texto(8, 375 + i * 15, s, 3 if i == 3 else 1, "6x13B" if i == 3 else "6x13")

def ojos(h, tema):
    """Un ojo cada 44 puntos colgado de la barra. De 23 a 1 se cierran de a uno, uno cada 6 minutos."""
    c = corrida(h); cerrados = 0 if c >= 8 else min(20, int(c * 10) + 1); orden = random.Random(7).sample(range(20), 20); mira = round(5 * math.sin(h / 24 * math.tau))
    l = Lienzo(3840, 36, [barra(tema[3]), "#FFF6C9" if luz(tema[0]) > 128 else tema[1], "#17120B", tema[3]])
    for i in range(87):
        x, k = 21 + i * 44, i % 20; s = (0, 3, 1, 4, 2)[k % 5]; cy = 4 + s; r = 16 if k % 3 else 13
        cerr = orden.index(k) < cerrados
        l.rect(x - 2, 0, 5, cy, 1); [l.rect(x - r * math.sqrt(1 - (j / 12) ** 2), cy + j, 2 * r * math.sqrt(1 - (j / 12) ** 2) + 1, 1, 1) for j in range(-4, 12)]; l.rect(x - r - 1, 0, 2 * r + 3, max(0, cy - 3), 1)
        if cerr:
            for i_ in range(-r + 1, r): y = cy + 3 + int(5 * math.sqrt(1 - (i_ / r) ** 2)); l.rect(x + i_, y, 1, 2, 2)
            for q in (-10, -5, 0, 5, 10): y = cy + 4 + 5 * math.sqrt(1 - (q / r) ** 2); l.linea(x + q, y, x + q * 1.3, y + 5, 2, 2)
        else:
            for j in range(-6, 11):
                m = math.sqrt(max(0, 1 - (j - 1.5) ** 2 / 72)) * (r - 1.5)
                if m: l.rect(x - m, cy + j, 2 * m, 1, 2)
            l.disco(x + mira, cy + 1, 6, 3); l.disco(x + mira, cy + 1, 4 if k % 2 else 3, 4 if k % 4 == 0 else 3); l.disco(x + mira - 2, cy - 1, 1.5, 2)
    return l.png()

def cuadro(e):
    h = e.hora; p = paso(h); tema = PASOS[p]; lid = round(parpado(h) * 40) / 40
    if e.n % 23 == 11 and p < 2: lid = .5                              # un pestañeo cada tanto
    t = e.n * .35; nervio = e.cpu; mira = (round(math.sin(t * .6) * 2) / 2 * (1 - lid * .6), round(math.sin(t * .37 + 1) * 1.4) / 2)
    abre = round(nervio * 2) / 2 if p < 2 else 0; boca = round(max(0, min(1, nervio)) * 4) / 4 if p == 0 else 0; tic = e.n % 5 if p == 4 else 0
    dib = recordar((p, abre, lid, mira, boca, e.dia, tic), lambda: escena(p, abre, lid, mira, boca, random.Random(e.ahora.toordinal()), e.luna, tic))
    fo, ti, gr, ac = tema; osc = p >= 2
    # en los pasos de día la interfaz va en negro sobre el fondo; de noche se apaga con el tema
    claro = ti if osc else "#FFF7CF" if p == 0 else "#F6ECC6"
    l = Lienzo(W, H, [claro, mezcla(fo, "#000000", .35) if osc else ti, ac if osc else "#FF4D8D" if p == 0 else "#E8683C", mezcla(fo, ti, .42) if osc else gr if p else "#8A7F3A"])
    interfaz(e, l, p); l.rect(0, 22, 302, 262, 2)
    for j in range(2, 260): l.f[22 + j][2:300] = dib.f[j][1:299]
    l.marco(2, 24, 298, 258, 1)
    m = int(((7 - h) % 24) * 60 + .5); q = int(((23 - h) % 24) * 60 + .5)
    frase = f"Si cerrás ya, dormís {m // 60} h {m % 60:02d}" if osc else f"Faltan {q // 60} h {q % 60:02d} para las 23"
    return {"tema": tema, "dibujo": l.png(), "goteo": recordar(("ojos", int(corrida(h) * 10), p, round(5 * math.sin(h / 24 * math.tau))), lambda: ojos(h, tema)),
            "ajustes": {"inicio.frase": frase, "pagina.ancho_columna": "600" if osc else "720", "pestanas.lugar": "Al costado" if p >= 3 else "Arriba", "estilo.ascii": "Sí" if p == 4 else "No", "pagina.imagenes": "En caracteres" if p == 4 else "Sí"}}
