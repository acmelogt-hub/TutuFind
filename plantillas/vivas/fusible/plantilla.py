"""Fusible: cuando la PC trabaja, los títulos de las páginas se derriten y una caldera absurda se pone al rojo."""
from viva import *
CADA = 1
AJUSTES = {"pestanas.lugar": "Arriba", "barra.forma": "Caja", "pagina.ancho_columna": "720", "pagina.css": "No", "gota.cae": "No"}
CAMBIA = ("rojo.uso", "inicio.frase", "titulos.fuente")

# ---- de frío a rojo vivo
TEMAS = [(0, "#D3E3E9", "#0B2030", "#3B5567", "#175A8A"), (.3, "#EEE7D3", "#1C1818", "#594E42", "#8A4413"), (.6, "#FCC981", "#230C05", "#5C3016", "#8F2208"), (1, "#FF6E42", "#170301", "#431006", "#570803")]
CALOR = [(0, "#6FA3BD"), (.22, "#A9A08C"), (.4, "#C5431D"), (.62, "#F4691B"), (.82, "#FFC02E"), (1, "#FFF3B8")]
CHAPA = [(0, "#F1F7F8"), (.3, "#FBF7E9"), (.6, "#FFEBC0"), (1, "#FFC25C")]
PASOS, FRASES = (.18, .38, .58, .79), ("Está helada.", "Entró en calor.", "Se ablanda todo.", "Gotea.", "Se derrite.")
memo = {"t": None, "nivel": 0}

def entre(tabla, t):
    t = min(max(t, tabla[0][0]), tabla[-1][0])
    for (a, *p), (b, *q) in zip(tabla, tabla[1:]):
        if t <= b: return [mezcla(x, y, (t - a) / (b - a)) for x, y in zip(p, q)]
def calor(t): return entre(CALOR, t)[0]

# ---- letra de plano, a un trazo: puntos en una grilla de 4 por 6
TRAZOS = {k: [[(int(p[0]), int(p[1])) for p in s.split()] for s in v.split("/")] for k, v in {
    "A": "06 20 46/14 34", "B": "00 06 36 45 44 33 03/33 42 41 30 00", "C": "41 30 10 01 05 16 36 45", "D": "00 06 26 44 42 20 00", "E": "40 00 06 46/03 33", "F": "40 00 06/03 33", "G": "41 30 10 01 05 16 36 45 43 23",
    "H": "00 06/40 46/03 43", "I": "20 26", "J": "40 45 36 16 05", "L": "00 06 46", "M": "06 00 23 40 46", "N": "06 00 46 40", "O": "10 01 05 16 36 45 41 30 10", "P": "06 00 30 41 42 33 03", "Q": "10 01 05 16 36 45 41 30 10/24 46",
    "R": "06 00 30 41 42 33 03/23 46", "S": "41 30 10 01 02 13 33 44 45 36 16 05", "T": "00 40/20 26", "U": "00 05 16 36 45 40", "V": "00 26 40", "X": "00 46/40 06", "Y": "00 23 40/23 26", "Z": "00 40 06 46",
    "0": "10 01 05 16 36 45 41 30 10", "1": "11 20 26/16 36", "2": "01 10 30 41 42 06 46", "3": "00 40 23 33 44 45 36 16 05", "4": "36 30 04 44", "5": "40 00 03 33 44 45 36 06", "6": "40 20 02 05 16 36 45 44 33 03",
    "7": "00 40 16", "8": "10 01 02 13 33 44 45 36 16 05 04 13/33 42 41 30 10", "9": "43 13 02 01 10 30 41 44 26 06", "%": "06 40/00 10 11 01 00/35 45 46 36 35", " ": "00", ".": "25 26", ":": "21 22/25 26"}.items()}
def rotulo(x, y, s, alto, c, g=2.8):
    """Escribe `s` con la esquina de arriba a la izquierda en x, y."""
    u = alto / 6; d = "".join("M" + "L".join(f"{x + i * u * 5.6 + a * u:.1f} {y + b * u:.1f}" for a, b in t) for i, q in enumerate(s) for t in TRAZOS.get(q, [])if len(t) > 1)
    return f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{g}" stroke-linecap="round" stroke-linejoin="round"/>'
def largo(s, alto): return (len(s) * 5.6 - 1.6) * alto / 6

