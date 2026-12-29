"""Cabina: un aparato plateado que toca tu procesador, con una perilla por núcleo y un ojo que vigila al que más trabaja."""
import random
from viva import *
from pixel import _letra
CADA = 1
AJUSTES = {"pestanas.lugar": "Arriba", "barra.forma": "Píldora", "titulos.fuente": "AQUI/letra.ttf", "pagina.ancho_columna": "720"}
CAMBIA = ("inicio.frase",)
DIA, NOCHE = ("#D3DBE6", "#141D2B", "#495669", "#2B5696"), ("#0D162B", "#E4ECF9", "#97A8C6", "#74B6F6")

# ---- piezas

def G(i, x1, y1, x2, y2, *s): return f'<linearGradient id="{i}" gradientUnits="userSpaceOnUse" x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}">{_stops(s)}</linearGradient>'
def R(i, x, y, r, *s): return f'<radialGradient id="{i}" gradientUnits="userSpaceOnUse" cx="{x}" cy="{y}" r="{r}">{_stops(s)}</radialGradient>'
def _stops(s): return "".join(f'<stop offset="{o}" stop-color="{c[:7]}"' + (f' stop-opacity="{c[8:]}"' if len(c) > 7 else "") + "/>" for o, c in s)
def P(d, f="none", s=None, w=0, mas=""): return f'<path d="{d}" fill="{f}"' + (f' stroke="{s}" stroke-width="{w}"' if s else "") + f" {mas}/>"
def C(x, y, r, f="none", s=None, w=0, mas=""): return f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r}" fill="{f}"' + (f' stroke="{s}" stroke-width="{w}"' if s else "") + f" {mas}/>"
def B(x, y, w, h, r, f="none", s=None, g=0, mas=""): return f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="{r}" fill="{f}"' + (f' stroke="{s}" stroke-width="{g}"' if s else "") + f" {mas}/>"
def polar(x, y, r, g): t = math.radians(g); return x + r * math.cos(t), y + r * math.sin(t)
def arco(x, y, r, a, b): (p, q), (u, v) = polar(x, y, r, a), polar(x, y, r, b); return f"M{p:.1f} {q:.1f}A{r} {r} 0 {int(b - a > 180)} 1 {u:.1f} {v:.1f}"
def letras(x, y, s, c, n=2, letra="5x8", aire=1):
    """Rótulo de puntos: cada punto mide `n`, y con n = 2 cae justo en un píxel."""
    w, _, t = _letra(letra); d = []
    for q in s:
        for j, v in enumerate(t.get(q) or t["?"]):
            i = 0
            while i < w:
                k = i
                while k < w and v >> (7 - k) & 1: k += 1
                if k > i: d.append(f"M{x + i * n} {y + j * n}h{(k - i) * n}v{n}h-{(k - i) * n}z")
                i = max(k, i + 1)
        x += (w + aire) * n
    return P("".join(d), c)

SEG = {"0": "abcdef", "1": "bc", "2": "abged", "3": "abgcd", "4": "fgbc", "5": "afgcd", "6": "afgedc", "7": "abc", "8": "abcdefg", "9": "abcdfg"}
def digitos(x, y, s, w, h, g, incl=.09):
    """Las barras prendidas y las apagadas, inclinadas como en un equipo de música."""
    si, no, m = [], [], h / 2; k = g / 2; a = 1.6
    H = lambda yy: [(k + a, yy), (g + a, yy - k), (w - g - a, yy - k), (w - k - a, yy), (w - g - a, yy + k), (g + a, yy + k)]
    V = lambda xx, p, q: [(xx, p + a), (xx + k, p + k + a), (xx + k, q - k - a), (xx, q - a), (xx - k, q - k - a), (xx - k, p + k + a)]
    F = {"a": H(k), "g": H(m), "d": H(h - k), "f": V(k, k, m), "b": V(w - k, k, m), "e": V(k, m, h - k), "c": V(w - k, m, h - k)}
    for q in s:
        if q == ":": 
            for yy in (m - h * .2, m + h * .2): u = x + (h - yy) * incl; si.append(f"M{u:.1f} {y + yy - k:.1f}h{g}v{g}h-{g}z")
            x += g * 2.4; continue
        for b in "abcdefg": (si if b in SEG.get(q, "") else no).append("M" + "L".join(f"{x + u + (h - v) * incl:.1f} {y + v:.1f}" for u, v in F[b]) + "z")
        x += w + g * .9
    return "".join(si), "".join(no)

