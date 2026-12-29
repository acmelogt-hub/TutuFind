"""Estaciones: una azotea con un árbol que brota, se llena, enrojece y se pela con el calendario del sur; el sol y la luna van donde están hoy."""
from viva import *
CADA = 8
AJUSTES = {"titulos.fuente": "Inter", "pestanas.lugar": "Arriba", "barra.forma": "Píldora", "gota.cae": "No"}
CAMBIA = ("inicio.frase", "pagina.ancho_columna")
LAT, LON, HUSO = math.radians(-34.6), -58.4, -3      # Buenos Aires
TINTA = "#1D2B30"

# ---- el cielo de verdad
def sol(dia, hora):
    """Declinación, ángulo horario, altura del sol, y a qué hora sale y se pone."""
    b = math.tau * (dia - 81) / 365; ecu = (9.87 * math.sin(2 * b) - 7.53 * math.cos(b) - 1.5 * math.sin(b)) / 60
    de = math.radians(23.44) * math.sin(math.tau * (dia + 284) / 365); medio = 12 + HUSO - LON / 15 - ecu
    ah = (hora - medio) * math.pi / 12
    return de, ah, altura(de, ah), medio - arco(de), medio + arco(de)
def altura(de, ah): return math.degrees(math.asin(math.sin(LAT) * math.sin(de) + math.cos(LAT) * math.cos(de) * math.cos(ah)))
def arco(de): return math.degrees(math.acos(max(-1, min(1, (math.sin(math.radians(-.833)) - math.sin(LAT) * math.sin(de)) / (math.cos(LAT) * math.cos(de)))))) / 15
def lugar(ah, alt): return 470 - 285 * math.sin(ah), 690 - 560 * math.sin(math.radians(alt))   # mirando al norte: sale por la derecha
def suave(f): f = max(0, min(1, f)); return f * f * (3 - 2 * f)
def entre(v, a, b): return suave((v - a) / (b - a))

# ---- trazos
def camino(p, cierra=True): return "M" + "L".join(f"{x:.0f} {y:.0f}" for x, y in p) + ("z" if cierra else "")
def forma(d, relleno, g=3.4, tinta=None): return f'<path d="{d}" fill="{relleno}"' + (f' stroke="{tinta or T}" stroke-width="{g}" stroke-linejoin="round"/>' if g else "/>")
def trazo(d, g=3, c=None): return f'<path d="{d}" fill="none" stroke="{c or T}" stroke-width="{g}" stroke-linecap="round" stroke-linejoin="round"/>'
def caja(x, y, w, h, c, g=3.4): return forma(f"M{x} {y}h{w}v{h}h{-w}z", c, g)
T = TINTA

# ---- el árbol: siempre el mismo; lo que cambia son las hojas
def crecer():
    r, ramas, puntas = random.Random(33), {}, []
    def copa(x, y):   # que la copa salga redonda y entre en el cuadro
        u, v = (x - 728) / 200, (y - 400) / 265; d = math.hypot(u, v)
        if y > 610 or d < .6: return x, y
        q = (.6 + .4 * (1 - math.exp(-(d - .6) / .55))) / d; return 728 + (x - 728) * q, 400 + (y - 400) * q
    def rama(x, y, a, L, n):
        if n > 7: puntas.append((*copa(x, y), a)); return
        k = 1 + (L > 60); u = [copa(x, y)]
        for i in range(k): a += r.uniform(-.13, .13); x += math.cos(a) * L / k; y += math.sin(a) * L / k; u.append(copa(x, y))
        ramas.setdefault(n, []).append(camino(u, False))
        if n > 2: puntas.append((*copa(x, y), a))
        for q in ((-1, 1) if n else (-1, .1, 1)):
            b = a + q * r.uniform(.28, .54); b += .16 * math.sin(-1.57 - b) * (n > 1)
            rama(x, y, b, L * (r.uniform(.72, .9) if n else r.uniform(.5, .6)), n + 1)
    rama(728, 905, -1.58, 225, 0)
    return ramas, [(min(930, x + r.gauss(0, 13)), y + r.gauss(0, 13), a + r.gauss(0, .7), r.random(), r.random()) for x, y, a in puntas for _ in range(2)]
