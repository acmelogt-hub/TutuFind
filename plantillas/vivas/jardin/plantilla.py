"""Jardín: mientras navegás crece una planta que no existe; a los 50 minutos florece y te sugiere cortar, y si seguís de largo se pasa de madura."""
import time
from viva import *
CADA = 10
AJUSTES = {"titulos.fuente": "Instrument", "pestanas.lugar": "Arriba", "barra.forma": "Línea abajo", "pagina.ancho_columna": "600"}
CAMBIA = ("inicio.frase", "rojo.uso")
# fondo, tinta, gris, acento, papel de la lámina, tallo, hoja, hoja clara, flor, flor honda, fruto, tierra
PAPELES = [("#F3EAD3", "#1E2A2B", "#5F6257", "#A8371F", "#FBF5E4", "#5E8C6A", "#3F8F83", "#A9CDB4", "#E4572E", "#F2B544", "#E9A13B", "#B98B5E"),
           ("#CFE3DC", "#14292C", "#48605F", "#8A2F4A", "#EFF6F0", "#4E8F78", "#2F7F78", "#8CC3AF", "#D9486E", "#F6C85F", "#F08A5D", "#A9876A"),
           ("#F0C987", "#2B1A12", "#694A2C", "#7A2A18", "#FBE9C6", "#4F7F6B", "#2F7D7A", "#94C2A6", "#C8402B", "#FBF0D0", "#3F8FA0", "#A8693C"),
           ("#F1D9CF", "#2A1C2B", "#6B5160", "#1F5F66", "#FCF0EA", "#5B8A74", "#2E7E86", "#9CCBC0", "#EE7B5B", "#F4C04E", "#B65C8C", "#B98573"),
           ("#E3E2CE", "#1C2630", "#575E5C", "#23508A", "#F7F6E8", "#6E8F4E", "#4F8A5B", "#BBD08F", "#3E6FB5", "#F1B53D", "#D9583B", "#A98F66")]
PISO = 762

def suave(t): t = max(0., min(1., t)); return t * t * (3 - 2 * t)
def tramo(v, a, b): return max(0., min(1., (v - a) / (b - a)))
def camino(p, cerrado=True):
    """Curva suave que pasa por todos los puntos."""
    n = len(p); d = [f"M{p[0][0]:.1f} {p[0][1]:.1f}"]
    for i in range(n if cerrado else n - 1):
        if cerrado: a, b, c, e = p[i - 1], p[i], p[(i + 1) % n], p[(i + 2) % n]
        else: a, b, c, e = p[max(0, i - 1)], p[i], p[i + 1], p[min(n - 1, i + 2)]
        d.append(f"C{b[0] + (c[0] - a[0]) / 6:.1f} {b[1] + (c[1] - a[1]) / 6:.1f} {c[0] - (e[0] - b[0]) / 6:.1f} {c[1] - (e[1] - b[1]) / 6:.1f} {c[0]:.1f} {c[1]:.1f}")
    return "".join(d) + ("Z" if cerrado else "")

class Tinta:
    """Acuarela plana corrida de registro, y la línea de tinta por arriba."""
    def __init__(s, c): s.papel, s.t = c[4], c[1]
    def pieza(s, d, color, g=3.4, corre=(5, 4)): return f'<path d="{d}" fill="{s.papel}"/><path d="{d}" fill="{color}" transform="translate({corre[0]} {corre[1]})"/><path d="{d}" fill="none" stroke="{s.t}" stroke-width="{g}" stroke-linejoin="round"/>'
    def mancha(s, d, color, op=1.): return f'<path d="{d}" fill="{color}" opacity="{op}"/>'
    def raya(s, d, g=2.4, color=None, extra=""): return f'<path d="{d}" fill="none" stroke="{color or s.t}" stroke-width="{g}" stroke-linecap="round" stroke-linejoin="round" {extra}/>'
    def bola(s, x, y, r, color, g=3.): return f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.1f}" fill="{color}" stroke="{s.t}" stroke-width="{g}"/>'
    def punto(s, x, y, r, color=None): return f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.1f}" fill="{color or s.t}"/>'

def poner(x, y, giro, k, cuerpo, op=1.): return f'<g transform="translate({x:.1f} {y:.1f}) rotate({giro:.1f}) scale({k:.3f})"' + (f' opacity="{op:.2f}"' if op < 1 else "") + f'>{cuerpo}</g>'

