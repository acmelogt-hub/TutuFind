"""Imprenta: todo sitio sale como diario viejo, y el inicio es la tapa del día, con un grabado distinto por fecha y tres ediciones."""
from viva import *
from pixel import Lienzo
import base64
CADA = 20
AJUSTES = {"pestanas.lugar": "Arriba", "barra.forma": "Línea abajo", "titulos.fuente": "AQUI/letra.ttf", "pagina.css": "No", "pagina.ancho_columna": "600", "pagina.imagenes": "En caracteres",
           "estilo.ascii": "Sí", "ascii.donde": "Solo las páginas", "ascii.caracteres": " .·:•░▒▓█▒", "ascii.tamano": "Chico", "ascii.color": "Un solo color", "gota.cae": "No"}
CAMBIA = ("inicio.frase", "rojo.uso")
DIAS = "Lunes Martes Miércoles Jueves Viernes Sábado Domingo".split()
MESES = "ENERO FEBRERO MARZO ABRIL MAYO JUNIO JULIO AGOSTO SEPTIEMBRE OCTUBRE NOVIEMBRE DICIEMBRE".split()
# edición: papel de la ventana, tinta, gris, tinta de color, papel de la hoja, horario
EDICIONES = {"matutina": ("#E9E0CB", "#17130E", "#5B5243", "#A3261A", "#F6F0E0", "5 A 13 H"), "vespertina": ("#EDC4A3", "#22100F", "#613A30", "#0F4C5C", "#F8D9BE", "13 A 20 H"),
             "nocturna": ("#151A26", "#EDE3CB", "#A9A593", "#E8823A", "#1D2434", "20 A 5 H")}
def edicion(h): return "matutina" if 5 <= h < 13 else "vespertina" if 13 <= h < 20 else "nocturna"

# ---- los tipos, ya pasados a puntos
TIPOS = {}
for _l in (pathlib.Path(__file__).parent / "tipos.txt").read_text().splitlines():
    _k, _w, _h, _a, _b = _l.split(); _b = base64.b85decode(_b); _n = (int(_w) + 7) // 8
    TIPOS[_k] = int(_w), int(_a), [bin(1 << 8 * _n | int.from_bytes(_b[i:i + _n], "big"))[3:3 + int(_w)] for i in range(0, len(_b), _n)]
def tipo(l, k, x, base, c):
    w, a, F = TIPOS[k]
    for j, f in enumerate(F):
        i = f.find("1")
        while i >= 0: z = f.find("0", i); z = w if z < 0 else z; l.rect(x + i, base - a + j, z - i, 1, c); i = f.find("1", z)
    return w
def medir(s, q): return sum(7 if x == " " else TIPOS[q + x][0] for x in s)
def componer(l, x, base, s, c, q):
    for y in s: x += 7 if y == " " else tipo(l, q + y, x, base, c)
    return x