RAMAS, HOJAS = crecer()
ANCHOS = [34, 21, 14, 10, 7, 5, 3.6, 2.6]
def follaje(d): return entre(d, 246, 366) if d > 200 else entre(d + 366, 246, 372) if d < 8 else 1 - entre(d, 78, 172)   # cuántas hojas, de 0 a 1
def hoja(x, y, a, s): c, n = math.cos(a) * s, math.sin(a) * s; return f"M{x:.0f} {y:.0f}q{c * .5 - n * .42:.0f} {n * .5 + c * .42:.0f} {c:.0f} {n:.0f}q{-c * .5 + n * .42:.0f} {-n * .5 - c * .42:.0f} {-c:.0f} {-n:.0f}z"

def nube(bultos, luces, sx, sy, T_):
    """Nube con volumen: tres manchas planas, cada una corrida hacia la luz, y unos rulos de tinta."""
    clara, media, sombra = luces; ys = [y for _, y, _ in bultos]; y0, y1 = min(ys), max(ys); xs = [x for x, *_ in bultos]; cx, mx = (min(xs) + max(xs)) / 2, (max(xs) - min(xs)) / 2 or 1
    def capa(c, k, g, que): return f'<g fill="{c}">' + "".join(f'<circle cx="{x + sx * r * k:.0f}" cy="{y + sy * r * k:.0f}" r="{max(1, r * g):.0f}"/>' for x, y, r in bultos if que(x, y, r)) + "</g>"
    def da(x, y, r): return (y1 - y) / (y1 - y0) * 1.25 + sx * (x - cx) / mx * .4 + ((x * 7 + y * 3) % 10) * .035     # cuánta luz le toca
    s = [capa(T_, 0, 1, lambda *_: False), f'<g fill="{T_}">' + "".join(f'<circle cx="{x:.0f}" cy="{y:.0f}" r="{r + 3.4:.0f}"/>' for x, y, r in bultos) + "</g>", capa(sombra, 0, 1, lambda *_: True),
         capa(media, .13, .87, lambda *q: da(*q) > .22), capa(clara, .2, .8, lambda *q: da(*q) > .62)]
    for i, (x, y, r) in enumerate(bultos):
        if i % 3 == 0 and .3 < da(x, y, r) < 1.25: s.append(f'<path d="M{x - r * .62:.0f} {y - r * .1:.0f}A{r * .66:.0f} {r * .66:.0f} 0 0 1 {x + r * .45:.0f} {y - r * .42:.0f}" fill="none" stroke="{T_}" stroke-width="2.2" stroke-linecap="round" opacity=".75"/>')
    return "".join(s)
def cumulo(sem, torres, base):
    """Un cúmulo: torres de vapor, cada una un racimo de bultos que se achican hacia el borde."""
    r, b = random.Random(sem), []
    for cx, w, h in torres:
        for k in range(int(w * h / 3600)):
            a, f = r.random() * math.tau, math.sqrt(r.random()); x, y = cx + math.cos(a) * f * w / 2, base - h / 2 + math.sin(a) * f * h / 2; q = (1.25 - .62 * f) * w * .21 * r.uniform(.8, 1.2)
            b.append((x, min(y, 722 - q), q))
        for k in range(5): b.append((cx + (k - 2) * w * .23, 722 - w * .19, w * .19))
    b = [(min(x, 926 - q), y, q) for x, y, q in b]
    return sorted((c for c in b if sum(math.hypot(c[0] - o[0], c[1] - o[1]) < .75 * (c[2] + o[2]) for o in b) > 3), key=lambda q: q[1])   # sin bultos sueltos
NUBES = [cumulo(12, ((210, 270, 380), (330, 300, 600), (440, 220, 330)), 690), cumulo(8, ((640, 230, 230), (780, 280, 330)), 700)]
CIRROS = [(700, 150, 210), (560, 250, 130), (820, 260, 120)]