# ---- frutos: cuelgan de (0, 0) hacia abajo y miden unos 100
def tetera(t, a, b): return t.raya("M0 0V14", 4) + t.raya("M-34 42C-74 30 -72 84 -30 78", 13) + t.raya("M-34 42C-74 30 -72 84 -30 78", 7, b) + t.pieza("M30 74C52 74 48 44 70 34L82 40C74 60 66 92 28 94Z", b) + t.pieza("M-42 60C-42 28 42 28 42 60C42 104 24 106 0 106C-24 106 -42 104 -42 60Z", a) + t.pieza("M-24 34C-20 18 20 18 24 34C10 40 -10 40 -24 34Z", b) + t.bola(0, 17, 6, a) + t.raya("M-26 66C-10 74 10 74 26 66M-22 80C-8 87 8 87 22 80")
def paraguas(t, a, b): return t.raya("M0 0V104C0 122 24 122 24 106", 5) + t.pieza("M-62 62C-60 -4 60 -4 62 62C52 50 38 50 31 62C24 50 8 50 0 62C-8 50 -24 50 -31 62C-38 50 -52 50 -62 62Z", a) + t.mancha("M-31 60C-30 34 -16 16 0 13C16 16 30 34 31 60C24 50 8 50 0 60C-8 50 -24 50 -31 60Z", b, .75) + t.raya("M-31 62C-30 34 -16 16 0 13C16 16 30 34 31 62")
def bombita(t, a, b): return t.pieza("M-16 34C-16 48 -42 58 -42 88C-42 116 -20 130 0 130C20 130 42 116 42 88C42 58 16 48 16 34Z", b) + t.pieza("M-16 4H16V34H-16Z", a) + t.raya("M-16 14L16 10M-16 24L16 20M-16 34L16 30M0 0V4") + t.raya("M-8 36L-14 80L-6 72L0 82L6 72L14 80L8 36", 3) + t.raya("M-28 86C-28 104 -18 114 -8 116", 4, t.papel)
def ojazo(t, a, b): return t.raya("M0 0V12", 4) + t.pieza("M0 10C40 14 50 46 46 66C40 104 14 112 0 122C-14 112 -40 104 -46 66C-50 46 -40 14 0 10Z", a) + t.pieza("M-36 62C-20 36 20 36 36 62C20 88 -20 88 -36 62Z", t.papel, 3.4, (0, 0)) + t.bola(3, 62, 17, b) + t.punto(4, 63, 9) + t.punto(-1, 57, 3.4, t.papel) + t.raya("M-30 46L-40 36M-16 38L-21 25M0 35V21M16 38L21 25M30 46L40 36", 3)
def chaucha(t, a, b): return t.raya("M0 0V8", 4) + t.pieza("M0 4C34 24 40 90 8 150C-6 138 -34 60 0 4Z", a) + t.pieza("M4 24C22 44 24 90 9 128C-8 98 -12 54 4 24Z", t.papel, 2.6, (0, 0)) + "".join(t.bola(5 + 3 * math.sin(i * 1.7), 44 + i * 21, 10 - abs(i - 1.5), b) + t.punto(2 + 3 * math.sin(i * 1.7), 42 + i * 21, 1.8) + t.punto(8 + 3 * math.sin(i * 1.7), 42 + i * 21, 1.8) for i in range(4))
def media(t, a, b): return t.raya("M0 -4V6", 4) + t.pieza("M-22 6H22V74C40 80 62 88 62 106C62 122 40 122 26 120C0 118 -22 108 -22 82Z", a) + t.mancha("M-21 24H23V40H-21ZM-21 54H23V70H-21Z", b) + t.mancha("M40 90C58 92 66 104 62 114C56 122 44 121 36 120C46 112 46 100 40 90Z", b) + t.raya("M-22 16H22M-22 24H22M-22 40H22M-22 54H22M-22 70H22M38 86C48 96 46 112 34 121")
def campana(t, a, b): return t.raya("M0 0V10", 4) + t.raya("M0 70V106", 4) + t.bola(0, 112, 11, b) + t.pieza("M0 8C24 10 28 34 32 62C36 76 48 84 54 94C40 86 28 100 18 92C8 102 -8 102 -18 92C-28 100 -40 86 -54 94C-48 84 -36 76 -32 62C-28 34 -24 10 0 8Z", a) + t.raya("M-10 20C-14 42 -18 62 -18 82M10 20C14 42 18 62 18 82M0 18V84")
def pez(t, a, b): return t.pieza("M0 24C-10 8 -26 0 -34 0C-24 14 -20 22 -8 34L8 34C20 22 24 14 34 0C26 0 10 8 0 24Z", b) + t.pieza("M0 28C40 50 40 100 0 136C-40 100 -40 50 0 28Z", a) + t.pieza("M-28 74L-50 92L-28 96ZM28 74L50 92L28 96Z", b) + t.raya("M-18 52C-8 60 8 60 18 52M-25 66C-10 76 10 76 25 66M-28 82C-12 92 12 92 28 82M-27 97C-14 105 14 105 27 97") + t.bola(-11, 112, 6, t.papel) + t.bola(11, 112, 6, t.papel) + t.punto(-11, 113, 2.6) + t.punto(11, 113, 2.6) + t.raya("M-5 127C-2 124 2 124 5 127", 3)
FRUTOS = [tetera, paraguas, bombita, ojazo, chaucha, media, campana, pez]