NI = "#18233A"
CUERPO = "M120 100L520 100C545 100 575 104 600 79A128 128 0 0 1 818 170C818 236 804 266 804 306C804 340 770 340 770 374L770 566C770 604 826 604 826 650L826 772Q826 826 772 826L424 826C388 826 356 756 316 796A150 150 0 0 1 65 652C75 612 110 604 110 566L110 374C110 340 58 340 58 300L58 162C58 122 80 100 120 100Z"
PANTALLA = "M118 134L512 134Q533 134 532 156A158 158 0 0 0 626 304Q634 318 616 318L118 318Q96 318 96 296L96 156Q96 134 118 134Z"
EX, EY, MX, MY = 690, 170, 210, 690  # el ojo y el dial

def metal(noche):
    k = (lambda c: mezcla(c, "#1B2C52", .36)) if noche else (lambda c: c)
    return {n: k(c) for n, c in dict(luz="#FFFFFF", claro="#EEF2F7", medio="#C3CCD8", gris="#98A4B5", sombra="#66738A", hondo="#36435A").items()} | {"filo": "#050A16" if noche else "#141C2A"}

def defs(m, noche):
    l, c, d, g, s, h = (m[k] for k in ("luz", "claro", "medio", "gris", "sombra", "hondo"))
    return "<defs>" + "".join([
        G("cu", 0, 40, 0, 830, (0, l), (.12, c), (.3, d), (.36, c), (.39, g), (.42, d), (.66, c), (.72, l), (.86, d), (1, g)),
        G("borde", 0, 40, 0, 830, (0, l), (.5, c), (.72, l), (1, s)),
        G("hundido", 0, 352, 0, 600, (0, s), (.12, g), (.7, d), (1, c)),
        G("lcd", 0, 134, 0, 318, (0, "#0B1838"), (.5, "#16336E"), (1, "#2A5BAE")) if not noche else G("lcd", 0, 134, 0, 318, (0, "#050C20"), (.6, "#0C2150"), (1, "#174289")),
        G("vidrio", 0, 134, 0, 222, (0, "#FFFFFF .42"), (1, "#FFFFFF .04")),
        R("halo", 270, 200, 260, (0, "#5FB2FF .38"), (1, "#5FB2FF 0")),
        G("aro", EX - 80, EY - 80, EX + 80, EY + 80, (0, l), (.35, d), (.5, h), (.65, g), (1, l)),
        R("globo", EX - 18, EY - 22, 92, (0, "#FFFFFF"), (.6, "#E3E8EE"), (1, "#8E9BB0")),
        G("parp", 0, EY - 70, 0, EY + 70, (0, l), (.35, g), (.5, s), (.62, c), (1, s)),
        G("aro2", MX - 100, MY - 100, MX + 100, MY + 100, (0, l), (.35, d), (.5, h), (.65, g), (1, l)),
        R("cara", MX - 20, MY - 40, 150, (0, "#FFFFFF" if not noche else "#C9DBFA"), (.7, "#E4EAF2" if not noche else "#8FA9D8"), (1, "#A9B6C8" if not noche else "#4C6496")),
        G("perilla", 0, 0, 0, 26, (0, l), (.42, c), (.5, g), (.58, d), (1, l)),
        G("tornillo", -9, -9, 9, 9, (0, l), (.6, g), (1, s)),
        G("miga", 0, 676, 0, 776, (0, "#F2C987"), (.5, "#E2A857"), (1, "#C98A3C")),
        G("brazo", 0, -10, 0, 10, (0, l), (.5, d), (1, s)),
        G("tecla", 0, 606, 0, 640, (0, l), (.5, d), (1, s)),
        R("bola", -7, -8, 30, (0, "#FFB39A"), (.35, "#E2552F"), (1, "#8A2410")),
    ]) + "</defs>"