def cielo_borde(r):
    p = []
    for a, b, n in (((74, 700), (58, 96), 9), ((58, 96), (884, 62), 12), ((884, 62), (902, 700), 9)):
        for i in range(n): f = i / n; p.append((a[0] + (b[0] - a[0]) * f + r.uniform(-6, 6), a[1] + (b[1] - a[1]) * f + r.uniform(-6, 6)))
    return camino([*p, (902, 760), (74, 760)])
CIELO = cielo_borde(random.Random(2))

def paisaje(e, alt, x, y, noche, ocaso, d, est):
    global T
    az = random.Random(e.ahora.toordinal()); T = mezcla(TINTA, "#0A1418", noche)
    def tono(c, k=1): return mezcla(mezcla(c, "#E8855A", .3 * ocaso * k), "#17323D", .7 * noche)
    v = ocaso * (1 - noche)
    arriba = mezcla(mezcla("#2F9299", "#3F7C93", ocaso), "#0F2A38", noche); abajo = mezcla(mezcla("#8CCBBE", "#F6B07A", ocaso), "#2C5560", noche)
    s = [f'<defs><linearGradient id="c" gradientUnits="userSpaceOnUse" x1="0" y1="80" x2="0" y2="700"><stop offset="0" stop-color="{arriba}"/><stop offset="1" stop-color="{abajo}"/></linearGradient></defs>', forma(CIELO, "url(#c)", 4)]
    if noche > .3:
        for i in range(90):
            a, b, q = az.uniform(80, 880), az.uniform(80, 600), az.choice((1.6, 1.6, 2.4, 3.4)); s.append(f'<circle cx="{a:.0f}" cy="{b:.0f}" r="{q}" fill="#F7EBCB" opacity="{min(1, noche * 1.1) * (.6 + q / 8):.2f}"/>')
    if alt > -3:
        c = mezcla("#FFF0C2", "#F2683C", ocaso)
        s.append(f'<circle cx="{x:.0f}" cy="{y:.0f}" r="108" fill="{c}" opacity=".16"/><circle cx="{x:.0f}" cy="{y:.0f}" r="84" fill="{c}" opacity=".25"/><circle cx="{x:.0f}" cy="{y:.0f}" r="{50 + 14 * ocaso:.0f}" fill="{c}" stroke="{T}" stroke-width="3.4"/>')
    # la luna de hoy: va detrás del sol según su fase; de día apenas se ve
    de, ah, *_ = sol(e.dia, e.hora); al = ah - e.luna * math.tau; dl = -de * math.cos((e.luna - .5) * math.tau) if abs(e.luna - .5) < .25 else de * math.cos(e.luna * math.tau); hl = altura(dl, al); lz = (1 - math.cos(e.luna * math.tau)) / 2
    if hl > 0 and lz > .03:
        mx, my = lugar(al, hl); R = 46; t = R * abs(math.cos(e.luna * math.tau)); crece = e.luna < .5; g = 1 if crece else 0
        panza = (e.luna < .25 or e.luna > .75); k = (g if panza else 1 - g)
        luz_ = f"M{mx:.0f} {my - R:.0f}A{R} {R} 0 0 {1 - g} {mx:.0f} {my + R:.0f}A{t:.1f} {R} 0 0 {k} {mx:.0f} {my - R:.0f}z"
        if noche > .3: s.append(f'<circle cx="{mx:.0f}" cy="{my:.0f}" r="{R}" fill="{mezcla(arriba, "#000000", .25)}"/><circle cx="{mx:.0f}" cy="{my:.0f}" r="92" fill="#F7EBCB" opacity="{.1 * lz:.2f}"/>')
        s.append(f'<path d="{luz_}" fill="{mezcla("#D8EDE2", "#F9EECF", noche)}" opacity="{.55 + .45 * noche:.2f}"/>')
        if noche > .3 and .3 < e.luna < .7: s.append("".join(f'<circle cx="{mx + a}" cy="{my + b:.0f}" r="{q}" fill="#D9C9A2"/>' for a, b, q in ((-14, -12, 9), (12, 8, 12), (-10, 18, 6))))
    else: mx, my = 900, 100
    # nubes: la luz les llega desde donde esté el sol o la luna
    lx, ly = (x, y) if alt > -3 else (mx, my); luces = [tuple(mezcla(mezcla(a, b, ocaso), n, noche) for a, b, n in (("#FBEBCB", "#FFD9AE", "#7C959B"), ("#EFD3AE", "#F0A184", "#557581"), ("#CFAE97", "#B87680", "#36545F"))) for _ in (0, 1)]
    corre = 26 * math.sin(e.ahora.toordinal() * 1.7 + e.hora * .8)
    for a, b, w in CIRROS: a += corre * 1.3; s.append(forma(f"M{a - w:.0f} {b}q{w * .3:.0f} -20 {w * .6:.0f} -14q{w * .2:.0f} -24 {w * .5:.0f} -10q{w * .3:.0f} -6 {w * .5:.0f} 12q{w * .3:.0f} 2 {w * .4:.0f} 12z", luces[0][1], 3))
    for i in (1, 0):
        cx, cy, _ = NUBES[i][len(NUBES[i]) // 2]; q = math.hypot(lx - cx, ly - cy) or 1; s.append(nube([(a + corre * (1 - i * .4), b, r) for a, b, r in NUBES[i]], luces[i], (lx - cx) / q, min(-.35, (ly - cy) / q), T))
    # el barrio
    prende = az.sample(range(60), 60); hay_luz = int(34 * noche * (1 - .75 * entre(e.hora if e.hora < 12 else 0, .5, 3.5))); n = 0
    p, m = [(74, 780)], []
    for w, h, extra in ((70, 640, 0), (86, 596, 1), (54, 655, 0), (98, 612, 2), (60, 662, 0), (84, 628, 1), (70, 590, 0), (90, 650, 2), (66, 618, 0), (80, 640, 1), (70, 605, 0)):
        a = p[-1][0]; p += [(a, h), *([(a + 18, h), (a + 18, h - 30), (a + 44, h - 30), (a + 44, h)] if extra == 1 else [(a + w / 2, h - 26)] if extra == 2 else []), (a + w, h)]
        for i in range(2): m.append((a + 14 + i * 26, h + 20)); m.append((a + 14 + i * 26, h + 52))
    s.append(forma(camino([*p, (p[-1][0], 780)]), tono("#6F9C99"), 3))
    for i, (a, b) in enumerate(m[:44]): s.append(f'<rect x="{a:.0f}" y="{b}" width="13" height="17" fill="{"#FFCB6B" if prende.index(i) < hay_luz else tono("#4F7B7E")}"/>')
    # postes y cables, que se van del cuadro
    def poste(a, b, k):
        s.append(forma(f"M{a - 7 * k} 790L{a - 5 * k} {b}h{10 * k}L{a + 7 * k} 790z", tono("#8A6B52"), 3))
        for j, w in ((22, 62), (58, 50)): s.append(caja(a - w * k, b + j * k, 2 * w * k, 9 * k, tono("#7A5B45"), 3)); s.append("".join(caja(a + q * w * k - 4 * k, b + j * k - 13 * k, 8 * k, 13 * k, tono("#E9DDBF"), 2.4) for q in (-.88, -.45, .45, .88)))
    A, B = (356, 262, 1.15), (598, 432, .72); cables = []
    for i, (q, j, w) in enumerate((q, j, w) for j, w in ((8, 62), (44, 50)) for q in (-.88, -.45, .45, .88)):
        a, b = [(P[0] + q * w * P[2], P[1] + j * P[2] - 0) for P in (A, B)]; cables += [((6, 178 + i * 13), a, 44), (a, b, 46), (b, (948, 420 + i * 9), 40)]
    s.append(trazo("".join(f"M{a[0]:.0f} {a[1]:.0f}Q{(a[0] + b[0]) / 2:.0f} {(a[1] + b[1]) / 2 + c:.0f} {b[0]:.0f} {b[1]:.0f}" for a, b, c in cables), 2.6))
    poste(*B); poste(*A); s.append(caja(372, 352, 40, 62, tono("#A9B7AE"), 3) + trazo("M380 362v42M390 362v42M400 362v42", 2.4))
    if est in (0, 3) and noche < .6:            # pájaros en el cable, otros cada día
        for i in range(az.randrange(4, 9)):
            f = az.uniform(.08, .86); a, b, c = cables[az.choice((0, 3, 6))]; X = (1 - f) ** 2 * a[0] + 2 * f * (1 - f) * (a[0] + b[0]) / 2 + f * f * b[0]; Y = (1 - f) ** 2 * a[1] + 2 * f * (1 - f) * ((a[1] + b[1]) / 2 + c) + f * f * b[1]; g = az.choice((-1, 1))
            s.append(f'<path d="M{X - 9 * g:.0f} {Y - 1:.0f}q{-8 * g} 8 {-13 * g} 15l{12 * g} -8q{16 * g} 2 {17 * g} -14l{6 * g} -2l{-6 * g} -4q{-6 * g} -7 {-11 * g} 0z" fill="{T}"/>')
    # la azotea
    teja, muro = tono("#C2623F"), tono("#E8CFA6")
    s.append(trazo("M96 742V486M60 506h72M68 526h56M76 546h40M96 486l-26 -14M96 486l26 -14", 4))                       # antena
    s.append(caja(150, 690, 18, 66, muro) + caja(244, 690, 18, 66, muro) + caja(140, 676, 132, 16, tono("#CDB68E")))         # tanque de agua
    s.append(forma("M150 676V570q56 -34 112 0V676z", tono("#4E8E93")) + trazo("M150 596q56 -22 112 0M150 640q56 -10 112 0", 3) + forma("M186 552q20 -14 40 0v8h-40z", tono("#356B72")) + trazo("M164 612v50M176 608v30", 3, tono("#8CC3BD")) + trazo("M262 660h16v90", 6))
    # la ropa del tiempo que hace
    s.append(trazo("M318 742V588M560 742V588M306 594h26M548 594h26", 5) + trazo("M318 594Q440 622 560 594", 2.6))
    viento = 5 * math.sin(e.n * .7); c1, c2, c3 = tono("#D5563A"), tono("#F2E6C8"), tono("#E3A93B")
    def cuelga(a, w): q = (a - 318) / 242; return a, 594 + 4 * 14 * q * (1 - q), w
    if est in (0, 3):    # remera, malla y toalla
        a, b, w = cuelga(344, 60); s.append(forma(f"M{a} {b:.0f}l-16 24l14 10l5 -7l{viento:.0f} 56h48l{-viento:.0f} -56l5 7l14 -10l-16 -24l-16 -2q-11 12 -22 2z", c1) + trazo(f"M{a + 8 + viento * .5:.0f} {b + 52:.0f}h42M{a + 7 + viento * .4:.0f} {b + 40:.0f}h43", 4, c2))
        a, b, w = cuelga(424, 46); s.append(forma(f"M{a} {b:.0f}h46l{4 + viento:.0f} 42h-22l-5 -18l-5 18h-22z", tono("#2F7F86")) + "".join(f'<circle cx="{a + i + 2:.0f}" cy="{b + j:.0f}" r="3.4" fill="{c2}"/>' for i, j in ((9, 12), (22, 9), (35, 13), (6, 28), (40, 28))))
        a, b, w = cuelga(490, 50); s.append(forma(f"M{a} {b:.0f}h50l{viento:.0f} 96h-50z", c3) + "".join(trazo(f"M{a + viento * j / 96 + 2:.0f} {b + j:.0f}h46", 6, c2) for j in (20, 44, 68)))
    else:                # buzo, medias y bufanda
        a, b, w = cuelga(350, 60); s.append(forma(f"M{a} {b:.0f}l-20 70l15 4l12 -40l{viento:.0f} 60h46l{-viento:.0f} -60l12 40l15 -4l-20 -70l-16 -2q-14 10 -28 2z", tono("#3E7C6B")) + trazo(f"M{a + 8 + viento * .5:.0f} {b + 40:.0f}l7 8l7 -8l7 8l7 -8l7 8l7 -8", 4, c2))
        for a_, c in ((434, c1), (462, c1), (488, c3)): a, b, w = cuelga(a_, 16); s.append(forma(f"M{a} {b:.0f}h16v34q0 6 {-10 + viento * .4:.0f} 14q-14 6 -18 -4q-1 -6 12 -14z", c) + trazo(f"M{a + 2} {b + 9:.0f}h12", 4, c2))
        a, b, w = cuelga(522, 24); s.append(forma(f"M{a} {b:.0f}h22l{viento:.0f} 118h-22z", c2) + "".join(trazo(f"M{a + viento * j / 118 + 2:.0f} {b + j:.0f}h18", 7, c1) for j in (22, 46, 70, 94)))
    # frente de ladrillo, que se corta en escalones
    paso_ = [(40, 742), (40, 806), (62, 806), (62, 838), (96, 838), (96, 870), (150, 870), (150, 902), (236, 902), (236, 886), (300, 886), (300, 918), (402, 918), (402, 902), (470, 902), (470, 934), (560, 934), (560, 902), (640, 902), (640, 870), (846, 870), (846, 838), (900, 838), (900, 806), (926, 806), (926, 742)]
    s.append(forma(camino(paso_), teja, 4)); r = random.Random(5); lineas, otros = [], []
    def piso(x_): return max(b_ for (a_, b_), (c_, d_) in zip(paso_, paso_[1:]) if b_ == d_ and min(a_, c_) - .1 <= x_ <= max(a_, c_) + .1)
    for i, j in enumerate(range(774, 934, 16)):
        x_ = 40 + (i % 2) * 17
        while x_ < 926:
            if j + 16 <= piso(min(925, max(41, x_ + 2))) and j + 16 <= piso(min(925, x_ + 32)):
                if r.random() < .16: otros.append(f"M{x_ + 2:.0f} {j + 2}h30v12h-30z")
                if x_ > 890: x_ += 34; continue
                if r.random() < .8: lineas.append(f"M{x_ + 3 + r.random() * 5:.0f} {j}h{17 + r.random() * 11:.0f}")
                if r.random() < .75: lineas.append(f"M{x_:.0f} {j + 2}v11")
            x_ += 34
    s.append(forma("".join(otros), tono("#A74B32"), 0) + trazo("".join(lineas), 2, mezcla(teja, T, .62)))
    s.append(caja(28, 742, 910, 26, muro, 4) + trazo("M34 760h898", 2.4, mezcla(muro, T, .4)))
    s.append(caja(440, 806, 92, 66, tono("#3C5A5E") if noche < .5 or e.hora < 6 and e.hora > 1 else "#FFCB6B") + trazo("M486 806v66M440 838h92", 3.4) + caja(430, 870, 112, 11, muro))
    # macetas
    verde = [mezcla(tono(a), tono("#8B7B52"), .75 if est == 2 else 0) for a in ("#4F8A4B", "#7DA653")]
    for a, k in ((596, 1.), (646, .8)): s.append(trazo("".join(f"M{a} {708}q{q * 14 * k:.0f} {-34 * k:.0f} {q * 30 * k:.0f} {(-30 - 14 * (2 - abs(q))) * k:.0f}" for q in (-1.4, -.7, 0, .7, 1.4)), 9 * k, T) + trazo("".join(f"M{a} {708}q{q * 14 * k:.0f} {-34 * k:.0f} {q * 30 * k:.0f} {(-30 - 14 * (2 - abs(q))) * k:.0f}" for q in (-1.4, -.7, 0, .7, 1.4)), 4.5 * k, verde[k < 1]) + forma(f"M{a - 20 * k} 706h{40 * k}l{-6 * k} 36h{-28 * k}z", tono("#D98A4E")))
    # humo de estufa y escarcha en invierno
    if est == 2:
        s.append(trazo("M44 742h880", 7, mezcla("#F4FAF6", "#9FC0C8", noche)) + trazo("".join(f"M{a} 768v{az.randrange(6, 22)}" for a in range(50, 925, 13)), 4, mezcla("#F4FAF6", "#9FC0C8", noche)))
    # ---- el árbol
    corteza = tono("#7C5A48"); s.append("".join(trazo("".join(RAMAS[i]), ANCHOS[i] + 6.5) for i in range(6)) + trazo("".join(RAMAS[6] + RAMAS[7]), 3.4))
    s.append("".join(trazo("".join(RAMAS[i]), ANCHOS[i], corteza) for i in range(6)) + trazo("M718 890q4 -60 -4 -110M734 880q6 -50 -2 -90M725 770q4 -24 0 -40", 2.6))
    s.append(forma("M692 908q-26 8 -44 26q30 -8 46 -6q-10 14 -14 30q22 -22 36 -28q14 12 20 28q2 -20 0 -30q20 -2 52 8q-20 -22 -46 -28z", corteza))
    F = follaje(d); rojo = entre(d, 58, 108) if d < 200 else 0; joven = 1 - entre(d if d > 200 else d + 366, 270, 350) if d > 200 else 0
    dibujar = [h for h in HOJAS if h[3] < F]
    if F > .3:                                     # la masa oscura de adentro
        c = mezcla(mezcla("#2F6B4F", "#6B8B3A", joven), "#8E2F22", rojo); s.append(f'<g fill="{tono(c)}">' + "".join(f'<circle cx="{h[0]:.0f}" cy="{h[1]:.0f}" r="{16 * F:.0f}"/>' for h in dibujar[::3] if h[3] < F * .7) + "</g>")
    verdes, tiernas, rojas = ("#3F8757", "#5BA060", "#8DBB62", "#2F7552"), ("#A9C957", "#C6D86A", "#8DB94E", "#DCE28A"), ("#DB4A2B", "#E8743A", "#B32D28", "#EFA83C")
    grupos = {}
    for X, Y, a, u, w in dibujar:
        k = int(w * 4); c = rojas[k] if u * .6 + w * .4 > 1 - rojo * 1.02 else tiernas[k] if joven > w * .9 + .05 else verdes[k]
        q = 1 if u < F - .08 or d < 200 else .5 + .5 * (F - u) / .08; grupos.setdefault(c, []).append(hoja(X, Y, a + .12 * math.sin(e.n * .6 + X * .02), (22 + 10 * w) * q))
    for c in sorted(grupos, key=luz, reverse=rojo > .4): s.append(forma("".join(grupos[c]), tono(c, .5), 1.9, mezcla(tono(c, .5), T, .72)))
    if 225 < d < 335:                              # brotes, en las puntas que todavía no abrieron
        s.append(f'<g fill="{tono("#B9D45C")}" stroke="{T}" stroke-width="2">' + "".join(f'<circle cx="{X:.0f}" cy="{Y:.0f}" r="{2.5 + 3 * w:.1f}"/>' for X, Y, a, u, w in HOJAS if F < u < F + entre(d, 225, 275) * .5) + "</g>")
    if est == 1:                                   # las que caen, y las que ya están en la azotea
        s.append(forma("".join(hoja((680 - i * 53 + e.n * 5 * (1 + i % 3 * .3)) % 640 + 220 + 26 * math.sin(e.n * .5 + i * 2), 520 + (i * 97 + e.n * (9 + i % 4 * 2)) % 250, e.n * .4 + i, 22) for i in range(9)), tono("#E9803A", .5), 2))
        caidas = [(az.uniform(40, 930), az.uniform(0, 3.14)) for _ in range(int(80 * (1 - F)))]
        for k in range(3): s.append(forma("".join(hoja(X, 741, -a, 20) for X, a in caidas[k::3]), tono(rojas[k], .5), 2))
    return "".join(s)

# ---- lo que cuelga de la barra
def colgantes(est, tema, d, dia):
    r, b, s, x = random.Random(dia), barra(tema[3]), [], 4; osc = luz(tema[0]) < 128; t = tema[1]; f = follaje(d)
    while x < 3790:
        if est == 1:        # hojas que se van soltando
            L = r.randrange(2, 8); a = 1.57 + r.uniform(-.4, .4); c = r.choice(("#D8492B", "#E9803A", "#E0A233")); g = 14 + r.random() * 4
            if r.random() < .2 + .8 * f: s.append(f'<path d="M{x + 10} 0v{L}" stroke="{b}" stroke-width="2.4"/><path d="{hoja(x + 10, L - 2, a, g)}" fill="{c}" stroke="{b}" stroke-width="1.6"/>')
            else: s.append(f'<path d="M{x + 10} 0v{L * .5}" stroke="{b}" stroke-width="2.4"/>')
            x += r.randrange(24, 34)
        elif est == 3:      # brotes: más largos cuanto más avanza la primavera
            k = 1 + int(entre(d, 240, 330) * 3.99); y, u = 0, ""
            s.append(f'<path d="M{x + 12} 0q{r.choice((-3, 3))} {k * 4} 0 {k * 6 + 1}" stroke="{b}" stroke-width="2.6" fill="none"/>')
            for i in range(k): q = 1 if i % 2 else -1; u += hoja(x + 12, 1 + i * 6, 1.57 - q * 1.05, 11)
            s.append(f'<path d="{u}" fill="{"#B4CF6E" if osc else "#8DB94E"}" stroke="{b}" stroke-width="1.3"/><circle cx="{x + 12}" cy="{k * 6 + 1}" r="2.6" fill="{b}"/>'); x += r.randrange(30, 46)
        elif est == 2:      # escarcha: carámbanos finos con filo claro
            w = r.choice((5, 7, 9, 12)); L = min(23, w * r.uniform(1.1, 2.4)); s.append(f'<path d="M{x} 0h{w}L{x + w * .55:.1f} {L:.1f}z" fill="{b}"/><path d="M{x + w * .2:.1f} 0h{w * .3:.1f}L{x + w * .5:.1f} {L * .8:.1f}z" fill="{"#E6F4F6" if osc else "#A9CBD8"}"/>'); x += w + r.choice((2, 2, 3, 9))
        else:               # cables con pájaros
            w = r.randrange(120, 210); s.append(f'<path d="M{x + 1} 0v9M{x + w - 1} 0v9M{x} 8Q{x + w / 2} 26 {x + w} 8" fill="none" stroke="{b}" stroke-width="2"/>')
            for q in sorted(r.sample(range(1, 9), r.choice((0, 1, 2, 3, 4)))):
                u = q / 9; X = x + u * w; Y = 8 + 36 * u * (1 - u); g = r.choice((-1, 1))
                s.append(f'<path d="M{X - 4 * g:.1f} {Y:.1f}q{-4 * g} 4 {-7 * g} 9l{7 * g} -5q{9 * g} 1 {9 * g} -8l{4 * g} -1l{-4 * g} -2q{-3 * g} -4 {-6 * g} 0z" fill="{t}"/>')
            x += w + 3
    return goteo("".join(s))

ACENTOS = [("#0B6A72", "#6AD0C8"), ("#AE3A1C", "#F2925F"), ("#36517A", "#A2C6DA"), ("#446518", "#B7D171")]    # verano, otoño, invierno, primavera
def cuadro(e):
    d, h = e.dia, e.hora; _, ah, alt, sale, pone = sol(d, h); x, y = lugar(ah, alt)
    est = 1 if 60 <= d < 152 else 2 if d < 244 and d >= 152 else 3 if 244 <= d < 335 else 0
    noche = 1 - entre(alt, -11, -1); ocaso = entre(alt, -10, 1) * (1 - entre(alt, 3, 17))
    osc = alt < -5; ac = ACENTOS[est][osc]
    tema = ("#12262D", "#F3E8CE", "#A5B2A9", ac) if osc else ("#F8E0C3" if alt < 7 else "#F5EAD2", "#1B282C", "#565B56", ac)
    L = round((pone - sale) * 60); P = round(pone * 60)
    return {"tema": tema, "dibujo": dibujo(paisaje(e, alt, x, y, noche, ocaso, d, est)), "goteo": colgantes(est, tema, d, e.ahora.toordinal()),
            "ajustes": {"inicio.frase": f"{L // 60} h {L % 60:02d} de luz, hasta las {P // 60}:{P % 60:02d}", "pagina.ancho_columna": "600" if est in (1, 2) else "720"}}