class Planta:
    """Todo lo que esta planta va a ser, decidido de entrada; `dibujar` la muestra a cierta edad en minutos."""
    def __init__(s, semilla, c):
        a = s.a = random.Random(semilla); s.c, s.t = c, Tinta(c); s.porte = ("onda", "rulo", "zigzag", "nudos", "rulo", "onda", "rulo")[semilla * 3 // 1000 % 7]; s.lado = a.choice((-1, 1))
        s.amp, s.fre, s.fase, s.en = a.uniform(.25, .6), a.uniform(4.5, 8), a.uniform(0, 6), a.uniform(.42, .62)
        s.hoja, s.anchoh, s.frutos = a.randrange(6), a.uniform(.8, 1.2), a.sample(FRUTOS, 2)
        n = a.randrange(5, 8); s.hojas = [(.1 + .74 * i / n + a.uniform(-.03, .03), (-1) ** i * s.lado, a.uniform(155, 220) * (1.12 - .5 * i / n), a.uniform(.5, 1.05), a.uniform(-.7, .7)) for i in range(n)]
        s.ramas = [(q + a.uniform(-.03, .03), l * s.lado, a.uniform(125, 180), s.frutos[i % 2], a.uniform(.8, 1.02)) for i, (q, l) in enumerate(((.3, 1), (.5, -1), (.68, 1), (.8, -1))[:a.choice((3, 3, 4))])]
        s.np, s.capas, s.petalo, s.centro, s.radio = a.choice((5, 6, 7, 8, 9, 11, 13)), a.choice((1, 2, 2)), a.randrange(5), a.randrange(5), a.uniform(125, 155)
        s.cabeza = (semilla // 1000 + semilla) % 3  # una flor grande, un racimo o una bocina
        x = [p[0] for p in s.tallo(1, 0, 1)]; y = [p[1] for p in s.tallo(1, 0, 1)]; s.k = 1; s.largo = 540 / max(200, -min(y)) * 1000; f = s.largo / 1000
        s.dx = -(min(x) + max(x)) / 2 * f  # la base se corre para que la planta quede centrada
        s.raices = [(a.uniform(-1.25, 1.25), a.uniform(60, 135), a.uniform(-.5, .5), a.uniform(0, 14)) for _ in range(8)]
        s.semillas = [(a.uniform(0, 40), a.uniform(-2.7, -.3), a.uniform(180, 330)) for _ in range(16)]
    def rumbo(s, u, caida):
        r = -math.pi / 2 + s.amp * math.sin(u * s.fre + s.fase) * min(1, u * 5)
        if s.porte == "rulo": r += s.lado * math.tau * suave((u - s.en + .24) / .48)
        elif s.porte == "zigzag": r = -math.pi / 2 + (.62 if int(u * 9) % 2 else -.62) * min(1, u * 6)
        return r + s.lado * caida * (max(0, u - .35) / .65) ** 1.6
    def tallo(s, crece, caida, largo, n=90):
        """Puntos (x, y, rumbo, u) hasta donde llegó."""
        x = y = 0.; p = [(0., 0., -math.pi / 2, 0.)]; L = largo if largo != 1 else 1000; m = max(2, int(n * crece)); paso = crece / m
        for i in range(m): u = (i + .5) * paso; r = s.rumbo(u, caida); x += math.cos(r) * paso * L; y += math.sin(r) * paso * L; p.append((x, y, r, u + paso / 2))
        return p

    def una_hoja(s, x, y, ang, l, q, curva, color, mustia=0.):
        """Seis formas de hoja; q es cuánto creció."""
        L = l * q; t = s.t; k = s.hoja; w = s.anchoh * (.35 + .65 * q); curva += mustia * 1.3; eje = []; X = Y = 0.
        for i in range(17): v = i / 16; eje.append((X, Y)); r = curva * v; X += math.cos(r) * L / 16; Y += math.sin(r) * L / 16
        def en(v, d):
            i = min(15, int(v * 16)); f = v * 16 - i; r = curva * v; return eje[i][0] + (eje[i + 1][0] - eje[i][0]) * f - math.sin(r) * d, eje[i][1] + (eje[i + 1][1] - eje[i][1]) * f + math.cos(r) * d
        perfil = {0: lambda v: .24 * math.sin(math.pi * v ** .8), 1: lambda v: .34 * math.sin(math.pi * v ** .7) * (1 if int(v * 11) % 2 else .52), 2: lambda v: .44 * v ** 1.4 * (1 if v < .86 else (1 - v) / .14 * .9 + .1),
                  3: lambda v: .3 * math.sqrt(max(0, math.sin(math.pi * v))), 4: lambda v: .17 * math.sin(math.pi * v) + .035 * math.sin(v * 38), 5: lambda v: .36 * math.sin(math.pi * v ** .6) * (.72 + .28 * math.cos(v * 25))}[k]
        N = 22; arr = [en(i / N, -perfil(i / N) * L * w) for i in range(N + 1)]; aba = [en(i / N, perfil(i / N) * L * w * .92) for i in range(N, -1, -1)]; d = camino(arr + aba[1:-1])
        o = [t.pieza(d, color, 3)]; o.append(t.mancha(camino([*(en(i / 12, 0) for i in range(13)), *aba[2:-1:2]]), s.c[1], .13))
        o.append(t.raya(camino([en(i / 8, 0) for i in range(9)], False), 2.4))
        if k == 3: o += [t.bola(*en(v, e * L * .12 * w), 3 + 8 * q * z, s.c[4], 2) for v, e, z in ((.3, -1, .7), (.45, 1, .9), (.62, -1, 1), (.75, 1, .6))]  # agujereada
        elif k == 4: o += [t.raya("M%.1f %.1fL%.1f %.1f" % (*en(v / 14, -L * .1 * w), *en(v / 14, L * .1 * w)), 1.8) for v in range(3, 13)]
        else:
            for i in range(2, 8):
                v = i / 9
                for e in (-1, 1): z = min(1, v + .13); o.append(t.raya("M%.1f %.1fL%.1f %.1f" % (*en(v, 0), *en(z, e * perfil(z) * L * w * .74)), 1.6))
        return poner(x, y, math.degrees(ang), 1, "".join(o))

    def bocina(s, x, y, ang, abre, crece, edad):
        """Una flor que en vez de pétalos tiene un parlante; abre hacia un costado."""
        t, c = s.t, s.c; k = s.radio / 135 * (.25 + .75 * crece); w = .3 + .7 * abre; q = suave(tramo(edad, 60, 84)); B = 96 * w; n = s.np + 3
        borde = [(118 + B * .42 * math.cos(v * math.tau / (2 * n)) * (1.1 if v % 2 else .96), -20 + B * math.sin(v * math.tau / (2 * n)) * (1.1 if v % 2 else .96)) for v in range(2 * n)]
        z = [t.pieza(f"M-16 6C-10 -34 50 -22 {118 - B * .1:.0f} {-20 - B * .93:.0f}L{118 - B * .1:.0f} {-20 + B * .93:.0f}C62 6 20 34 -16 6Z", c[8])] + [t.raya(f"M-6 {-4 + i * 5}C40 {-6 + i * 5} 80 {-14 + i * 18 * w:.0f} {106 - B * .2:.0f} {-20 + i * 42 * w:.0f}", 2) for i in (-1, 0, 1)]
        z += [t.pieza(camino(borde), c[9]), t.mancha(camino([(118 + (X - 118) * .72, -20 + (Y + 20) * .72) for X, Y in borde]), c[8], .5), f'<ellipse cx="116" cy="-20" rx="{B * .2:.1f}" ry="{B * .5:.1f}" fill="{c[1]}"/>']
        if abre > .5: z += [t.raya(f"M112 {-20 + i * 5}C{150 + 14 * i * i} {-22 + i * 16} {190} {-40 + i * 40 + 10 * math.sin(edad + i):.0f} {222 - abs(i) * 14} {-24 + i * 46 + 8 * math.sin(edad * 1.3 + i):.0f}", 3) + t.bola(222 - abs(i) * 14, -24 + i * 46 + 8 * math.sin(edad * 1.3 + i), 8 * (abre - .5) * 2, c[10], 2.4) for i in (-1, 0, 1)]
        return f'<g transform="translate({x:.1f} {y:.1f}) scale({-s.lado} 1) rotate({-34 * abre + 78 * q - 50 * (1 - abre):.1f}) scale({k:.3f})">{"".join(z)}</g>'

    def flor(s, x, y, ang, abre, crece, edad, radio=None):
        t, c, R = s.t, s.c, (radio or s.radio) * (.25 + .75 * crece); o = []; eje = math.degrees(ang) + 90; pasada = tramo(edad, 60, 84)
        def petalo(L, w):
            W = L * w; k = s.petalo
            p = {0: [(0, 0), (W * .8, -L * .4), (W, -L * .75), (W * .45, -L), (-W * .45, -L), (-W, -L * .75), (-W * .8, -L * .4)], 1: [(0, 0), (W * .9, -L * .42), (W * .5, -L * .78), (0, -L * 1.08), (-W * .5, -L * .78), (-W * .9, -L * .42)],
                 2: [(0, 0), (W * .7, -L * .4), (W * 1.1, -L * .82), (W * .55, -L * 1.02), (0, -L * .84), (-W * .55, -L * 1.02), (-W * 1.1, -L * .82), (-W * .7, -L * .4)], 3: [(0, 0), (W * .25, -L * .45), (W * .95, -L * .72), (W * .6, -L * 1.05), (-W * .6, -L * 1.05), (-W * .95, -L * .72), (-W * .25, -L * .45)],
                 4: [(0, 0), (W * .8, -L * .5), (W, -L * .92), (W * .5, -L * .78), (W * .2, -L * 1.06), (-W * .25, -L * .8), (-W * .6, -L * 1.04), (-W * .9, -L * .74), (-W * .7, -L * .4)]}[k]
            return camino(p)
        for capa in range(1 if radio else s.capas):
            n = min(s.np, 7) if radio else s.np; L = R * (1 - capa * .34); w = min(.42, 1.75 / n) * (.45 + .55 * abre) * (1.15 if capa else 1); color = c[8] if capa % 2 == 0 else c[9]
            for i in sorted(range(n), key=lambda i: -abs(i - n / 2 + .5)):  # los del medio, adelante
                abierto = (i + capa * .5) / n * 360 + 360 / n / 2 - 180; cerrado = (i - (n - 1) / 2) * 34 / n; g = cerrado + (abierto - cerrado) * abre
                cae = tramo(edad, 61 + (i * 7 % n) * 2.1 + capa * 3, 64 + (i * 7 % n) * 2.1 + capa * 3)
                d = petalo(L, w); cuerpo = t.pieza(d, color, 2.4) if radio else t.pieza(d, color, 3) + t.mancha(petalo(L * .55, w * .75), c[9] if capa % 2 == 0 else c[8], .55) + t.raya(f"M0 {-L * .2:.1f}V{-L * .72:.1f}M{L * w * .25:.1f} {-L * .3:.1f}L{L * w * .4:.1f} {-L * .62:.1f}M{-L * w * .25:.1f} {-L * .3:.1f}L{-L * w * .4:.1f} {-L * .62:.1f}", 1.6)
                if cae <= 0: o.append(poner(x, y, eje * (1 - abre * .55) + g + pasada * 14 * math.sin(i * 2.4), 1, cuerpo))
                else: yy = y + (PISO + 6 - y) * cae ** 1.5; xx = x + (i - n / 2) * 17 * cae + 26 * math.sin(cae * 6 + i); o.append(poner(xx, yy, eje + g + cae * 200, .62 - .16 * cae, cuerpo, 1 if edad < 90 else max(.01, 1 - (edad - 90) / 20)))
        r = R * .36 * abre
        if abre < .98: o.append(poner(x, y, eje * (1 - abre * .4), (1 - abre * .85) * (.4 + .6 * crece), t.pieza("M-34 -10C-40 -50 -24 -64 -18 -78C-10 -62 -6 -60 0 -84C6 -60 10 -62 18 -78C24 -64 40 -50 34 -10C24 14 -24 14 -34 -10Z", c[6])))  # el cáliz, mientras es pimpollo
        if r > 4:
            k = r / 48; z = [t.pieza(camino([(48 * math.cos(i * math.tau / 14) * (1 + .05 * (-1) ** i), 48 * math.sin(i * math.tau / 14) * (1 + .05 * (-1) ** i)) for i in range(14)]), c[9] if s.capas == 1 else c[10], 3)]; q = s.centro; sueño = edad > 72
            if q == 0: z += [t.punto(4.9 * math.sqrt(i) * math.cos(i * 2.39996), 4.9 * math.sqrt(i) * math.sin(i * 2.39996), 2.6) for i in range(2, 78) if i > pasada * 78]
            elif q == 1: z.append(t.pieza("M-38 0C-20 -28 20 -28 38 0C20 28 -20 28 -38 0Z", c[4], 3, (0, 0)) + t.bola(0, 0, 17, c[6]) + t.punto(0, 0, 9) + t.punto(-5, -5, 3.5, c[4]) if not sueño else t.raya("M-36 0C-20 20 20 20 36 0M-24 12L-30 22M-8 16L-10 28M8 16L10 28M24 12L30 22", 4))
            elif q == 2: z.append(t.raya("M" + "L".join(f"{i * .62 * math.cos(i * .27):.1f} {i * .62 * math.sin(i * .27):.1f}" for i in range(68)), 4))
            elif q == 3: z.append(t.pieza("M-40 -2C-28 -16 -12 -28 0 -18C12 -28 28 -16 40 -2C26 26 -26 26 -40 -2Z", c[8], 3, (2, 2)) + t.mancha("M-30 -2C-14 -8 14 -8 30 -2C16 12 -16 12 -30 -2Z", c[1]) + t.mancha("M-20 -4H-11V3H-20ZM-9 -5H0V4H-9ZM2 -5H9V2H2ZM11 -4H20V3H11Z", c[4]) if not sueño else t.raya("M-24 -12H-8M8 -12H24M-14 20C-6 12 6 12 14 20", 4))
            else: z += [t.bola(0, 0, 36 - i * 9, c[8 + i % 3], 2.6) for i in range(4)] + [t.raya(f"M{40 * math.cos(i * .524):.1f} {40 * math.sin(i * .524):.1f}L{70 * math.cos(i * .524):.1f} {70 * math.sin(i * .524):.1f}", 2.2) + t.punto(70 * math.cos(i * .524), 70 * math.sin(i * .524), 5, c[1]) for i in range(12)]
            o.append(poner(x, y, eje * .4, k, "".join(z)))
        return "".join(o)

    def dibujar(s, x0, edad, talla=1., op=1.):
        """Tierra afuera: tallo, hojas, frutos, flor y lo que se desprende."""
        c, t, a = s.c, s.t, edad; o = []; G = 1.28 * (1 - (1 - tramo(a, 1, 25)) ** 1.5); crece = max(.004, min(1, G)); caida = 2.35 * suave(tramo(a, 58, 92)); mustia = suave(tramo(a, 62, 100))
        p = s.tallo(crece, caida, s.largo); f = lambda u: p[min(len(p) - 1, round(u / crece * (len(p) - 1)))]
        verde, claro, tallo = (mezcla(v, c[11], mustia * .75) for v in (c[6], c[7], c[5]))
        def brota(u): return suave((min(G, 1.28) - u) / .3)
        atras, frente = [], []
        for i, (u, l, L, sube, cu) in enumerate(s.hojas):
            if (q := brota(u)) > .02: x, y, r, _ = f(u); ang = -math.pi / 2 + l * (sube + mustia * .9 + .25); (atras if i % 3 == 0 else frente).append(s.una_hoja(x, y, ang, L, q, cu + l * .5, claro if i % 3 == 0 else verde, mustia * l))
        for u, l, L, fr, k in s.ramas:
            if (q := brota(u)) > .02:
                x, y, r, _ = f(u); X, Y = x + l * L * q, y - 44 * q; d = f"M{x:.1f} {y:.1f}C{x + l * L * .35 * q:.1f} {y - 80 * q:.1f} {X - l * 8:.1f} {Y - 50 * q:.1f} {X:.1f} {Y:.1f}"
                m = suave(tramo(a, 6 + u * 14, 14 + u * 14)); cae = tramo(a, 74 + u * 20, 77 + u * 20)
                frente.append(t.raya(d, 9) + t.raya(d, 4, tallo) + (poner(X, Y + (PISO - 96 * k - Y) * cae ** 2, 5 * math.sin(a * .8 + u * 9) + cae * 70 * l, k * (.12 + .88 * m), fr(t, c[10], c[8] if fr is not s.frutos[1] else c[9])) if m > .02 else ""))
        g = 5 + 13 * min(1, crece * 1.4); izq, der = [], []
        for i, (x, y, r, u) in enumerate(p[::3] + [p[-1]]): w = g * (1 - .62 * u / max(crece, .3)) * (1.35 if s.porte == "nudos" and i % 4 == 0 else 1); izq.append((x + math.sin(r) * w / 2, y - math.cos(r) * w / 2)); der.append((x - math.sin(r) * w / 2, y + math.cos(r) * w / 2))
        o += atras; o.append(t.pieza(camino(izq + der[::-1]), tallo, 3, (3, 2)))
        if s.porte == "nudos": o += [t.raya("M%.1f %.1fL%.1f %.1f" % (*izq[i], *der[i]), 3) for i in range(4, len(izq) - 2, 4)]
        o += frente; x, y, r, _ = p[-1]
        if a < 22: k = suave(tramo(a, 1, 3)) * (1 - suave(tramo(a, 15, 22)) * .7); o += [poner(x, y, math.degrees(r) + 90 + l * (62 - 30 * tramo(a, 1, 6)), k * .8, t.pieza("M0 0C26 -14 30 -48 0 -72C-30 -48 -26 -14 0 0Z", claro, 3.4) + t.raya("M0 -4V-54", 2)) for l in (-1, 1)]  # los dos cotiledones van en la punta
        q, ab = suave(tramo(a, 17, 34)), suave(tramo(a, 26, 50))
        if q > .02:
            if s.cabeza == 0: o.append(s.flor(x, y, r, ab, q, a))
            elif s.cabeza == 1: o.append(s.bocina(x, y, r, ab, q, a))
            else:  # el racimo abre de abajo hacia arriba
                for i in range(7):
                    X, Y, h, _ = f(.66 + i * .057); l = (-1) ** i * (1 - i / 7) * 62 * q; o.append(t.raya(f"M{X:.1f} {Y:.1f}Q{X + l * .6:.1f} {Y + 6:.1f} {X + l:.1f} {Y - 16 * q:.1f}", 6)); o.append(s.flor(X + l, Y - 16 * q, h, suave(tramo(a, 22 + i * 2.4, 34 + i * 2.6)), q, a + i % 3, 66 - i * 5))
        if a > 60:  # se va en semillas
            for n, (t0, v, L) in enumerate(s.semillas):
                w = tramo(a, 60 + t0 * .6, 84 + t0 * .6)
                if 0 < w < 1: X, Y = x + math.cos(v) * L * w + 30 * w * math.sin(w * 7 + n), y + math.sin(v) * L * w * .8 - 10; X = max(60 - x0 - s.dx, min(900 - x0 - s.dx, X)); o.append(poner(X, max(40 - PISO, Y) if y < 0 else Y, 18 * math.sin(w * 9 + n), .9, t.raya("M0 0V-26M0 -26L-14 -42M0 -26L-6 -46M0 -26L6 -46M0 -26L14 -42", 2) + t.punto(-14, -42, 2.6) + t.punto(-6, -46, 2.6) + t.punto(6, -46, 2.6) + t.punto(14, -42, 2.6) + t.pieza("M0 -4C6 2 5 12 0 16C-5 12 -6 2 0 -4Z", c[9], 2, (1, 1)), min(1, 4 * (1 - w))))
        return poner(x0 + s.dx * talla, PISO, 0, talla, "".join(o), op)

    def abajo(s, x0, edad, talla=1.):
        """Lo que pasa bajo tierra: la semilla se abre y salen raíces."""
        t, c, a = s.t, s.c, edad; x = x0 + s.dx * talla; y = PISO + 46; o = []; b = 1 + .5 * suave(tramo(a, 3, 40))
        for v, L, cu, t0 in s.raices:
            q = suave(tramo(a, .5 + t0, 22 + t0 * 2))
            if q > .02: p = [(x + math.sin(v + cu * i / 8) * L * q * i / 8 * 1.25, y + 10 + math.cos(v + cu * i / 8) * L * q * i / 8 * .72) for i in range(9)]; o.append(t.raya(camino(p, False), 5.5) + t.raya(camino(p, False), 2.2, c[4])); o += [t.raya("M%.1f %.1fl%.1f %.1f" % (*p[i], 15 * q * (-1) ** i, 9 * q), 2) for i in (4, 6) if q > .5]
        e = 16 * tramo(a, .4, 3); o.append(t.raya(f"M{x:.1f} {y:.1f}V{PISO - 2}", 9) + t.raya(f"M{x:.1f} {y:.1f}V{PISO - 2}", 4, c[5]) if a > .7 else "")
        o.append(poner(x, y, 12 * s.lado, b * .8 * talla, t.pieza(f"M{-e * .25:.1f} -26C{-34 - e * .3:.1f} -20 {-32 - e * .3:.1f} 26 {-e * .1:.1f} 30C-6 10 -6 -8 {-e * .25:.1f} -26Z", c[10], 3.4) + t.pieza(f"M{e * .25:.1f} -26C{34 + e * .3:.1f} -20 {32 + e * .3:.1f} 26 {e * .1:.1f} 30C6 10 6 -8 {e * .25:.1f} -26Z", c[10], 3.4) + t.raya("M-20 -8C-22 2 -20 10 -14 18M20 -8C22 2 20 10 14 18")))
        return "".join(o)

def tierra(t, c, a):
    """El corte del suelo, con lo que alguien enterró ese día."""
    p = [(70, PISO + 4)] + [(70 + i * 41, PISO + a.uniform(-7, 7)) for i in range(1, 20)] + [(890, PISO + 4)]
    q = [(905, PISO + 60), (858, PISO + 118), (770, PISO + 142), (640, PISO + 168), (500, PISO + 176), (350, PISO + 166), (210, PISO + 146), (108, PISO + 112), (56, PISO + 56)]
    o = [t.mancha(camino([(x + 6, y + 5) for x, y in p + q]), c[11]), t.mancha(camino([(x * .8 + 96, y + 52) for x, y in p] + [(480 + (x - 480) * .8, y - 8) for x, y in q]), c[1], .12), t.raya(camino(p, False), 4)]
    for _ in range(26): x, y = a.uniform(120, 840), PISO + a.uniform(18, 120); o.append(t.raya(f"M{x:.0f} {y:.0f}l{a.uniform(5, 13):.0f} {a.uniform(-3, 3):.0f}", 2.2))
    for i in range(14): x = a.uniform(90, 870); o.append(t.raya(f"M{x:.0f} {PISO}l-5 {-a.uniform(8, 18):.0f}M{x:.0f} {PISO}l4 {-a.uniform(8, 20):.0f}", 2.2))
    cosas = ["M0 0a14 14 0 1 0 1 0ZM14 14H62M50 14V28M60 14V26", "M0 10C-8 -4 10 -8 12 4L46 24C56 16 66 30 54 36C54 48 38 46 42 34L8 14C2 24 -10 18 0 10Z", "M0 0H44V30C44 44 0 44 0 30ZM44 8C62 6 62 28 44 26", "M0 20C10 0 20 40 32 20C44 0 52 36 64 18"]
    for i, z in enumerate(a.sample(cosas, 2)): X = (150, 700)[i] + a.uniform(-10, 40); o.append(f'<path d="{z}" transform="translate({X:.0f} {PISO + 52}) rotate({a.uniform(-20, 20):.0f})" fill="{c[4] if z[-1] == "Z" or "Z" in z else "none"}" stroke="{c[1]}" stroke-width="3.4" stroke-linecap="round" stroke-linejoin="round"/>')
    return "".join(o)

def regla(t, c, m):
    """Una vara de 60 minutos al costado: la flecha marca los tuyos; las marcas grandes son brote, planta llena y flor."""
    x, y = 58, lambda v: PISO - 8 - v * 11.2; o = [t.raya(f"M{x} {y(0):.0f}V{y(60):.0f}", 3)]
    for v in range(0, 61): L = 26 if v in (1, 25, 50) else 15 if v % 5 == 0 else 7; o.append(t.raya(f"M{x} {y(v):.1f}h{L}", 3.4 if L > 20 else 2.2)) if v % 5 == 0 or v == 1 or L == 7 and v % 1 == 0 else None
    o.append(t.raya("M%d %.0fc-3 -10 -14 -10 -14 -18M%d %.0fc3 -10 14 -10 14 -18" % (x + 46, y(1) + 4, x + 46, y(1) + 4), 3)); o.append(poner(x + 46, y(25) + 14, 0, .5, t.pieza("M0 0C26 -14 30 -48 0 -72C-30 -48 -26 -14 0 0Z", c[6], 5) + t.raya("M0 -4V-54", 4)))
    o.append("".join(poner(x + 48, y(50), i * 72, .5, t.pieza("M0 0C22 -10 22 -40 0 -46C-22 -40 -22 -10 0 0Z", c[8], 5)) for i in range(5)) + t.bola(x + 48, y(50), 6, c[9], 2.4))
    v = min(60, m % 60 if m >= 120 else m); v = min(m, 60) if m < 60 else (m - 60) % 60; Y = y(v); o.append(t.mancha(f"M{x - 5} {Y:.1f}l-24 -12v24Z", c[3]) + (t.raya(f"M{x} {y(0):.0f}V{Y:.1f}", 7, c[3]) if v > .3 else ""))
    return "".join(o)

def raices(c, m, a):
    """De la barra bajan raíces: arrancan como pelos y con los minutos se alargan y se ramifican."""
    b, o, x = barra(c[3]), [], 276.; k = .16 + .84 * (1 - (1 - tramo(m, 0, 55)) ** 1.6)
    while x < 3790:
        L = (a.uniform(14, 35) if a.random() < .6 else a.uniform(7, 14)) * k; w = a.uniform(3.4, 7) * (.5 + .5 * k); s, f = a.uniform(-1, 1) * 9, a.uniform(.7, 2); ancho = 12 + abs(s) + w; cx = x + ancho / 2 + 4
        pt = lambda v: (cx + s * math.sin(v * f * 1.6) * v * k, L * v); i_ = [(pt(v / 6)[0] - w / 2 * (1 - v / 6) - .4, pt(v / 6)[1]) for v in range(7)]; d = [(pt(v / 6)[0] + w / 2 * (1 - v / 6) + .4, pt(v / 6)[1]) for v in range(6, -1, -1)]
        q = [f'<path d="M{cx - w} 0H{cx + w}C{cx + w * .6} 1 {cx + w * .5} 3 {cx + w * .4} 5H{cx - w * .4}C{cx - w * .5} 3 {cx - w * .6} 1 {cx - w} 0Z" fill="{b}"/><path d="{camino(i_ + d)}" fill="{b}"/>']
        for v, e in ((.35, 1), (.55, -1), (.72, 1)):
            h = (L - 9) * .42 * tramo(m, 6 + v * 20, 26 + v * 26)
            if h > 1.5: X, Y = pt(v); h = min(h, 8); q.append(f'<path d="M{X:.1f} {Y:.1f}q{e * h * .8:.1f} {h * .2:.1f} {e * h:.1f} {min(h, 34 - Y):.1f}" fill="none" stroke="{b}" stroke-width="1.5" stroke-linecap="round"/>')
        X, Y = pt(1)
        if m > 50 and L > 20: q.append(f'<circle cx="{X:.1f}" cy="{Y - 2:.1f}" r="{2.6 * tramo(m, 50, 56):.1f}" fill="{c[8]}"/>')
        o += q; x += ancho + 8 + 6 + a.uniform(0, 26)
    return goteo("".join(o))

_plantas, _reloj, _resta, _dia = {}, None, 0., 0
def cuadro(e):
    global _reloj, _resta, _dia
    ya = time.time()
    if _reloj is not None and ya - _reloj > 180: _resta = e.abierto  # TutuFind estuvo cerrado más de tres minutos: semilla nueva
    if _reloj is None or _resta == e.abierto: _dia = e.ahora.date().toordinal()  # la especie es la del día en que se sembró: a medianoche no salta
    _reloj = ya; m = max(0., e.abierto - _resta); dia = _dia; c = PAPELES[dia % len(PAPELES)]; t = Tinta(c)
    k = int(m // 60); edad = m - 60 * k  # cada hora arranca otro brote, mientras el anterior se pasa
    def planta(n):
        q = (dia, n)
        if q not in _plantas:
            if len(_plantas) > 3: _plantas.clear()
            _plantas[q] = Planta(dia * 1000 + n, c)
        return _plantas[q]
    d = [regla(t, c, m), tierra(t, c, random.Random(dia))]
    if k: v = planta(k - 1); x = 500 + 95 * (-1) ** k; d += [v.abajo(x, 60 + edad), v.dibujar(x, 60 + edad, 1, 1 if edad < 40 else max(.01, 1 - (edad - 40) / 19))]
    v = planta(k); x = 500 - (95 * (-1) ** k if k else 0); d += [v.abajo(x, edad), v.dibujar(x, edad) if edad > .8 else ""]
    n = int(m)
    frase = "Semilla. Brota en un minuto" if m < 1 else f"{n} min. Faltan {50 - n} para la flor" if m < 50 else f"{n} min. Floreció: cortá 5 min" if m < 60 else f"{n} min. Se pasó: cortá un rato"
    return {"tema": c[:4], "goteo": raices(c, m, random.Random(dia)), "dibujo": dibujo("".join(d)), "ajustes": {"inicio.frase": frase, "rojo.uso": c[3]}}