_fijo = {}
def carcasa(noche):
    if noche in _fijo: return _fijo[noche]
    m = metal(noche); r = random.Random(3); f, l, g, s, h = m["filo"], m["luz"], m["gris"], m["sombra"], m["hondo"]; o = []
    # aletas y botones que asoman por arriba, detrás del cuerpo
    for i in range(7): o.append(B(150 + i * 26, 66 + abs(i - 3) * 4, 16, 60, 7, m["medio"], f, 4)); o.append(B(153 + i * 26, 72 + abs(i - 3) * 4, 4, 40, 2, l))
    o.append(P("M400 112v-30q0-16 16-16h48q16 0 16 16v30z", "#3E78C8", f, 4)); o.append(P("M408 92v-8q0-10 10-10h44q10 0 10 10v8q-32 8-64 0z", "#FFFFFF", mas='opacity=".5"'))
    # el cuerpo: filo negro, canto de luz y chapa
    o += [P(CUERPO, f, f, 13), P(CUERPO, "url(#borde)", "url(#borde)", 6), P(CUERPO, "url(#cu)")]
    # cepillado
    for y in range(108, 818, 4):
        a, b = (74, 520) if y < 126 else (120, 760) if 346 < y < 600 else (376, 812) if y > 640 else (0, 0)
        if b: o.append(P(f"M{a + r.uniform(0, 40):.0f} {y}H{b - r.uniform(0, 40):.0f}", s=r.choice((l, s, h)), w=2, mas=f'opacity="{r.uniform(.03, .13):.2f}"'))
    # junta entre la tapa y la cintura
    for dy, c, w in ((0, f, 4), (4, l, 3)): o.append(P(f"M84 {338 + dy}C150 {352 + dy} 260 {346 + dy} 420 {346 + dy}S730 {352 + dy} 792 {332 + dy}", s=c, w=w))
    # el hueco de las perillas
    o += [P("M150 366L716 366Q742 366 742 392L742 556Q742 586 712 586L172 586Q138 586 138 552L138 392Q138 366 150 366Z", "url(#hundido)", f, 5), P("M146 400L146 392Q146 374 164 374L714 374", s=h, w=4, mas='opacity=".55"'), P("M150 588L714 591Q746 588 747 556L747 400", s=l, w=4)]
    # pantalla
    o += [P(PANTALLA, "none", l, 20, 'transform="translate(0,3)"'), P(PANTALLA, "none", g, 17), P(PANTALLA, "url(#lcd)", f, 9), P(PANTALLA, "url(#halo)")]
    o += [P(f"M104 {y}H{EX - 6 - math.sqrt(158 ** 2 - (y - EY) ** 2):.0f}", s="#000000", w=1.6, mas='opacity=".13"') for y in range(142, 314, 6)]
    # tornillos
    for x, y, a in ((82, 124, 20), (82, 316, 70), (780, 318, 120), (404, 800, 40), (800, 640, 95), (800, 800, 10), (404, 640, 150)):
        o.append(f'<g transform="translate({x},{y}) rotate({a})">' + C(0, 0, 10, "url(#tornillo)", f, 3) + P("M-7 0H7", s=f, w=3) + "</g>")
    _fijo[noche] = "".join(o); return _fijo[noche]

# ---- lo que se mueve

_s, _pico, _v = [], [], {"cpu": 0., "mem": 0., "giro": -40., "ojo": .3, "px": 0., "py": 0., "luces": 0., "top": 0, "frase": ""}
def suave(k, meta, f=.45): _v[k] += (meta - _v[k]) * f; return _v[k]