# ---- grabado: cada figura deja un tono, y después una trama lo pasa a puntos de tinta
def _trama(n, f): v = sorted((f(x, y), x, y) for y in range(n) for x in range(n)); t = [[0] * n for _ in range(n)]; [t[y].__setitem__(x, 6 + 244 * i // (n * n)) for i, (_, x, y) in enumerate(v)]; return t
TRAMAS = [_trama(6, lambda x, y: -math.cos((x + y) * math.pi / 3) - math.cos((x - y) * math.pi / 3)),     # medio tono a 45 grados
          _trama(4, lambda x, y: abs(y - 1.4) + x * .01),                                                   # buril horizontal
          _trama(5, lambda x, y: abs((x + y) % 5 - 1.9) + y * .01)]                                         # buril inclinado
PUNTO, RAYA, SESGO = 0, 1, 2

def suave(p, cerrada=True, n=8):
    q = [p[-1], *p, p[0], p[1]] if cerrada else [p[0], *p, p[-1]]; s = []
    for a, b, c, d in zip(q, q[1:], q[2:], q[3:]):
        for i in range(n): t = i / n; s.append(tuple(.5 * (2 * b[k] + (c[k] - a[k]) * t + (2 * a[k] - 5 * b[k] + 4 * c[k] - d[k]) * t * t + (3 * b[k] - a[k] - 3 * c[k] + d[k]) * t ** 3) for k in (0, 1)))
    return s if cerrada else [*s, p[-1]]
def redondo(cx, cy, rx, ry=None, a=0., b=math.tau, giro=0.):
    ry = rx if ry is None else ry; n = max(10, int(max(rx, ry) * 1.2)); c, s = math.cos(giro), math.sin(giro); r = []
    for i in range(n + (b - a < math.tau)): t = a + (b - a) * i / n; x, y = rx * math.cos(t), ry * math.sin(t); r.append((cx + x * c - y * s, cy + x * s + y * c))
    return r

class Grabado:
    def __init__(s, w, h): s.w, s.h = w, h; s.t = [bytearray(w) for _ in range(h)]; s.q = [bytearray(w) for _ in range(h)]; s.c = [bytearray(w) for _ in range(h)]
    def fig(s, p, tono=0., trama=PUNTO, color=0., borde=1.4):
        """Rellena el polígono. tono y color: de 0 papel a 1 lleno, número o función de x, y."""
        fijo = None if callable(tono) else round(254 * min(1, max(0, tono))); lados = list(zip(p, [*p[1:], p[0]]))
        for y in range(max(0, math.floor(min(q[1] for q in p))), min(s.h, math.ceil(max(q[1] for q in p)) + 1)):
            v = y + .5; k = sorted(a + (v - b) * (d - a) / (e - b) for (a, b), (d, e) in lados if (b <= v) != (e <= v))
            for a, b in zip(k[::2], k[1::2]):
                a, b = max(0, round(a)), min(s.w, round(b))
                if b <= a: continue
                s.t[y][a:b] = bytes([fijo]) * (b - a) if fijo is not None else bytes(round(254 * min(1, max(0, tono(x, y)))) for x in range(a, b))
                s.q[y][a:b] = bytes([trama]) * (b - a)
                s.c[y][a:b] = bytes(round(254 * min(1, max(0, color(x, y)))) for x in range(a, b)) if callable(color) else bytes([round(254 * color)]) * (b - a)
        if borde: s.trazo([*p, p[0]], borde)
    def trazo(s, p, g=1.4, tono=1.):
        v = round(255 * tono); r = g / 2
        for (a, b), (c, d) in zip(p, p[1:]):
            n = int(max(abs(c - a), abs(d - b)) * 1.3) + 1
            for i in range(n + 1):
                x, y = a + (c - a) * i / n, b + (d - b) * i / n; x0, x1 = max(0, round(x - r)), min(s.w, round(x + r) or 1)
                x1 = max(x1, x0 + 1)
                if x0 < s.w:
                    for j in range(max(0, round(y - r)), min(s.h, max(round(y + r), round(y - r) + 1))): s.t[j][x0:min(x1, s.w)] = bytes([v]) * (min(x1, s.w) - x0)
    def volcar(s, l, x, y, tinta, papel, color):
        for j in range(s.h):
            T = [t[j % len(t)] * (s.w // len(t) + 1) for t in TRAMAS]
            l.f[y + j][x:x + s.w] = bytes(tinta if t > T[q][i] else color if c > TRAMAS[0][(j + 2) % 6][(i + 1) % 6] else papel for i, (t, q, c) in enumerate(zip(s.t[j], s.q[j], s.c[j])))

def bola(cx, cy, r, fuerza=1.): return lambda x, y: fuerza * (min(1, math.hypot(x - cx + r * .35, y - cy + r * .38) / (r * 1.35)) ** 2.2 * .95 + .03)
def caño(x0, x1): return lambda x, y: .06 + 1.5 * abs((x - x0) / (x1 - x0) - .34) ** 1.5
def acostado(y0, y1): return lambda x, y: .05 + 1.45 * abs((y - y0) / (y1 - y0) - .3) ** 1.4

# ---- las figuras. cx, y: centro y base; s: alto
def humo(g, r, x, y, s, dx, n=7):
    for i in range(n, -1, -1):
        f = i / n; R = s * (.10 + .24 * f); X, Y = x + dx * f ** 1.2, y - s * 1.15 * f ** .8 + math.sin(i * 2.1) * s * .07; g.fig(redondo(X, Y, R), bola(X, Y, R, .85))
def globo(g, r, cx, y, s, noche):
    R = s * .36; Y = y - s * .62; f = lambda t: suave([(cx, Y - R), (cx + R * .72 * t, Y - R * .74), (cx + R * t, Y - R * .05), (cx + R * .72 * t, Y + R * .72), (cx + R * .24 * t, Y + R * 1.28), (cx - R * .24 * t, Y + R * 1.28), (cx - R * .72 * t, Y + R * .72), (cx - R * t, Y - R * .05), (cx - R * .72 * t, Y - R * .74)], n=6)
    b = bola(cx, Y, R * 1.15)
    for i, t in enumerate((1, .74, .42, .13)): g.fig(f(t), b, color=.95 if i % 2 == 0 else 0)
    g.fig([(cx - R * .98, Y - R * .12), *[(cx - R * .98 + R * 1.96 * i / 12, Y - R * .12 + R * .16 * math.sin(i / 12 * math.pi)) for i in range(13)], *[(cx + R - R * 2 * i / 12, Y + R * .1 + R * .17 * math.sin(i / 12 * math.pi)) for i in range(13)]], .12)
    for i in range(9): X = cx - R * .8 + R * .2 * i; g.fig(redondo(X, Y + R * (.09 + .15 * math.sin((i + .9) / 9.8 * math.pi)), max(1, s * .012)), 1, borde=0)
    k = s * .085
    for t in (-1, -.35, .35, 1): g.trazo([(cx + R * .3 * t, Y + R * 1.26), (cx + k * t, y - s * .1)], 1)
    g.fig([(cx - k, y - s * .11), (cx + k, y - s * .11), (cx + k * .8, y), (cx - k * .8, y)], .55, SESGO); g.fig([(cx - k * 1.2, y - s * .125), (cx + k * 1.2, y - s * .125), (cx + k * 1.2, y - s * .095), (cx - k * 1.2, y - s * .095)], 0)
def barco(g, r, cx, y, s, noche):
    humo(g, r, cx - s * .02, y - s * .72, s * .55, r.choice((-1, 1)) * s * .85); L = s * .72
    g.trazo([(cx - L * .66, y - s * .2), (cx - L * .66, y - s * .82)], 2); g.trazo([(cx + L * .7, y - s * .22), (cx + L * .7, y - s * .76)], 2)
    for t in (-.66, .7): g.trazo([(cx + L * t, y - s * .78), (cx, y - s * .5)], 1); g.trazo([(cx + L * t, y - s * .78), (cx + L * t * 1.4, y - s * .26)], 1)
    for t in (-.3, .02, .34): a, b = cx + L * (t - .085), cx + L * (t + .085); g.fig([(a, y - s * .42), (a + 2, y - s * .74), (b + 2, y - s * .74), (b, y - s * .42)], caño(a, b), color=.95); g.fig([(a + 1, y - s * .74), (a + 1, y - s * .67), (b + 2, y - s * .67), (b + 2, y - s * .74)], 1)
    g.fig([(cx - L * .56, y - s * .24), (cx - L * .52, y - s * .42), (cx + L * .56, y - s * .42), (cx + L * .6, y - s * .24)], .04)
    for i in range(11): X = cx - L * .47 + L * .095 * i; g.fig([(X, y - s * .37), (X + L * .05, y - s * .37), (X + L * .05, y - s * .3), (X, y - s * .3)], .9, borde=0)
    casco = suave([(cx - L * 1.05, y - s * .27), (cx - L * .4, y - s * .23), (cx + L * .4, y - s * .23), (cx + L * 1.12, y - s * .31)], False) + [(cx + L * .92, y + s * .08), (cx - L * .88, y + s * .08)]
    g.fig(casco, lambda x, Y: .62 + .35 * (Y - y + s * .27) / s / .35, RAYA)
    for i in range(12): g.fig(redondo(cx - L * .78 + L * .145 * i, y - s * .13, max(1.4, s * .017)), 0, borde=1)
def faro(g, r, cx, y, s, noche):
    Y = y - s * .86
    for t in (-1, 1): g.fig([(cx, Y + 2), (cx + t * s * 1.9, Y - s * .3), (cx + t * s * 1.9, Y + s * .16)], .03 if noche else .0, color=.35 if noche else .5, borde=0)
    g.fig(suave([(cx - s * .5, y + 4), (cx - s * .36, y - s * .1), (cx - s * .15, y - s * .17), (cx + s * .16, y - s * .14), (cx + s * .3, y - s * .05), (cx + s * .52, y + 4)]), lambda a, b: .35 + .5 * ((a * 7 + b * 11) % 23 / 23), SESGO)
    w = lambda t: s * (.125 - .055 * t)
    for i in range(6): a, b = i / 6, (i + 1) / 6; ya, yb = y - s * (.13 + .59 * a), y - s * (.13 + .59 * b); g.fig([(cx - w(a), ya), (cx + w(a), ya), (cx + w(b), yb), (cx - w(b), yb)], caño(cx - w(a), cx + w(a)), color=.95 * (i % 2))
    for x0, y0 in ((-.02, .3), (.01, .5)): g.fig(redondo(cx + s * x0, y - s * y0, s * .015, s * .026), 1)
    g.fig([(cx - s * .1, y - s * .755), (cx + s * .1, y - s * .755), (cx + s * .1, y - s * .72), (cx - s * .1, y - s * .72)], .9)
    g.fig([(cx - s * .055, y - s * .755), (cx - s * .055, y - s * .88), (cx + s * .055, y - s * .88), (cx + s * .055, y - s * .755)], 0, color=.7); g.trazo([(cx, y - s * .88), (cx, y - s * .755)], 1)
    g.fig([(cx - s * .08, y - s * .88), *redondo(cx, y - s * .88, s * .066, s * .075, math.pi, math.tau), (cx + s * .08, y - s * .88)], 1); g.trazo([(cx, y - s * .95), (cx, y - s * 1.02)], 1.6)
def ballena(g, r, cx, y, s, noche):
    d = r.choice((-1, 1)); P = lambda q: [(cx + d * s * a, y - s * b) for a, b in q]
    for t in (-1, 0, 1): g.trazo(suave(P([(.4, .62), (.4 + .03 * t, .8), (.4 + .13 * t, .9), (.4 + .24 * t, .8)]), False), 2.2)
    g.fig(suave(P([(-.66, .5), (-.84, .78), (-1.06, .86), (-.98, .7), (-1.1, .56), (-.86, .56), (-.72, .42)])), .55, SESGO)
    cuerpo = suave(P([(.86, .26), (.8, .5), (.5, .64), (.08, .62), (-.34, .5), (-.72, .52), (-.74, .4), (-.4, .22), (0, .06), (.48, .02), (.78, .1)]))
    g.fig(cuerpo, lambda X, Y: .22 + .7 * max(0, min(1, (Y - y + s * .62) / s / .5)) ** .8 if (X * 5 + Y * 9) % 41 > 3 else 0, RAYA)
    panza = suave(P([(.85, .25), (.55, .27), (.2, .2), (-.12, .16), (.02, .06), (.48, .02), (.78, .1)])); g.fig(panza, .04, color=.55)
    for i in range(5): g.trazo(suave(P([(.8 - .05 * i, .215 - .04 * i), (.45, .22 - .04 * i), (.04 + .05 * i, .15 - .02 * i)]), False), 1)
    g.fig(suave(P([(.3, .2), (.12, .0), (-.1, -.12), (-.06, .06), (.12, .22)])), .7, SESGO)
    X, Y = P([(.62, .36)])[0]; g.fig(redondo(X, Y, s * .045), 0); g.fig(redondo(X + d * s * .01, Y, s * .02), 1)
def caracola(g, r, cx, y, s, noche):
    d = r.choice((-1, 1)); R = s * .56; k = .19; X0, Y0 = cx - d * s * .06, y - s * .47; m = math.exp(-k * math.tau); t0 = .25
    def e(t, q=1.): q *= R * math.exp(-k * t); return X0 + d * q * math.cos(t + t0), Y0 - q * math.sin(t + t0) * .96
    n = 15   # cámaras por vuelta: una de cada dos va en color, con sombra del lado de abajo
    for i in range(int(n * 2.6)):
        a, b = i * math.tau / n, (i + 1) * math.tau / n; som = max(0, -math.sin((a + b) / 2 + t0)) if i > 1 else 0
        g.fig([e(a), e(a + (b - a) * .33, 1.025), e(a + (b - a) * .66, 1.025), e(b), e(b, m), e(a, m)], lambda x, Y, v=som: v * .8 + .28 * min(1, abs(math.hypot(x - X0, (Y - Y0) / .96) / R / math.exp(-k * a) - .72) * 3), PUNTO, .95 * (i % 2), 1.6 if i < n else 1.1)
    c = e(math.tau * 2.6); g.fig(redondo(*c, max(2, R * .06)), 1)
    a, b = e(0), e(math.tau); u, v = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2; q = math.hypot(a[0] - b[0], a[1] - b[1]) / 2
    g.fig(redondo(u, v, q, q * .34, giro=math.atan2(a[1] - b[1], a[0] - b[0])), .88, SESGO, borde=2); g.fig(redondo(u, v + q * .03, q * .72, q * .17, giro=math.atan2(a[1] - b[1], a[0] - b[0])), 1)
def planeta(g, r, cx, y, s, noche):
    X, Y, R = cx, y - s * .5, s * .33; giro = r.choice((-.32, .32)); f = lambda q, a, b: redondo(X, Y, R * q, R * q * .24, a, b, giro)
    def anillo(a, b):
        for q, t, c in ((2.0, .2, .95), (1.72, .05, 0), (1.62, .7, 0), (1.44, .1, .95)): g.fig(f(q, a, b) + f(q - .13, a, b)[::-1], t, color=c, borde=1.1)
    anillo(math.pi, math.tau); b = bola(X, Y, R); c, n = math.cos(giro), math.sin(giro)
    g.fig(redondo(X, Y, R), lambda x, y: max(b(x, y), .5 * (math.sin((-(x - X) * n + (y - Y) * c) / R * 9) > .45)), PUNTO, borde=2.2); anillo(0, math.pi)
    for a, q in ((-.95, .055), (.8, .035)): g.fig(redondo(X + s * .62 * a, Y - s * .36 * (1 if a < 0 else -1), s * q), 0)
def dirigible(g, r, cx, y, s, noche):
    d = r.choice((-1, 1)); Y, L, R = y - s * .52, s * .82, s * .25; q = lambda t: R * math.sqrt(max(0, 1 - t * t)) * (1 - .18 * t)
    for t in (-1, 1): g.fig([(cx - d * L * .7, Y + t * R * .3), (cx - d * L * 1.04, Y + t * R * 1.25), (cx - d * L * 1.16, Y + t * R * 1.2), (cx - d * L * .99, Y + t * R * .1)], .15, color=.95)
    N = 24; sup = [(cx + d * L * (i / N * 2 - 1), Y - q(i / N * 2 - 1)) for i in range(N + 1)]; inf = [(x, 2 * Y - z) for x, z in sup]
    g.fig(sup + inf[::-1], acostado(Y - R * 1.05, Y + R * 1.05), borde=2.2)
    for v in (-.62, -.2, .24): g.fig([(cx + d * L * (i / N * 2 - 1), Y + q(i / N * 2 - 1) * v) for i in range(N + 1)] + [(cx + d * L * (i / N * 2 - 1), Y + q(i / N * 2 - 1) * (v + .24)) for i in range(N, -1, -1)], acostado(Y - R * 1.05, Y + R * 1.05), PUNTO, .95, 1)
    for t in (-.5, 0, .5): g.trazo(redondo(cx + d * L * t, Y, R * .12, q(t), -math.pi / 2, math.pi / 2), 1)
    k = s * .27; g.fig([(cx - k, Y + R * .95), (cx + k, Y + R * .95), (cx + k * .8, Y + R * 1.42), (cx - k * .8, Y + R * 1.42)], .85, RAYA)
    for i in range(5): g.fig(redondo(cx - k * .62 + k * .31 * i, Y + R * 1.17, max(1.2, s * .02)), 0, borde=0)
def escarabajo(g, r, cx, y, s, noche):
    cy = y - s * .42; a, b = s * .27, s * .36
    for t in (-1, 1):
        for q in ([(.2, -.14), (.42, -.28), (.46, -.46), (.55, -.5)], [(.24, .04), (.5, .02), (.62, .12), (.7, .1)], [(.2, .2), (.42, .28), (.5, .46), (.58, .5)]): g.trazo([(cx + t * s * u, cy + s * v) for u, v in q], max(2, s * .035))
        g.trazo(suave([(cx + t * s * .06, cy - s * .44), (cx + t * s * .14, cy - s * .56), (cx + t * s * .28, cy - s * .56), (cx + t * s * .32, cy - s * .48)], False), max(1.6, s * .02))
    g.fig(redondo(cx, cy - s * .39, s * .12, s * .1), bola(cx, cy - s * .39, s * .12)); g.fig(redondo(cx, cy - s * .27, s * .215, s * .12), .8, SESGO)
    g.fig(redondo(cx, cy + s * .06, a, b), bola(cx, cy + s * .02, b * 1.02), color=.95, borde=2.4); g.trazo([(cx, cy - s * .29), (cx, cy + s * .42)], 2.4)
    for t in (-1, 1):
        for u, v, q in ((.13, -.1, .055), (.16, .1, .06), (.09, .26, .045)): g.fig(redondo(cx + t * s * u, cy + s * v, s * q, s * q * 1.1), 1, borde=0)
        g.trazo(suave([(cx + t * s * .05, cy - s * .24), (cx + t * s * .04, cy + s * .1), (cx + t * s * .02, cy + s * .38)], False), 1)
def volcan(g, r, cx, y, s, noche):
    humo(g, r, cx, y - s * .72, s * .5, s * .5 * r.choice((-1, 1)), 6)
    for i in range(9): t = (i - 4) / 4; g.trazo(suave([(cx + s * .05 * t, y - s * .66), (cx + s * .2 * t, y - s * (.92 - .1 * abs(t))), (cx + s * .38 * t, y - s * (.72 - .12 * abs(t)))], False), 1.6)
    f = [(cx - s * .95, y + 3), (cx - s * .5, y - s * .22), (cx - s * .24, y - s * .5), (cx - s * .13, y - s * .68), (cx + s * .13, y - s * .68), (cx + s * .26, y - s * .48), (cx + s * .54, y - s * .2), (cx + s, y + 3)]
    g.fig(suave(f[:4], False) + suave(f[4:], False), lambda X, Y: .16 + .75 * max(0, min(1, (X - cx) / s * 1.5 + .35 + .16 * math.sin((X - cx) / (6 + (Y - y + s) * .06)))), SESGO)
    g.fig(suave([(cx - s * .12, y - s * .68), (cx - s * .15, y - s * .5), (cx - s * .1, y - s * .3), (cx - s * .2, y - s * .14), (cx - s * .1, y - s * .08), (cx - s * .02, y - s * .28), (cx + s * .03, y - s * .42), (cx + s * .1, y - s * .3), (cx + s * .13, y - s * .5), (cx + s * .12, y - s * .68)]), 0, color=.95)
    g.fig(redondo(cx, y - s * .68, s * .135, s * .035), .7, color=.95)
def tren(g, r, cx, y, s, noche):
    d = r.choice((-1, 1)); s *= .8; B = lambda a, b, c, e: [(cx + d * s * a, y - s * b), (cx + d * s * c, y - s * b), (cx + d * s * c, y - s * e), (cx + d * s * a, y - s * e)]
    humo(g, r, cx + d * s * .62, y - s * .98, s * .5, -d * s * 1.35)
    g.fig(B(-.98, .2, .98, .29), .9); g.fig(B(-.32, .28, .9, .68), acostado(y - s * .68, y - s * .28)); g.fig(redondo(cx + d * s * .9, y - s * .48, s * .07, s * .2), .55); g.fig(redondo(cx + d * s * .92, y - s * .48, s * .03, s * .1), 0)
    for a in (-.05, .3): g.fig(B(a, .28, a + .05, .68), 0, color=.95)
    g.fig([(cx + d * s * .55, y - s * .66), (cx + d * s * .5, y - s * .96), (cx + d * s * .75, y - s * .96), (cx + d * s * .7, y - s * .66)], .85, RAYA); g.fig(B(.46, .92, .79, .99), 0, color=.95)
    g.fig(redondo(cx + d * s * .14, y - s * .69, s * .1, s * .12, math.pi, math.tau), .2, color=.95)
    g.fig(B(-.92, .28, -.32, .92), .5, SESGO); g.fig(B(-.8, .56, -.46, .82), .0); g.fig(B(-1.0, .9, -.24, .98), 1)
    g.fig([(cx + d * s * .92, y - s * .26), (cx + d * s * 1.22, y - s * .02), (cx + d * s * .92, y - s * .02)], .5, RAYA)
    for a, R in ((-.68, .2), (-.22, .2), (.24, .2), (.62, .12), (.86, .12)):
        X, Y, q = cx + d * s * a, y - s * R, s * R; g.fig(redondo(X, Y, q), 0, borde=max(2, s * .03)); g.fig(redondo(X, Y, q * .28), 1)
        for i in range(8): t = i * math.pi / 4 + a; g.trazo([(X, Y), (X + q * math.cos(t), Y + q * math.sin(t))], 1.3)
    g.trazo([(cx - d * s * .68, y - s * .13), (cx + d * s * .24, y - s * .13)], max(2.4, s * .035))
    g.fig([(0, y), (g.w, y), (g.w, y + 3), (0, y + 3)], 1, borde=0)
    for x in range(-4, g.w, 13): g.fig([(x, y + 5), (x + 8, y + 5), (x + 7, y + 9), (x - 1, y + 9)], 1, borde=0)

FIGURAS = {"GLOBO": (globo, 1.0, "aire"), "VAPOR": (barco, .74, "mar"), "FARO": (faro, .96, "costa"), "BALLENA": (ballena, .86, "aire"), "CARACOLA": (caracola, .86, "tierra"), "ESCARABAJO": (escarabajo, .98, "tierra"), "PLANETA": (planeta, .8, "aire"), "DIRIGIBLE": (dirigible, .72, "aire"), "VOLCÁN": (volcan, .92, "tierra"), "TREN": (tren, .82, "via")}

def cielo(g, r, ed, piso, luna, lado):
    w, noche = g.w, ed == "nocturna"; X, Y = w * (.5 - .33 * lado), piso * (.3 if ed != "vespertina" else .74); todo = [(0, 0), (w, 0), (w, g.h), (0, g.h)]
    if noche:
        g.fig(todo, lambda x, y: .97 - .3 * (y / piso) ** 2, RAYA, borde=0)
        for _ in range(w * g.h // 1500):
            x, y, k = r.uniform(4, w - 4), r.uniform(4, piso * .8), r.choice((0, 0, 1, 2)); g.trazo([(x - k, y), (x + k, y)], 1, 0); g.trazo([(x, y - k), (x, y + k)], 1, 0)
        R = piso * .15; g.fig(redondo(X, Y, R), .78, PUNTO, borde=0)   # la luna de hoy, vista desde el sur
        il = math.cos(luna * math.tau); q = [(X + (-1 if luna < .5 else 1) * R * math.sin(t / 14 * math.pi), Y - R * math.cos(t / 14 * math.pi)) for t in range(15)]; q += [(X + (-1 if luna < .5 else 1) * R * il * math.sin(t / 14 * math.pi), Y - R * math.cos(t / 14 * math.pi)) for t in range(14, -1, -1)]
        g.fig(q, lambda x, y: .3 if (x * 3 + y * 5) % 29 < 5 else 0, borde=0); return
    R = piso * (.13 if ed == "matutina" else .3); clase = r.choice(("rayos", "buril", "nubes")); N = r.choice((14, 18, 22))
    if clase == "rayos": g.fig(todo, lambda x, y: (.34 if int((math.atan2(y - Y, x - X) / math.tau + 1) * N * 2) % 2 else .0), PUNTO, borde=0)
    elif clase == "buril": g.fig(todo, lambda x, y: .52 - .46 * min(1, math.hypot(x - X, (y - Y) * 1.3) / w * 1.7), RAYA, borde=0)
    else: g.fig(todo, lambda x, y: .42 * max(0, 1 - y / piso) ** 1.2, PUNTO, borde=0)
    g.fig(redondo(X, Y, R), 0, color=.95 if ed == "matutina" else lambda x, y: 1 if (y - Y) % 9 > 1 + (y - Y + R) / R * 1.9 else 0)
    if clase == "nubes" or r.random() < .4:
        for k in range(3):
            x, y, q = r.uniform(.05, .95) * w, piso * (.16 + .2 * k), piso * r.uniform(.07, .12)
            for a, b, c in ((-1.7, .1, .7), (1.7, .15, .65), (-.7, -.35, 1), (.75, -.25, .9), (0, .15, .9)): g.fig(redondo(x + q * a, y + q * b, q * c), bola(x + q * a, y + q * b, q * c, .5))
            g.fig([(x - q * 2.4, y + q * .3), (x + q * 2.4, y + q * .3), (x + q * 2, y + q * 1.05), (x - q * 2, y + q * 1.05)], .06, borde=0)

def suelo(g, r, clase, piso, noche):
    w, h = g.w, g.h
    if clase in ("mar", "costa"):
        for i in range(9):
            y = piso + (h - piso) * i / 8.2 - 3; a = 2 + i * .55; l = 15 + i * 4; f = r.uniform(0, l)
            g.fig([(0, h), *[(x, y + a * abs(math.sin((x + f) / l * math.pi)) ** .7 * 1.6) for x in range(0, w + 3, 3)], (w, h)], .78 if i % 2 else .16, RAYA, .5 if i % 4 == 2 else 0, 1.2)
        return
    if clase == "ciudad":
        x = -5
        while x < w:
            b, a = r.randint(13, 30), r.uniform(.12, .42) * piso * .7; y = piso - a; t = r.random()
            techo = [(x, y), (x + b / 2, y - b * .5), (x + b, y)] if t < .35 else redondo(x + b / 2, y, b / 2, b * .55, math.pi, math.tau) if t < .5 else [(x, y), (x + b, y)]
            g.fig([*techo, (x + b, h), (x, h)], r.choice((.9, .55, .3)), r.choice((RAYA, SESGO)))
            for j in range(int(y) + 6, int(piso) + 8, 9):
                for i in range(int(x) + 4, int(x + b) - 4, 7): g.fig([(i, j), (i + 3, j), (i + 3, j + 4), (i, j + 4)], 0, color=.95 * (r.random() < .4), borde=0)
            x += b
        y0 = piso + 8; g.fig([(0, y0), (w, y0), (w, h), (0, h)], .1)
        for j in range(5):   # empedrado
            y, q = y0 + 2 + j * (3 + j), 9 + j * 5
            for x in range(-q + (j % 2) * q // 2, w, q): g.fig([(x + 1, y), (x + q - 2, y), (x + q - 2, y + 2 + j), (x + 1, y + 2 + j)], .5 if (x * 7 + j * 3) % 5 else .0, RAYA, .8 * ((x * 7 + j * 3) % 5 == 0), 0)
        return
    for i, (d, t, m) in enumerate(((-.16, .2, RAYA), (-.03, .5, SESGO), (.07, .1, PUNTO))):
        y = piso + d * piso; a, f, l = piso * r.uniform(.03, .09), r.uniform(0, 6), w / r.uniform(5, 11)
        c = [(x, y + a * math.sin(x / l + f)) if i < 2 else (x, piso + 4 + 2 * math.sin(x / 40 + f)) for x in range(0, w + 6, 6)]
        g.fig([(0, h), *c, (w, h)], t, m, .45 if i == 2 and not noche else 0)
    if clase == "tierra":
        for _ in range(w // 9): x, y = r.uniform(0, w), r.uniform(piso + 12, h); k = r.uniform(2, 5); g.trazo([(x - k, y - k), (x, y), (x + k * .7, y - k * 1.2)], 1)

def grabar(w, h, r, ed, luna):
    """Compone la escena de la fecha: cielo, suelo, figura grande y otra chica, en contrapunto."""
    noche = ed == "nocturna"; grande = r.choice(sorted(FIGURAS)); f, talla, clase = FIGURAS[grande]; g = Grabado(w, h)
    chica = r.choice([q for q in ("GLOBO", "BALLENA", "ESCARABAJO", "PLANETA", "DIRIGIBLE") if q != grande and not (noche and q == "ESCARABAJO")])
    if clase == "aire": clase = r.choice(("ciudad", "mar", "tierra"))
    elif clase == "tierra" and grande != "VOLCÁN": clase = r.choice(("ciudad", "tierra"))
    piso = h * (.8 if clase != "ciudad" else .86); s = min(piso * 1.0, w * .62) * talla; cx = w * r.uniform(.36, .64) if w > h else w / 2; lado = 1 if cx < w / 2 else -1
    if grande in ("BALLENA", "VAPOR", "TREN", "DIRIGIBLE", "PLANETA"): s = min(s, w * .39 if w > h else w * .4); cx = w / 2 - lado * w * .08
    cielo(g, r, ed, piso, luna, lado)
    if clase == "mar" or clase == "costa": suelo(g, r, "mar", piso, noche)
    elif clase != "via": suelo(g, r, clase, piso, noche)
    else: suelo(g, r, "", piso, noche)
    k = s * .34; x = min(w - k * .8, max(k * .8, cx + lado * (s * .5 + w * .5) * .62)); x = w / 2 + lado * (w / 2 - k) if grande in ("BALLENA", "DIRIGIBLE") else x
    FIGURAS[chica][0](g, r, x, piso * (.44 if w > h and grande != "BALLENA" else .3), k, noche)
    base = {"mar": piso + 4, "costa": piso + 8, "via": piso + 8}.get(clase, piso + 9)
    if FIGURAS[grande][2] == "aire": base = piso * (.97 if grande == "GLOBO" else .9)
    if grande == "BALLENA": r = random.Random(0 if lado > 0 else 1)   # la cola, lejos de la figura chica
    f(g, r, cx, base, s, noche)
    if clase in ("mar", "costa") and grande in ("VAPOR", "FARO"):  # olas por delante
        for i in range(3): y = base + i * 7 - (4 if grande == "VAPOR" else 0); g.fig([(0, h), *[(x, y + 5 * abs(math.sin((x + 9 * i) / (17 + 4 * i) * math.pi)) ** .7) for x in range(0, w + 3, 3)], (w, h)], .1 if i % 2 else .7, RAYA, .4 * (i == 1), 1.2)
    return g, grande, chica

# ---- la hoja
FASES = ("NUEVA", "CRECIENTE", "CUARTO CRECIENTE", "CRECIENTE", "LLENA", "MENGUANTE", "CUARTO MENGUANTE", "MENGUANTE")
def titular(a, dia):
    n = (datetime.date(a.year + 1, 1, 1) - a).days - 1
    return ["PRIMER DÍA", f"DE {a.year}"] if dia == 1 else ["ÚLTIMO DÍA", f"DE {a.year}"] if n == 0 else [f"QUEDA{'N' if n > 1 else ''} {n} DÍA{'S' if n > 1 else ''}", f"DE {a.year}"]

def tapa(a, ed, luna):
    T = EDICIONES[ed]; r = random.Random(a.toordinal() * 7 + 3); noche = ed == "nocturna"
    l = Lienzo(440, 440, [T[4], T[1], T[3], mezcla(T[4], T[1], .42), mezcla(T[4], T[1], .16)]); P, N, C, G, S = 1, 2, 3, 4, 5
    X, W = 18, 388; m = X + W // 2
    for i in range(4, 0, -1): l.rect(6 + i * 3, 3 + i * 2, 412, 424, P); l.marco(6 + i * 3, 3 + i * 2, 412, 424, G if i % 2 else N)   # el resto del pliego
    l.rect(6, 3, 412, 424, P); l.marco(6, 3, 412, 424, N)
    dia = a.timetuple().tm_yday; centro = lambda s, y, c, q="5x8", cx=m: l.texto(cx - len(s) * int(q[0]) // 2, y, s, c, q)
    # cabezal: el nombre del diario es el día de la semana
    k = f"d{a.weekday()}"; w, alto, _ = TIPOS[k]; base = 94 - len(TIPOS[k][2]) + alto
    s = f"{dia} DE {366 if a.year % 4 == 0 and (a.year % 100 or a.year % 400 == 0) else 365}"
    l.texto(X, 9, f"EDICIÓN {ed.upper()}", N, "5x8"); l.texto(X + W - len(T[5]) * 5, 9, T[5], N, "5x8")
    tipo(l, k, m - w // 2, base, N); o = (W - w) // 2 - 12
    if o >= 52:  # orejas: la luna y el número
        for x in (X, X + W - o): l.marco(x, 24, o, 66, N); l.marco(x + 2, 26, o - 4, 62, G)
        R = 17; x, y = X + o // 2, 50; il = math.cos(luna * math.tau); d = -1 if luna < .5 else 1; l.disco(x, y, R + 1, N); l.disco(x, y, R, P if noche else G)
        for j in range(-R, R + 1): b = math.sqrt(R * R - j * j); p, q = sorted((d * b, d * b * il)); l.rect(round(x + p), y + j, round(q - p), 1, N if noche else P)
        centro("LUNA", 74, N, cx=x); x = X + W - o // 2; centro("NÚMERO", 34, N, cx=x); v = str(dia); componer(l, x - medir(v, "t") // 2, 70, v, C, "t"); centro("DEL AÑO", 74, N, cx=x)
    y = 97; l.rect(X, y, W, 3, N); l.rect(X, y + 5, W, 1, N)
    s = f"{a.day} DE {MESES[a.month - 1]} DE {a.year}"; centro(s, y + 9, N, "6x13B"); q = (W - len(s) * 6) // 2 - 14; adorno = r.randrange(3)
    for x0 in (X, X + W - q):  # filete de adorno, otro cada día
        for i in range(q // 8):
            x, z = x0 + i * 8 + (q % 8) // 2, y + 15
            if adorno == 0: [l.rect(x + 3 - j, z - 3 + j, 2 * j + 1, 1, C if i % 2 else N) or l.rect(x + 3 - j, z + 3 - j, 2 * j + 1, 1, C if i % 2 else N) for j in range(4)]
            elif adorno == 1: l.disco(x + 3, z, 2, C); l.linea(x - 1, z + 4, x + 3, z - 5, N); l.linea(x + 3, z - 5, x + 7, z + 4, N)
            else: l.rect(x, z - 3, 1, 7, N); l.rect(x, z - 3, 6, 1, N); l.rect(x + 5, z - 3, 1, 5, N); l.rect(x + 2, z + 1, 4, 1, C); l.rect(x, z + 3, 8, 1, N)
    l.rect(X, y + 24, W, 1, N)
    # diagramación: tres armados según la fecha
    arma = r.randrange(3); y = 126; fin = 420; H = (190, 254, 190)[arma]; ancho = (W, 252, W)[arma]; gx = X if arma != 1 or r.random() < .5 else X + W - ancho; gy = y if arma != 2 else y + 34
    g, grande, chica = grabar(ancho - 6, H - 6, r, ed, luna); g.volcar(l, gx + 3, gy + 3, *((P, N, C) if noche else (N, P, C))); l.marco(gx, gy, ancho, H, N, 2)
    pie = f"GRABADO DEL DÍA: {grande} Y {chica}"; l.texto(gx, gy + H + 3, pie, N, "5x8")
    def columna(x, y, w, h, capital=False):
        """Texto de mentira: solo renglones grises, sin palabras."""
        y0 = y; corte = r.randint(5, 11); n = 0
        while y + 3 <= y0 + h:
            n += 1; u = w if n % corte else round(w * r.uniform(.3, .8)); i = 0; sangra = 6 if n % corte == 1 and n > 1 else 0
            if capital and y < y0 + 17: sangra = 21
            i = sangra
            while i < u - 2: z = min(r.randint(5, 21), u - i); l.rect(x + i, y, z, 3, G); i += z + 3
            y += 6
            if n % corte == 0: corte = r.randint(6, 12); n = 0
        if capital: l.rect(x, y0 - 1, 18, 17, C); q = r.choice("ABDEHMPRS"); componer(l, x + 9 - TIPOS["c" + q][0] // 2, y0 + 15, q, P, "c")
    t = titular(a, dia)
    if arma == 1:
        x = X + ancho + 9 if gx == X else X; w = W - ancho - 9; yy = y + 26
        for s in (t[0].split(" ", 1)[0], *t[0].split(" ", 1)[1:], t[1]): componer(l, x + (w - medir(s, "t")) // 2, yy, s, N, "t"); yy += 29
        l.rect(x + w // 2 - 20, yy - 20, 40, 2, C); columna(x, yy - 10, w, gy + H - yy + 8, True); z = gy + H + 15
        for i in range(4): columna(X + i * 99, z, 91, fin - z); i and l.rect(X + i * 99 - 5, z, 1, fin - z - 2, N)
    else:
        s = " ".join(t); yy = gy + H + 40 if arma == 0 else y + 25; componer(l, m - medir(s, "t") // 2, yy, s, N, "t"); z = (yy + 9) if arma == 0 else gy + H + 15
        if arma == 0: q = (W - medir(s, "t")) // 2 - 10; [l.rect(x, yy - 11 + d, q, 1 + (d == 0), C if d == 0 else N) for x in (X, X + W - q) for d in (-4, 0, 5)]
        for i in range(4): columna(X + i * 99, z, 91, fin - z, i == 0); i and l.rect(X + i * 99 - 5, z, 1, fin - z - 2, N)
    # esquina doblada
    for i in range(15): l.rect(418 - 15 + i, 3, 15 - i, 0, 0)
    return l.png(), grande, chica

def colgantes(a, ed):
    """Tipos de plomo colgados de la barra: componen la fecha. Después, tinta fresca."""
    T = EDICIONES[ed]; b = barra(T[3]); l = Lienzo(3840, 36, [b, T[1] if ed == "nocturna" else T[4], mezcla(b, "#000000", .35), T[1]]); r = random.Random(a.toordinal()); x = 272
    for q in f"{DIAS[a.weekday()].upper()} {a.day} DE {MESES[a.month - 1]}":
        if q == " ": x += 11; continue
        w, _, _ = TIPOS["c" + q]; w += 6; y = r.choice((5, 6, 8, 9)); l.rect(x + w // 2 - 1, 0, 2, y, 1); l.rect(x, y, w, 23, 1); l.rect(x, y + 21, w, 2, 3); l.rect(x + w - 1, y, 1, 23, 3)
        componer(l, x + 3, y + 19, q, 2, "c"); x += w + 3
    x += 14
    while x < 3800:
        w = r.randint(9, 26); L = round(3 + 24 * r.random() ** 2.4); g = r.choice((1, 1, 2)); c = x + w // 2
        for j in range(5): k = round((w / 2) * (1 - (j / 5) ** .5)); l.rect(c - k, j, 2 * k + 1, 1, 1)
        l.rect(c - g, 0, 2 * g + 1, L, 1); l.disco(c, L, g + 1.3, 1); x += w + r.choice((3, 3, 5, 16))
    return l.png()

hecho = {}
def cuadro(e):
    ed = edicion(e.hora); f = (e.ahora.date(), ed)
    if hecho.get("de") != f: hecho.update(de=f, dibujo=tapa(e.ahora.date(), ed, e.luna)[0], goteo=colgantes(e.ahora.date(), ed))   # se graba una vez por edición
    return {"tema": EDICIONES[ed][:4], "goteo": hecho["goteo"], "dibujo": hecho["dibujo"], "ajustes": {"rojo.uso": EDICIONES[ed][3], "inicio.frase": f"{DIAS[e.ahora.weekday()]} {e.ahora.day}/{e.ahora.month}, {ed}"}}