def curva(p, cerrada=False, n=7):
    """Pasa una curva suave por los puntos."""
    q = [p[-1], *p, p[0], p[1]] if cerrada else [p[0], *p, p[-1]]; s = []
    for a, b, c, d in zip(q, q[1:], q[2:], q[3:]):
        for i in range(n):
            t = i / n; s.append(tuple(.5 * (2 * b[k] + (c[k] - a[k]) * t + (2 * a[k] - 5 * b[k] + 4 * c[k] - d[k]) * t * t + (3 * b[k] - a[k] - 3 * c[k] + d[k]) * t ** 3) for k in (0, 1)))
    return s if cerrada else [*s, p[-1]]
def tubo(eje, ancho):
    """Los dos bordes de un caño que sigue el eje."""
    A, B = [], []
    for i, (x, y) in enumerate(eje):
        (a, b), (c, d) = eje[max(0, i - 1)], eje[min(len(eje) - 1, i + 1)]; l = math.hypot(c - a, d - b) or 1; nx, ny = (b - d) / l * ancho / 2, (c - a) / l * ancho / 2
        A.append((x + nx, y + ny)); B.append((x - nx, y - ny))
    return A, B

def maquina(k, tema, nucleos, n):
    fo, ti, gr, ac = tema; ch, al = entre(CHAPA, k)[0], calor(k); m = max(0, (k - .42) / .58); hielo = max(0, (.27 - k) / .27); late = n if k > .3 else 0; o = []
    def D(p):
        """Lo que está sobre la base se ablanda: se panza, se inclina y se asienta."""
        x, y = p; H = min(1.2, max(0, (786 - y) / 600)); b = math.sin(min(1, H / .75) * math.pi)
        return 430 + (x - 430) * (1 + m * .19 * b) + m * (52 * H * H + 9 * H * math.sin(y / 50 + late * .5)), y + m * H * (56 + 24 * math.sin(x / 85 + 1 + late * .35))
    def L(p, relleno="none", trazo=ti, g=5.5, cerrar=True, extra="", d=True):
        o.append(f'<path d="M' + "L".join("%.1f %.1f" % (D(q) if d else q) for q in p) + ("Z" if cerrar else "") + f'" fill="{relleno}" stroke="{trazo}" stroke-width="{g}" stroke-linejoin="round" stroke-linecap="round" {extra}/>')
    def caja(x, y, w, h, **z): L([(x + w * a / 6, y) for a in range(7)] + [(x + w - w * a / 6, y + h) for a in range(7)], **z)
    corre = 9 + 9 * k   # con el calor, las tintas también se corren de registro

    # ---- formas de la caldera
    der = curva([(560, 322), (612, 372), (655, 470), (668, 570), (640, 668), (560, 738)], n=9); izq = [(860 - x, y) for x, y in der]
    cuerpo = [*der, *izq[::-1]]
    dentro = [(430 + (x - 430) * .845, 548 + (y - 548) * .855) for x, y in cuerpo]
    px, py = -58 * m, 62 * m * m   # la boca del tiro se vence
    tiro = curva([(332, 340), (322, 262), (258 + px * .3, 226 + py * .1), (212 + px * .75, 196 + py * .35), (206 + px, 128 + py)]); tA, tB = tubo(tiro, 62)
    pico = curva([(212, 566), (150, 560), (112, 584), (104, 640)]); pA, pB = tubo(pico, 44)
    caño = curva([(640, 660), (716, 690), (806, 706)]); cA, cB = tubo(caño, 26)

    # ---- primera tinta: planos de color, corridos
    co = f'opacity=".9" transform="translate({corre:.1f} {corre * .75:.1f})"'
    for f in ([*tA, *tB[::-1]], [*pA, *pB[::-1]], cuerpo): L(f, al if k > .34 else mezcla(fo, al, .55), "none", 0, extra=co)
    o.append(f'<path d="M66 806H894V914H66Z" fill="{mezcla(fo, ac, .42)}" {co}/>')
    for f in ([*tA, *tB[::-1]], [*pA, *pB[::-1]], [*cA, *cB[::-1]], cuerpo): L(f, ch)
    # sombra de máquina: rayas en el lado derecho de caños y en el fleje
    for i in range(3, len(tA) - 1): (a, b), (c, d) = tA[i], tB[i]; L([(c, d), (c + (a - c) * .34, d + (b - d) * .34)], g=2.4, cerrar=False)

    # ---- paredes cortadas: rayado a 45 grados entre los dos bordes
    def cruza(p, c, s):  # cortes de la recta x + s*y = c con el contorno
        r = []
        for (a, b), (x, y) in zip(p, [*p[1:], p[0]]):
            u, v = a + s * b - c, x + s * y - c
            if (u <= 0) != (v <= 0): t = u / (u - v); r.append((a + (x - a) * t, b + (y - b) * t))
        return sorted(r)
    raya = []
    for c in range(-60, 1500, 15):
        A, B = cruza(cuerpo, c, 1), cruza(dentro, c, 1)
        if len(A) == 2: raya += [(A[0], B[0]), (B[1], A[1])] if len(B) == 2 else [(A[0], A[1])]
    o.append('<path d="' + "".join("M%.1f %.1fL%.1f %.1f" % (*D(a), *D(b)) for a, b in raya) + f'" fill="none" stroke="{ti}" stroke-width="2.6"/>')

    # ---- la cámara: aire oscuro, metal que sube, resistencia
    negro = mezcla(ti, calor(.45), max(0, k - .4) * .75)
    L(dentro, negro)
    nivel = 672 - 178 * k; ola = [(x, nivel + (3 + 9 * m) * math.sin(x / 34 + late * .8)) for x in range(238, 623, 8)]
    bajo = [q for q in dentro if q[1] > nivel + 2]; bajo.sort(key=lambda q: math.atan2(q[1] - nivel, q[0] - 430))
    x0, x1 = min(q[0] for q in bajo), max(q[0] for q in bajo); ola = [q for q in ola if x0 < q[0] < x1]
    o.append(f'<defs><linearGradient id="m" gradientUnits="userSpaceOnUse" x1="0" y1="{nivel:.0f}" x2="0" y2="720"><stop offset="0" stop-color="{calor(min(1, k + .16))}"/><stop offset="1" stop-color="{calor(max(0, k * .72))}"/></linearGradient></defs>')
    L([*ola, *bajo], "url(#m)", ti, 4)
    L([(x + 4, y + 13) for x, y in ola[3:-3]], trazo=calor(min(1, k * 1.7)), g=5, cerrar=False, extra='stroke-dasharray="46 16 14 22"')
    for i in range(int(2 + 9 * k)):  # burbujas
        f = (i * .37 + late * .11) % 1; x = 292 + (i * 97) % 276; y = 700 - f * (690 - nivel); r = 4 + 9 * k * f
        if y > nivel + r + 8: x, y = D((x, y)); o.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.1f}" fill="none" stroke="{ti}" stroke-width="2.8"/>')
    zig = [(284, 420), (284, 470)]
    for i in range(9): a = 300 + i * 32.5; f = 21 * m * math.sin((i + .5) / 9 * math.pi); zig += [(a, 392 + f), (a + 16, 478 + f * 1.7)]
    zig = zig[2:]
    for c, g in ((ti if k > .3 else ch, 21), (calor(min(1, k * 1.15)), 12.5), (calor(min(1, k * 1.5)) if k > .3 else mezcla(al, "#FFFFFF", .6), 4)): L(zig, trazo=c, g=g, cerrar=False)
    if k > .5:  # el calor que sale de la resistencia
        for i in range(5): x = 316 + i * 58; L(curva([(x, 384), (x + 7, 372), (x - 5, 360), (x + 4, 348)], n=4), trazo=calor(1), g=3.4, cerrar=False)

    # ---- fleje, remaches y tapa
    for x, y in [q for q in der[3::6]] + [q for q in izq[3::6]]:
        x, y = D((430 + (x - 430) * .923, 548 + (y - 548) * .93)); o.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="7.5" fill="{ch}" stroke="{ti}" stroke-width="3.6"/>')
    caja(292, 306, 276, 26, relleno=ch); caja(276, 330, 308, 14, relleno=ti)
    # bocas de los caños
    (a, b), (c, d) = tA[-1], tB[-1]; caja(159 + px, 106 + py, 94, 24, relleno=ti); caja(170 + px, 90 + py, 72, 18, relleno=ch)
    caja(80, 636, 50, 16, relleno=ti)

    # ---- la sartén y el huevo
    cae = m * 86; mango = curva([(560, 268), (610, 262), (664 - 40 * m, 262 + cae * .5), (706 - 92 * m, 266 + cae * 1.35)]); mA, mB = tubo(mango, 19)
    L([*mA, *mB[::-1]], ti)
    borde = [(464 + 112 * math.cos(t / 20 * math.pi), 262 + 27 * math.sin(t / 20 * math.pi)) for t in range(40)]
    L([(352 + 0, 262), (366, 288), (396, 302), (532, 302), (562, 288), (576, 262)], ch); L(borde, mezcla(ti, calor(.42), max(0, k - .7) * 2.6))
    if k < .3:  # huevo entero, con escarcha
        q = [(464 + 38 * math.cos(t / 16 * math.pi) * (1 - .16 * -math.sin(t / 16 * math.pi)), 216 + 50 * math.sin(t / 16 * math.pi)) for t in range(32)]
        L([(x + 7, y + 5) for x, y in q], mezcla(fo, al, .7), "none", 0); L(q, "#FFFDF4"); L(curva([(446, 236), (440, 212), (450, 192)], n=5), g=2.8, cerrar=False)
    else:
        quema = max(0, (k - .7) / .3); cl = entre([(0, "#FFFDF4"), (.5, "#A85A22"), (1, "#1D0E08")], quema)[0]; ye = entre([(0, "#FFB400"), (.5, "#B8540F"), (1, "#5A2408")], quema)[0]
        q = curva([(464 + (80 + 13 * math.sin(i * 2.4)) * math.cos(i / 9 * math.tau), 259 + (18 + 3 * math.sin(i * 3.1)) * math.sin(i / 9 * math.tau)) for i in range(9)], True, 5); L(q, cl, g=4)
        L([(470 + 31 * math.cos(t / 12 * math.pi), 255 - (22 if t > 12 else 11) * abs(math.sin(t / 12 * math.pi)) * (1 if t > 12 else -1)) for t in range(24)], ye, g=4)
        if quema < .5: L(curva([(452, 247), (460, 240), (470, 238)], n=4), trazo="#FFFFFF", g=4.5, cerrar=False)

    # ---- patas de resorte, vencidas por el calor
    for x in (322, 430, 538):
        x0, y0 = D((x, 738 - 5 * abs(x - 430) / 108 * 3)); y0 += 4; N = 7
        o.append(f'<path d="M' + "L".join(f"{x0 + (x - x0) * i / N + (0 if i in (0, N) else 21 if i % 2 else -21):.1f} {y0 + (804 - y0) * i / N:.1f}" for i in range(N + 1)) + f'" fill="none" stroke="{ti}" stroke-width="6.5" stroke-linejoin="round"/>')

    # ---- balde: junta lo que gotea el pico
    lleno = 52 * min(1, k * 1.15); bx = D((104, 640))[0]
    o.append(f'<path d="M58 716L72 802H146L160 716Z" fill="{ch}"/>')
    if k > .3:
        o.append(f'<path d="M{72 - lleno * .16:.1f} {802 - lleno:.1f}L72 802H146L{146 + lleno * .16:.1f} {802 - lleno:.1f}Z" fill="{al}"/>')
        for j in range(3):
            f = (late * .23 + j / 3) % 1; y = 662 + f * (120 - lleno); r = 7 + 5 * k
            if j / 3 < k: o.append(f'<path d="M{bx:.1f} {y - r * 2.3:.1f}C{bx + r * .4:.1f} {y - r:.1f} {bx + r:.1f} {y - r * .4:.1f} {bx + r:.1f} {y + r * .2:.1f}A{r:.1f} {r:.1f} 0 0 1 {bx - r:.1f} {y + r * .2:.1f}C{bx - r:.1f} {y - r * .4:.1f} {bx - r * .4:.1f} {y - r:.1f} {bx:.1f} {y - r * 2.3:.1f}Z" fill="{calor(min(1, k + .1))}" stroke="{ti}" stroke-width="4"/>')
    o.append(f'<path d="M58 716L72 802H146L160 716M52 716H166" fill="none" stroke="{ti}" stroke-width="6" stroke-linecap="round"/><path d="M68 740H150M74 776H144" stroke="{ti}" stroke-width="2.4"/>')

    # ---- base con un fusible por núcleo
    u = [min(1, max(0, v)) for v in nucleos] or [k]
    if len(u) > 16: p = math.ceil(len(u) / 16); u = [sum(u[i:i + p]) / len(u[i:i + p]) for i in range(0, len(u), p)]
    o.append(f'<path d="M66 806H894V914H66Z" fill="{ch}" stroke="{ti}" stroke-width="6" stroke-linejoin="round"/><path d="M66 822H894M66 898H894" stroke="{ti}" stroke-width="5"/>')
    paso = 812 / len(u); w = min(44, paso * .66)
    for i, v in enumerate(u):
        x = 74 + paso * (i + .5); a = x - w / 2; h = 46 * v; c = calor(.2 + .8 * v)
        o.append(f'<path d="M{a:.1f} 838H{a + w:.1f}V882H{a:.1f}Z" fill="{mezcla(ti, ch, .12)}"/><path d="M{a:.1f} {883 - h:.1f}H{a + w:.1f}V883H{a:.1f}Z" fill="{c}"/>')
        s = 15 * v; hilo = f"M{x:.1f} 838C{x - s:.1f} 850 {x + s:.1f} 868 {x:.1f} 882" if v < .93 else f"M{x:.1f} 838L{x - 5:.1f} 852M{x:.1f} 882L{x + 5:.1f} 870"  # a tope, el hilo se corta
        o.append(f'<path d="{hilo}" fill="none" stroke="{ch if h < 26 else ti}" stroke-width="3.4" stroke-linecap="round"/><path d="M{a:.1f} 838H{a + w:.1f}V882H{a:.1f}Z" fill="none" stroke="{ti}" stroke-width="3.4"/>')
        o.append(f'<path d="M{a - 2:.1f} 829H{a + w + 2:.1f}V840H{a - 2:.1f}ZM{a - 2:.1f} 880H{a + w + 2:.1f}V891H{a - 2:.1f}Z" fill="{ti}"/>')

    # ---- termómetro: la escala es el uso del procesador
    y = lambda t: 640 - t * 478; tx = 806
    L([*cA, *cB[::-1]], ch)
    o.append(f'<path d="M{tx - 23} 650V150A23 23 0 0 1 {tx + 23} 150V650A50 50 0 1 1 {tx - 23} 650Z" fill="{mezcla(fo, ac, .42)}" {co}/><path d="M{tx - 23} 650V150A23 23 0 0 1 {tx + 23} 150V650A50 50 0 1 1 {tx - 23} 650Z" fill="{ch}" stroke="{ti}" stroke-width="6"/>')
    r = calor(max(.42, k)) if k > .24 else ac
    o.append(f'<path d="M{tx - 11} 660V{y(k):.1f}A11 11 0 0 1 {tx + 11} {y(k):.1f}V660Z" fill="{r}"/><circle cx="{tx}" cy="692" r="37" fill="{r}"/><path d="M{tx - 22} 690A22 22 0 0 1 {tx - 8} 671" fill="none" stroke="{ch}" stroke-width="6" stroke-linecap="round"/>')
    o.append('<path d="' + "".join(f"M{tx - 28} {y(i / 20):.1f}h{-22 if i % 10 == 0 else -13 if i % 2 == 0 else -7}" for i in range(21)) + f'" stroke="{ti}" stroke-width="3"/>')
    for v in (0, 50, 100): s = str(v); o.append(rotulo(tx - 58 - largo(s, 21), y(v / 100) - 10.5, s, 21, ti))
    s = f"{round(k * 100)}"; Y = y(k); W = largo(s, 38) + 26
    o.append(f'<path d="M{tx + 13} {Y:.1f}L{tx + 38} {Y - 30:.1f}H{min(955, tx + 38 + W):.1f}V{Y + 30:.1f}H{tx + 38}Z" fill="{ti}" stroke="{ti}" stroke-width="5" stroke-linejoin="round"/>' + rotulo(tx + 48, Y - 19, s, 38, fo, 5))

    # ---- vapor: globos que suben del tiro y chorros por la junta
    def nube(x, y, r, q):
        g = "".join(f"A{r * .52:.1f} {r * .52:.1f} 0 0 1 {x + r * math.cos((i + 1) / 6 * math.tau + q):.1f} {y + r * .8 * math.sin((i + 1) / 6 * math.tau + q):.1f}" for i in range(6))
        o.append(f'<path d="M{x + r * math.cos(q):.1f} {y + r * .8 * math.sin(q):.1f}{g}Z" fill="{mezcla(ch, "#FFFFFF", .5)}" stroke="{ti}" stroke-width="4.2" stroke-linejoin="round"/>')
    bx, by = D((206 + px, 92 + py))
    if k > .22:
        N = 1 + int(5 * k)
        for f, i in sorted(((i / N + late * .07) % 1, i) for i in range(N))[::-1]:
            r = (12 + 34 * f) * (.6 + .55 * k); x = bx + 26 * math.sin(f * 4 + i) + 62 * f * k
            if f < .97: nube(max(r * 1.55 + 3, x), max(r * 1.4 + 3, by - 14 - f * (by - 30)), r, i)
    if k > .62:
        for x0, y0, s, t in ((228, 420, -1, .5),):
            x0, y0 = D((x0, y0))
            for i in range(3): f = (i / 3 + late * .13 + t) % 1; nube(x0 + s * (10 + 34 * f), y0 - 66 * f, (8 + 13 * f) * (k + .1), i)
    if k > .86:  # remaches que saltan
        for a, b, c, d in ((250, 352, 212, 322), (238, 372, 192, 356)): o.append(f'<path d="M{a} {b}L{c + 14} {d + 11}" stroke="{ti}" stroke-width="3.4" stroke-dasharray="9 7"/><circle cx="{c}" cy="{d}" r="8.5" fill="{ch}" stroke="{ti}" stroke-width="4"/>')

    # ---- frío: carámbanos y nieve
    if hielo:
        bl = mezcla("#FFFFFF", al, .22)
        def carambanos(x, y, xs):
            for i, a in enumerate(xs): l = (20 + 23 * ((i * 7) % 5) / 4) * hielo + 4; X, Z = D((x + a, y)); o.append(f'<path d="M{X - 8:.1f} {Z:.1f}h17L{X + 1:.1f} {Z + l:.1f}Z" fill="{bl}" stroke="{ti}" stroke-width="3.2" stroke-linejoin="round"/>')
        carambanos(284, 344, range(0, 300, 21)); carambanos(82, 652, (4, 23, 42)); carambanos(172, 130, (0, 18, 56, 72)); carambanos(600, 268, (0, 20, 40, 62, 84)); carambanos(72, 914, range(6, 812, 38))
        for x, y0, w in ((206, 90, 40), (630, 258, 50)):
            h = 26 * hielo; o.append(f'<path d="M{x - w} {y0}C{x - w} {y0 - h * .7:.1f} {x - w * .5} {y0 - h * .6:.1f} {x - w * .3:.1f} {y0 - h:.1f}C{x} {y0 - h * 1.5:.1f} {x + w * .4:.1f} {y0 - h * 1.1:.1f} {x + w * .55:.1f} {y0 - h * .7:.1f}C{x + w} {y0 - h * .8:.1f} {x + w} {y0 - h * .3:.1f} {x + w} {y0}Z" fill="{bl}" stroke="{ti}" stroke-width="4"/>')

    # ---- referencias del manual
    def guia(x, y, a, b, s):
        X, Y = D((x, y)); w = largo(s, 21); fin = a + w + 8
        o.append(f'<circle cx="{X:.1f}" cy="{Y:.1f}" r="6" fill="{ac}" stroke="{fo}" stroke-width="2.4"/><path d="M{X:.1f} {Y:.1f}L{(p := (a, fin) if X < a else (fin, a))[0]:.1f} {b}H{p[1]:.1f}" fill="none" stroke="{ac}" stroke-width="3"/>' + rotulo(a + 5, b - 29, s, 21, ac, 3))
    guia(522, 254, 572, 150, "HUEVO"); guia(168, 556, 40, 470, "PICO")
    guia(268, 236, 44, 330, "TIRO")
    s = "UN FUSIBLE POR NUCLEO" if len(nucleos) <= 16 else "FUSIBLES DE LOS NUCLEOS"
    if not hielo: o.append(rotulo(74, 930, s, 20, ti, 2.8))
    for x, yy in ((40, 40), (920, 60)):  # marcas de registro de las dos tintas
        for c, dx in ((ac, corre * .6), (ti, 0)): o.append(f'<path d="M{x - 17 + dx:.1f} {yy + dx * .7:.1f}h34M{x + dx:.1f} {yy - 17 + dx * .7:.1f}v34" stroke="{c}" stroke-width="2.6"/><circle cx="{x + dx:.1f}" cy="{yy + dx * .7:.1f}" r="9" fill="none" stroke="{c}" stroke-width="2.6"/>')
    return "".join(o)