def cuadro(e):
    a = e.ahora; noche = not 7 <= e.hora < 20; tema = fo, ti, gr, ac = NOCHE if noche else DIA
    m = metal(noche); f, l, g, s, h, d = m["filo"], m["luz"], m["gris"], m["sombra"], m["hondo"], m["medio"]
    cl = lambda v: min(1., max(0., v))
    nu = [cl(v) for v in e.nucleos] or [cl(e.cpu)]
    while len(nu) > 24: nu = [sum(nu[i:i + 2]) / len(nu[i:i + 2]) for i in range(0, len(nu), 2)]  # con muchos núcleos, una perilla cada dos
    N, prim = len(nu), len(_s) != len(nu)
    if prim: _s[:] = nu; _pico[:] = nu; _v.update(cpu=cl(e.cpu), mem=cl(e.memoria))
    for i, v in enumerate(nu): _s[i] += (v - _s[i]) * .5; _pico[i] = max(_s[i], _pico[i] - .06)
    if prim or e.n % 3 == 0:  # el elegido y la frase cambian juntos, cada tres cuadros
        _v["top"] = t = max(range(N), key=lambda i: nu[i]); _v["frase"] = f"El núcleo {t + 1} va primero: {round(nu[t] * 100)}%"
    top = _v["top"]
    baj = cl(math.log10(max(1, e.bajada / 1e3)) / 4.2)  # 1 KB/s apaga todo, 16 MB/s prende todo
    cpu, mem = suave("cpu", cl(e.cpu)), suave("mem", cl(e.memoria)); luces = suave("luces", baj, 1 if prim else .6)
    if e.bajada > 5000: _v["giro"] = (_v["giro"] + 18 + 60 * baj) % 360
    LU, AP = ("#DDF1FF", "#6FA8E8 .13") if not noche else ("#9FE4FF", "#6FA8E8 .1")
    o = [defs(m, noche), carcasa(noche)]

    # pantalla: la hora, y el espectro con sus picos
    si, no = digitos(124, 156, f"{a.hour:02d}:{a.minute:02d}", 54, 88, 13)
    o += [P(no, "#7FB6F4", mas='opacity=".12"'), P(si, "#58A9FF", "#58A9FF", 9, 'opacity=".28"'), P(si, LU)]
    pc = f"{round(cpu * 100):d}"; si, no = digitos(446 - (len(pc) - 2) * 30, 156, pc, 24, 40, 6)
    o += [P(no, "#7FB6F4", mas='opacity=".12"'), P(si, LU), letras(420, 208, "CPU %", "#8FC4F8")]
    o.append(letras(420, 230, ("LUN", "MAR", "MIÉ", "JUE", "VIE", "SÁB", "DOM")[a.weekday()] + f" {a.day}", LU))
    n = 2 if N <= 16 else 1; w = 432 / (N * n); apag, pren, pic = [], [], []
    for i in range(N * n):
        v = _s[i // n] if n == 1 or i % 2 == 0 else (_s[i // 2] + _s[(i // 2 + 1) % N]) / 2; x = 120 + i * w; q = _pico[i // n]
        for k in range(8):
            r = f"M{x:.1f} {304 - k * 6}h{w - 4:.1f}v4h-{w - 4:.1f}z"
            (pren if k < round(v * 8) or k == 0 else pic if k == round(q * 8) - 1 else apag).append(r)
    o += [P("".join(apag), "#7FB6F4", mas='opacity=".13"'), P("".join(pren), "#7CC4FF"), P("".join(pic), "#FFFFFF")]
    o.append(P("M112 140L512 140Q527 140 526 156Q527 176 532 192C400 214 230 196 102 218L102 156Q102 140 118 140Z", "url(#vidrio)", mas='opacity=".55"'))

    # ojo: la compuerta se abre con el procesador, la pupila apunta a la perilla más alta
    paso = 548 / N; kx = lambda i: 176 + (i + .5) * paso; ky = lambda v: 520 - v * 118
    for i in range(11):
        x, y = polar(EX, EY, 108, -205 + i * 24.5); on = i < round(luces * 11) and (i + e.n) % 4 or (luces > .03 and i == 0)
        if on: o.append(C(x, y, 12, "#4FA6FF", mas='opacity=".35"'))
        o += [C(x, y, 7, "#BFE6FF" if on else h, f, 3), C(x - 2, y - 2, 2, "#FFFFFF")]
    o += [C(EX, EY, 88, "url(#aro)", f, 5), C(EX, EY, 72, "#0A1020", f, 4), C(EX, EY, 66, "url(#globo)")]
    dx, dy = kx(top) - EX, ky(_s[top]) - EY; t = math.hypot(dx, dy) or 1
    px, py = suave("px", dx / t * 30, 1 if prim else .6), suave("py", dy / t * 30, 1 if prim else .6)
    o += [C(EX + px, EY + py, 33, "#7A3A08"), C(EX + px, EY + py, 30, "#E88A1A"), C(EX + px * 1.05, EY + py * 1.05, 22, "#F9C04A")]
    o += [C(EX + px * 1.1, EY + py * 1.1, 11 + 7 * cpu, "#0A0E18"), C(EX + px + 10, EY + py - 12, 7, "#FFFFFF"), C(EX + px - 9, EY + py + 10, 3.5, "#FFFFFF")]
    ab = suave("ojo", .3 + .7 * cl(max(nu)), 1 if prim else .5) * (0 if e.n % 11 == 10 else 1)
    c1, c2 = EY - 10 - 62 * ab, EY + 14 + 54 * ab  # hasta dónde llegan los párpados, en el medio
    o += [P(f"M{EX - 67} {EY}A67 67 0 0 1 {EX + 67} {EY}Q{EX} {2 * c1 - EY:.1f} {EX - 67} {EY}Z", "url(#parp)", f, 4), P(f"M{EX - 67} {EY}A67 67 0 0 0 {EX + 67} {EY}Q{EX} {2 * c2 - EY:.1f} {EX - 67} {EY}Z", "url(#parp)", f, 4)]
    o += [P(arco(EX, EY, 80, 195, 290), s="#FFFFFF", w=6, mas='opacity=".8" stroke-linecap="round"')]

    # perillas: una por núcleo
    for v in (0, .5, 1): o.append(P(f"M164 {ky(v):.0f}H{730}", s=f, w=2, mas='opacity=".35" stroke-dasharray="4 6"'))
    pw = min(34, paso * .74); K = 26
    for i, v in enumerate(_s):
        x, y, on = kx(i), ky(v), i == top
        o += [B(x - 5, 390, 10, 144, 5, f), P(f"M{x + 6:.1f} 394V530", s=l, w=2, mas='opacity=".7"'), P(f"M{x:.1f} 529V{y:.1f}", s="#FF9A2E" if on else "#5BB0FF", w=5)]
        o += [f'<g transform="translate({x - pw / 2:.1f},{y - K / 2:.1f})">', B(1, 5, pw, K, 9, "#000000", mas='opacity=".3"'), B(0, 0, pw, K, 9, "url(#perilla)", f, 4), B(6, K / 2 - 3, pw - 12, 6, 3, "#FF8A1E" if on else "#3E8BE6"), "</g>"]
        q = str(i + 1)
        if paso >= 24: xx = x - len(q) * 5.5; o.append(letras(round(xx / 2) * 2 + 1, 544, q, "#B4470A" if on and not noche else f))

    # dial de la memoria
    o += [C(MX, MY, 128, "url(#aro2)", f, 5), C(MX, MY, 108, "url(#cara)", f, 5)]
    A0, A1 = 150, 390
    o += [P(arco(MX, MY, 82, A0, A0 + 240 * .78), s="#2F6FC4", w=12), P(arco(MX, MY, 82, A0 + 240 * .8, A1), s="#D8432A", w=12)]
    for i in range(21):
        (x, y), (u, v) = polar(MX, MY, 98, A0 + i * 12), polar(MX, MY, 84 if i % 5 else 72, A0 + i * 12); o.append(P(f"M{x:.1f} {y:.1f}L{u:.1f} {v:.1f}", s="#141C2A", w=2.5 if i % 5 else 5))
    o.append(letras(MX - 41, MY + 26, "MEMORIA", "#141C2A")); q = f"{round(mem * 100)}%"; o.append(letras(MX - len(q) * 7, MY + 50, q, "#141C2A", 2, "6x13B"))
    ang = A0 + 240 * mem; (x, y), (u, v), (p, q), (t1, t2) = polar(MX, MY, 88, ang), polar(MX, MY, 9, ang + 90), polar(MX, MY, 9, ang - 90), polar(MX, MY, 26, ang + 180)
    ag = f"M{x:.1f} {y:.1f}L{u:.1f} {v:.1f}L{t1:.1f} {t2:.1f}L{p:.1f} {q:.1f}Z"
    o += [P(ag, "#000000", mas='opacity=".22" transform="translate(4,7)"'), P(ag, "#D8432A", "#6E1A0C", 2), C(MX, MY, 17, "url(#aro2)", f, 4)]
    o.append(P(f"M{MX - 96} {MY - 14}A97 97 0 0 1 {MX + 92} {MY - 30}Q{MX} {MY - 76} {MX - 96} {MY - 14}Z", "#FFFFFF", mas='opacity=".2"'))

    # la vianda: se come de a poco, entera a las 6 y con migas a la noche
    o += [B(424, 652, 356, 140, 26, NI, l, 16), B(424, 652, 356, 140, 26, NI, f, 7)]
    come = min(5, int(((e.hora - 6) % 24) / 3.4)); o += [sandwich(come), P("M440 778H764", s="#4A5B80", w=4)]
    o += [P("M434 720L434 678Q434 662 450 662L600 662L520 782L450 782Q434 782 434 766Z", "#FFFFFF", mas='opacity=".12"'), P("M622 662H650L570 782H542Z", "#FFFFFF", mas='opacity=".12"')]
    o += [letras(424, 620, "VIANDA", f)]
    o += [B(700, 608, 76, 30, 15, "#2B6FD0" if not noche else "#101B38", f, 4), P("M714 620H762", s="#FFFFFF", w=3, mas='opacity=".35" stroke-linecap="round"'), C(761 if noche else 715, 623, 17, "url(#tecla)", f, 4)]  # llave de día y noche

    # manivela: gira cuando baja algo
    X, Y = 792, 470; an = _v["giro"]
    o += [B(764, Y - 26, 28, 52, 8, "url(#borde)", f, 5), C(X, Y, 25, "url(#aro)", f, 5), f'<g transform="translate({X},{Y}) rotate({an:.0f})">', B(-12, -10, 78, 20, 10, "url(#brazo)", f, 4), "</g>", C(X, Y, 8, h, f, 3)]
    x, y = polar(X, Y, 56, an); o.append(f'<g transform="translate({x:.1f},{y:.1f})">' + C(0, 0, 21, "url(#bola)", f, 4) + C(-7, -8, 5, "#FFFFFF", mas='opacity=".8"') + "</g>")

    return {"tema": tema, "goteo": cuelga(tema, m, noche, luces, e.n), "dibujo": svg(880, 880, "".join(o)), "ajustes": {"inicio.frase": _v["frase"]}}

def sandwich(come):
    x0, x1 = 462, 742; o = []
    onda = "M456 728" + "".join(f"q12 {16 if i % 2 else 24} 24 0" for i in range(12)) + "V716H456Z"
    if come >= 5: return "".join(C(x, y, r, c) for x, y, r, c in ((500, 770, 5, "#E2A857"), (560, 768, 7, "#C98A3C"), (586, 772, 3, "#E2A857"), (640, 771, 4, "#7BB53A"), (690, 769, 6, "#E2A857"), (712, 773, 3, "#C98A3C")))
    o += [B(x0, 742, x1 - x0, 32, 12, "url(#miga)", "#6B3D10", 4), P(onda, "#7BB53A", "#3A6414", 3), P(f"M{x0 + 6} 716H{x1 - 6}L700 734L640 716L590 716L560 738L520 716Z", "#FFC93A", "#A87408", 3), B(x0 + 4, 704, x1 - x0 - 8, 13, 6, "#D9503A", "#7A2114", 3), P(f"M{x0} 706Q{x0} 676 {x0 + 44} 676H{x1 - 44}Q{x1} 676 {x1} 706Z", "url(#miga)", "#6B3D10", 4), P(f"M{x0 + 18} 692Q{x0 + 24} 684 {x0 + 48} 684H{x1 - 90}", s="#FFF0CF", w=5, mas='stroke-linecap="round"')]
    for i in range(9): o.append(P(f"M{506 + i * 24} {688 + i % 3 * 5}l7 3", s="#FFF3D8", w=4, mas='stroke-linecap="round"'))
    if come:  # mordiscos desde la derecha, con el color del fondo
        b = x1 - come * 54 + 16; o += [P(f"M752 666H{b}" + "".join(f"q-26 {9 if j != 1 else 11} 0 {(20, 22, 20, 21, 28)[j]}" for j in range(5)) + "H752Z", NI)]
        o += [C(b + 40, 771, 4, "#E2A857"), C(b + 62, 773, 3, "#C98A3C")]
    else: o += [P("M600 660V690", s="#E9D3A0", w=5), C(600, 664, 10, "#8FA63A", "#4B5A14", 3)]
    return "".join(o)

def cuelga(tema, m, noche, luces, n):
    """Fichas, perillas y vúmetros que cuelgan de la barra. Cada uno sigue a un núcleo."""
    b, f = barra(tema[3]), m["filo"]; l, c, g, s = m["luz"], m["claro"], m["gris"], m["sombra"]
    o = ["<defs>" + G("gp", 0, 0, 0, 1, (0, l), (1, g)) + G("gm", 0, 4, 0, 26, (0, l), (.5, c), (1, g)) + "</defs>"]; r = random.Random(5); x = 274; i = 0
    while x < 3790:
        v = _s[i % len(_s)]; t = (0, 1, 2, 0, 3, 1, 4, 0, 2, 4)[i % 10]
        if t == 0:  # ficha con cable: se hamaca con el uso
            dx = 7 * v * math.sin(n * 1.9 + i); X = x + 11; col = ("#D8432A", "#2F6FC4", "#E8A01E")[i % 3]
            o += [P(f"M{X} -2C{X} 6 {X + dx:.1f} 4 {X + dx:.1f} 11", s=b, w=5), B(X + dx - 5, 9, 10, 11, 2.5, col, f, 1.4), B(X + dx - 3.5, 11, 2, 7, 1, "#FFFFFF", mas='opacity=".55"'), P(f"M{X + dx - 2.6:.1f} 20h5.2v7l-2.6 4l-2.6 -4z", c, f, 1.2), P(f"M{X + dx - 2.6:.1f} 24h5.2", s=f, w=1.2)]; w = 22
        elif t == 1:  # perilla redonda
            X = x + 13; (p, q), (u, k) = polar(X, 13, 4, 150 + 240 * v), polar(X, 13, 10, 150 + 240 * v)
            o += [P(f"M{X - 13} -1H{X + 13}V6L{X + 8} 13H{X - 8}L{X - 13} 6Z", b), C(X, 13, 11.5, "url(#gm)", f, 1.6), C(X, 13, 7.5, c, g, 1), P(f"M{p:.1f} {q:.1f}L{u:.1f} {k:.1f}", s="#D8432A", w=2.6)]; w = 27
        elif t == 2:  # vúmetro de luces
            o += [P(f"M{x + 6} -1h4v6h-4zM{x + 42} -1h4v6h-4z", b), B(x + 1, 4, 50, 17, 5, "url(#gm)", f, 1.6), B(x + 5, 8, 42, 9, 2, "#0B1838")]
            for k in range(8): o.append(B(x + 7 + k * 4.9, 9.8, 3.4, 5.4, .6, ("#6FC0FF" if k < 6 else "#FF6A3A") if k < round(v * 8) else "#24427A"))
            w = 52
        elif t == 3:  # puente entre dos agujeros
            L = 46; h = 24 + 7 * v
            o += [P(f"M{x + 4} -2V8C{x + 4} {h:.1f} {x + L - 4} {h:.1f} {x + L - 4} 8V-2", s=b, w=5), P(f"M{x + 1} 3h6v5h-6zM{x + L - 7} 3h6v5h-6z", c, f, 1.2)]; w = L
        else:  # lamparita de la bajada
            X = x + 8; on = luces > .15 and (n + i) % 3
            o += [P(f"M{X - 1.5} -1h3v6h-3z", b), B(X - 5, 5, 10, 6, 1.5, "url(#gm)", f, 1.4), P(f"M{X - 4} 11C{X - 10} 26 {X + 10} 26 {X + 4} 11Z", "#8FD0FF" if on else mezcla(c, "#2F6FC4", .35), f, 1.4), C(X - 2, 16, 1.6, "#FFFFFF")]; w = 17
        x += w + r.choice((9, 14, 20, 31)); i += 1
    return goteo("".join(o))