def chorro(k, ac, n):
    """Metal que cuelga de la barra: carámbanos en frío, gotas cada vez más largas y claras en caliente."""
    r, b, g = random.Random(5), barra(ac), []
    g.append(f'<defs><linearGradient id="g" gradientUnits="userSpaceOnUse" x1="0" y1="0" x2="0" y2="{12 + 24 * k:.0f}"><stop offset="0" stop-color="{b}"/><stop offset=".35" stop-color="{b}"/><stop offset=".7" stop-color="{calor(k * .72) if k > .3 else b}"/><stop offset="1" stop-color="{calor(k) if k > .3 else mezcla(b, "#7FC0DE", .75)}"/></linearGradient></defs>')
    x = 264
    while x < 3800:
        w, q, f = r.uniform(17, 40), r.random(), r.random(); m = x + w / 2; a, z = x, x + w
        if k < .25: l = 5 + 22 * q ** 1.5 * (1 - k * 2.4); p = f"M{a:.1f} 0H{z:.1f}L{m + 3:.1f} {l * .35:.1f}L{m:.1f} {l:.1f}L{m - 3.5:.1f} {l * .3:.1f}Z"
        else:
            film = 1.5 + 5 * k; l = film + 3 + (31 - film - 3) * min(1, q ** 1.7 * k * 1.25); c = min(w * .2, 2 + 2.6 * k + 1.5 * f); h = min(w * .3, c * 1.45); y = l - h
            p = f"M{a:.1f} 0H{z:.1f}V{film * .5:.1f}C{z:.1f} {film * 1.3:.1f} {m + c:.1f} {film:.1f} {m + c:.1f} {film + (y - film) * .55:.1f}C{m + c:.1f} {y - 2:.1f} {m + h:.1f} {y - 2:.1f} {m + h:.1f} {y:.1f}A{h:.1f} {h:.1f} 0 0 1 {m - h:.1f} {y:.1f}C{m - h:.1f} {y - 2:.1f} {m - c:.1f} {y - 2:.1f} {m - c:.1f} {film + (y - film) * .55:.1f}C{m - c:.1f} {film:.1f} {a:.1f} {film * 1.3:.1f} {a:.1f} {film * .5:.1f}Z"
            if k > .5 and q < .35:  # gotas sueltas, que caen
                t = (f + n * .19) % 1; y = l + 4 + t * 26
                if y < 31: g.append(f'<ellipse cx="{m:.1f}" cy="{y:.1f}" rx="{1.8 + 1.6 * k:.1f}" ry="{2.2 + 2.4 * k:.1f}" fill="{calor(k)}"/>')
        g.append(f'<path d="{p}" fill="url(#g)"/>'); x += w + 2.6
    return "".join(g)

def cuadro(e):
    c = min(1, max(0, e.cpu)); memo["t"] = t = c if memo["t"] is None else memo["t"] + (c - memo["t"]) * .22; k = round(t, 2)
    n = memo["nivel"] if e.n else sum(t > p for p in PASOS)
    while n < 4 and t > PASOS[n] + .035: n += 1       # sube y baja con margen, para que la letra no vaya y venga
    while n > 0 and t < PASOS[n - 1] - .035: n -= 1
    memo["nivel"] = n; tema = tuple(entre(TEMAS, k))
    return {"tema": tema, "goteo": goteo(chorro(k, tema[3], e.n)), "dibujo": dibujo(maquina(k, tema, e.nucleos, e.n)),
            "ajustes": {"rojo.uso": tema[3], "titulos.fuente": f"AQUI/fusible-{n}.ttf", "inicio.frase": f"CPU al {round(k * 100)} %. {FRASES[n]}"}}
