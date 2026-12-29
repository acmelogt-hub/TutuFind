"""Bestiario: cada día aparece un bicho que no existió antes y no vuelve, con su ficha; a la noche, el mismo, bajo luz ultravioleta."""
from viva import *
from pixel import *
CADA = 1
AJUSTES = {"titulos.fuente": str(AQUI / "pixel.ttf"), "pestanas.lugar": "Arriba", "barra.forma": "Píldora", "pagina.ancho_columna": "600"}
CAMBIA = ("inicio.frase", "rojo.uso")
W, H, PISO = 146, 146, 132  # la escena, en puntos gordos
# colores del lienzo: 1 tinta, 2 piel, 3 brillo, 4 segunda piel, 5 papel, 6 gris, 7 acento, 8 escena, 9 lo que solo se ve de noche
TINTA, PIEL, BRILLO, PIEL2, PAPEL, GRIS, ACENTO, ESCENA, OCULTO = range(1, 10)
# fondo, tinta, gris y acento de la ventana; después: línea del dibujo, piel, brillo, segunda piel, papel, gris de la ficha, faja, escena
DIAS = [("#1B1A17", "#EFE6C8", "#A79F86", "#E2A33B", "#1B1A17", "#C9BE98", "#F5EDD2", "#8F8567", "#EFE6C8", "#6E664A", "#3A362C", "#2A2720"),
        ("#F1E4C3", "#231B12", "#6A5B40", "#A03A17", "#231B12", "#D9772B", "#FBEBC4", "#2F8F86", "#FAF1DA", "#6A5B40", "#231B12", "#E9C877"),
        ("#7CC4B4", "#0B1816", "#23403B", "#12302C", "#0E1F1D", "#E8B23A", "#FFF3CC", "#D2552F", "#F5E9C8", "#54614F", "#0E1F1D", "#3FA097"),
        ("#E9DCC0", "#1D2430", "#565C62", "#1F5C73", "#1D2430", "#5FA8B0", "#F2EFD8", "#D9A441", "#F6EDD6", "#5A6066", "#1F4A5C", "#D8C08A"),
        ("#231A1E", "#F4DFC4", "#B59E8E", "#EE8A6A", "#231A1E", "#E07A5F", "#FBE3C6", "#6E9C8B", "#F4DFC4", "#6E574C", "#3B2A30", "#D9A98C"),
        ("#E3B23C", "#1C1505", "#4A3A0D", "#3A2A12", "#1C1505", "#4F9A94", "#EAF2D9", "#C4482A", "#FBF0CD", "#665327", "#2B2008", "#F0D285"),
        ("#17232A", "#E9E3CF", "#97A29D", "#6FC2B4", "#101A20", "#6FB3A6", "#F1ECD6", "#D98E3F", "#E9E3CF", "#54615F", "#24363F", "#9DB5AA"),
        ("#EFE9DA", "#1A1A1A", "#5E5A52", "#7A4A12", "#1A1A1A", "#B8AF9A", "#FFFDF4", "#C58A2E", "#FFFCF2", "#5E5A52", "#1A1A1A", "#D6CDB8")]
NOCHES = [("#110A2B", "#EDE6FF", "#A79CD6", "#B8FF3C", "#07031A", "#4B2C9C", "#A98BFF", "#2A4FB0", "#1C1145", "#A79CD6", "#2C1A66", "#1E1250", "#B8FF3C"),
          ("#04191F", "#DDFBFF", "#86B9C4", "#FF7BD5", "#010C10", "#0F5F78", "#5BD6E8", "#4B3A9E", "#082832", "#86B9C4", "#0D4252", "#07303C", "#FF7BD5"),
          ("#1C0820", "#FFE9FB", "#C798C9", "#5CFFE0", "#0D0210", "#7A1F7E", "#F07BE8", "#3E3AA8", "#2E1034", "#C798C9", "#4F1B58", "#33103A", "#5CFFE0")]
MESES = "ene feb mar abr may jun jul ago sep oct nov dic".split()

class Bicho:
    def __init__(s, a): s.a = a; s.z = [[-1e9] * W for _ in range(H)]; s.id = [bytearray(W) for _ in range(H)]; s.c = [bytearray(W) for _ in range(H)]; s.n = 0; s.ojos, s.bocas, s.despues, s.zonas = [], [], [], []; s.patas = s.dientes = 0; s.rasgos = []
    def nuevo(s): s.n += 1; return s.n
    def bola(s, cx, cy, rx, ry, z, k, piel=PIEL, dibujo=None, giro=0., sombra=0.):
        """Un elipsoide con luz de arriba a la izquierda, resuelto en trama."""
        R = max(rx, ry); co, se = math.cos(giro), math.sin(giro)
        for y in range(max(0, int(cy - R)), min(H, int(cy + R) + 2)):
            fz, fi, fc, b = s.z[y], s.id[y], s.c[y], BAYER[y & 7]; dy = y - cy
            for x in range(max(0, int(cx - R)), min(W, int(cx + R) + 2)):
                dx = x - cx; u, v = (dx * co + dy * se) / rx, (dy * co - dx * se) / ry; d = u * u + v * v
                if d > 1: continue
                h = math.sqrt(1 - d); q = z + h * min(rx, ry)
                if q <= fz[x]: continue
                t = .2 + .95 * max(0, (-u * .5 - v * .62) * 1 + h * .55) - sombra
                if dibujo: t += dibujo(u, v, h)
                fz[x], fi[x] = q, k
                fc[x] = (piel if t * 2 > b[x & 7] else TINTA) if t < .5 else (BRILLO if t * 2 - 1 > b[x & 7] else piel)
    def tubo(s, p, r0, r1, z, k=None, piel=PIEL, dibujo=None, paso=.4, dz=0.):
        """Una cadena de bolas que sigue una curva por los puntos p."""
        k = k or s.nuevo(); c = curva(p); L = sum(math.dist(u, v) for u, v in zip(c, c[1:])) or 1; n = max(3, int(L / max(1., min(r0, r1) * paso))); 
        for i in range(n + 1):
            t = i / n; x, y = c[round(t * (len(c) - 1))]; r = r0 + (r1 - r0) * t
            s.bola(x, y, r, r, z + dz * t, k, piel, dibujo and (lambda u, v, h, t=t: dibujo(u, t * L / 6, h)))
        return k
    def contorno(s):
        """Línea alrededor de cada pieza y una más afuera, para que la silueta recorte limpia."""
        marcar = []
        for y in range(H):
            for x in range(W):
                k = s.id[y][x]
                for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    X, Y = x + i, y + j
                    q = s.id[Y][X] if 0 <= X < W and 0 <= Y < H else 0
                    if q != k and q and (not k or s.z[Y][X] > s.z[y][x] + .8): marcar.append((x, y)); break
        for x, y in marcar: s.c[y][x] = TINTA; s.id[y][x] = s.id[y][x] or 255
    # --- piezas sueltas, dibujadas encima
    def p(s, x, y, c, w=1, h=1):
        for j in range(int(y), int(y + h)):
            for i in range(int(x), int(x + w)):
                if 0 <= i < W and 0 <= j < H: s.c[j][i] = c; s.id[j][i] = s.id[j][i] or 255
    def disco(s, x, y, r, c):
        for j in range(math.floor(-r), math.ceil(r) + 1):
            if abs(j) <= r: m = math.sqrt(r * r - j * j); s.p(round(x - m), round(y + j), c, max(1, round(2 * m)))
    def raya(s, x0, y0, x1, y1, c, g=1):
        n = int(max(abs(x1 - x0), abs(y1 - y0))) or 1
        for i in range(n + 1): s.p(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), c, g, g)

def curva(p, n=14):
    """Catmull-Rom: pasa por todos los puntos."""
    if len(p) == 2: return [(p[0][0] + (p[1][0] - p[0][0]) * i / n, p[0][1] + (p[1][1] - p[0][1]) * i / n) for i in range(n + 1)]
    q = [p[0], *p, p[-1]]; r = []
    for a, b, c, d in zip(q, q[1:], q[2:], q[3:]):
        for i in range(n):
            t = i / n; r.append(tuple(.5 * (2 * b[k] + (c[k] - a[k]) * t + (2 * a[k] - 5 * b[k] + 4 * c[k] - d[k]) * t * t + (3 * b[k] - a[k] - 3 * c[k] + d[k]) * t ** 3) for k in (0, 1)))
    return [*r, p[-1]]

# ---- anatomía: cada cosa se anota, así la ficha cuenta lo que de verdad se ve
def pelaje(a):
    """Un dibujo de piel, en función del lugar en el cuerpo."""
    k = a.randrange(6); f = a.uniform(5, 9)
    if k == 0: return lambda u, v, h: -.38 if math.sin(v * f + math.sin(u * 3)) > .45 else 0
    if k == 1: m = [(a.uniform(-.8, .8), a.uniform(-.8, .8), a.uniform(.1, .24)) for _ in range(9)]; return lambda u, v, h: -.42 if any((u - x) ** 2 + (v % 2 - 1 - y) ** 2 < r * r for x, y, r in m) else 0
    if k == 2: return lambda u, v, h: -.3 if (math.sin(u * f * 1.4 + (int(v * f) % 2) * 1.5) > 0) == (math.sin(v * f * 1.6) > 0) else .04
    if k == 3: return lambda u, v, h: .4 if v > .15 + u * u * .5 else -.1
    if k == 4: return lambda u, v, h: -.34 if (v * f * .8 + abs(u) * 2.2) % 2 < .7 else 0
    return None

def pata(b, x, y, xf, yf, r, z, pie, lado=1, rodilla=0., piel=PIEL):
    """De la cadera (x, y) al piso (xf, yf)."""
    k = b.nuevo(); b.patas += 1; alto = {"bota": 7, "rueda": 5, "pie": 3, "garra": 1, "taco": 5, "ventosa": 2}[pie]
    b.tubo([(x, y), ((x + xf) / 2 + rodilla, (y + yf) / 2 - abs(rodilla) * .5), (xf, yf - alto)], r, max(1.6, r * .72), z, k, piel)
    if pie == "bota": k = b.nuevo(); b.bola(xf, yf - 7, r + 1.6, 5, z + 3, k, PIEL2); b.bola(xf + lado * (r * .7 + 1), yf - 3, r + 4, 3.6, z + 4, k, PIEL2); b.despues.append(lambda: b.p(xf + lado * (r * .7 + 1) - r - 4, yf, TINTA, 2 * r + 9, 2))
    elif pie == "rueda": k = b.nuevo(); b.bola(xf, yf - 5, 6, 6, z + 5, k, PIEL2); b.despues.append(lambda: (b.disco(xf, yf - 5, 3, BRILLO), b.disco(xf, yf - 5, 1, TINTA)))
    elif pie == "pie":
        k = b.nuevo(); b.bola(xf + lado * 3, yf - 2.5, r + 5, 3.4, z + 4, k, piel)
        b.despues.append(lambda: [b.p(xf + lado * (3 + r + 4 - i * 3), yf - 2, TINTA, 1, 3) for i in range(1, 4)])
    elif pie == "taco": k = b.nuevo(); b.bola(xf + lado * 2, yf - 4, r + 3, 3.2, z + 4, k, PIEL2); b.despues.append(lambda: (b.p(xf - lado * (r + 1), yf - 4, TINTA, 2, 6), b.p(xf + lado * 2 - r - 1, yf + 1, TINTA, 2 * r + 4, 1)))
    elif pie == "ventosa": b.bola(xf, yf - 1, r + 4, 2.6, z + 4, b.nuevo(), PIEL2)
    else: b.despues.append(lambda: [b.raya(xf, yf - 2, xf + i * (r + 3), yf + 1, TINTA, 2) for i in (-1, 0, 1)])

def ojo(b, x, y, r, mira=(.3, .2), tipo=0, parpado=0.): b.ojos.append((x, y, r, mira, tipo, parpado))
def abrir(b, o, cerrado, noche):
    x, y, r, (mx, my), tipo, parpado = o
    b.disco(x, y, r + 1.2, TINTA)
    if cerrado:
        b.disco(x, y, r, PIEL)
        for i in range(-int(r), int(r) + 1): b.p(x + i, y + round(math.sqrt(max(0, r * r - i * i)) * .45), TINTA, 1, 1 + (r > 5))
        return
    b.disco(x, y, r, BRILLO if not noche else OCULTO)
    q = max(1, r * (.5 if tipo != 3 else .34)); px, py = x + mx * (r - q), y + my * (r - q)
    if tipo == 1 and r > 3: b.p(round(px - r * .75), round(py) - 1, TINTA, round(r * 1.5), max(2, r // 3))
    elif tipo == 2 and r > 3: b.p(round(px) - 1, round(py - r * .75), TINTA, max(2, r // 3), round(r * 1.5))
    else: b.disco(px, py, q, TINTA)
    if r > 3 and tipo in (0, 3): b.p(round(px - q * .5), round(py - q * .6), BRILLO, max(1, q // 2.5), max(1, q // 2.5))
    if parpado and r > 3:
        for j in range(int(-r), int(-r + 2 * r * parpado)): m = math.sqrt(max(0, r * r - j * j)); b.p(round(x - m), round(y + j), PIEL, round(2 * m))
        j = int(-r + 2 * r * parpado); m = math.sqrt(max(0, r * r - j * j)); b.p(round(x - m), round(y + j), TINTA, round(2 * m))

def boca(b, x, y, w, tipo, curva_=.25):
    a = b.a; w = max(6, w); b.zonas.append((x, y, w))
    if tipo == "muelas":  # sonrisa de persona, demasiado ancha
        d = max(4, w // 5); alto = max(6, w * .24); falta = a.randrange(9); n = 0
        def dibujar():
            for i in range(-w, w + 1):
                t = i / w; yy = y - curva_ * w * t * t; al = alto * (1 - t ** 4) ** .5
                b.p(x + i, yy - 1, TINTA, 1, al + 2)
                if abs(i) < w - 1:
                    pieza = (i + w) // d
                    if (i + w) % d and pieza != falta and al > 3: b.p(x + i, yy, BRILLO, 1, al * .46); b.p(x + i, yy + al * .46 + 1, BRILLO, 1, max(0, al * .4 - 1))
        b.dientes += 2 * (2 * w // d - (falta < 2 * w // d)); b.rasgos.append("dentudus")
    elif tipo == "colmillos":
        n = max(3, w // 4)
        def dibujar():
            for i in range(-w, w + 1): t = i / w; b.p(x + i, y - curva_ * w * t * t, TINTA, 1, 2)
            for k in range(n):
                X = x - w + (2 * k + 1) * w / n; yy = y - curva_ * w * ((X - x) / w) ** 2 + 1; L = 5 if k % 2 else 8
                for j in range(L): q = (1 - j / L) * 2.6; b.p(round(X - q) - 1, yy + j, TINTA, round(2 * q) + 3); b.p(round(X - q), yy + j, BRILLO, max(1, round(2 * q)))
        b.dientes += n; b.rasgos.append("colmillata")
    elif tipo == "lengua":
        def dibujar():
            for i in range(-w, w + 1): t = i / w; b.p(x + i, y - curva_ * w * t * t, TINTA, 1, 2)
            q = max(3, w // 3); b.p(x + 1, y, TINTA, 2 * q + 2, 9); b.disco(x + 2 + q, y + 9, q + 1.2, TINTA); b.p(x + 2, y + 1, PIEL2, 2 * q, 8); b.disco(x + 2 + q, y + 9, q, PIEL2); b.p(x + 2 + q, y + 1, TINTA, 1, 8)
        b.rasgos.append("lenguada")
    elif tipo == "bigote":
        def dibujar():
            for l in (-1, 1):
                for i in range(w + 5): t = i / (w + 4); g = 5 * (1 - t) + 1; b.p(x + l * i, y - math.sin(t * 3.6) * 4 + 3 * t - g / 2, TINTA, 1, g)
            b.p(x - 3, y + 7, TINTA, 7, 2)
        b.rasgos.append("bigotensis")
    else:
        def dibujar():
            for i in range(-w, w + 1): t = i / w; b.p(x + i, y - curva_ * w * t * t, TINTA, 1, 2)
            b.p(x - w - 1, y - curva_ * w - 2, TINTA, 2, 4); b.p(x + w, y - curva_ * w - 2, TINTA, 2, 4)
    b.bocas.append(dibujar)

def cosa(b, x, y, dx, dy, largo, tipo, z):
    """Lo que sale de la cabeza: la punta de una antena cambia de bicho a bicho."""
    a = b.a; X, Y = max(9, min(W - 9, x + dx * largo)), max(10, y + dy * largo)
    if tipo == "cuerno":
        b.tubo([(x, y), ((x + X) / 2 + dx * 5, (y + Y) / 2 + 3), (X, Y)], 4.6, 1.2, z, None, PIEL2, lambda u, v, h: -.35 if v * 1.5 % 1 < .35 else 0); b.rasgos.append("cornuda"); return
    if tipo == "oreja": k = b.nuevo(); b.tubo([(x, y), ((x + X) / 2, (y + Y) / 2), (X, Y)], 4, 8, z, k); return
    b.tubo([(x, y), ((x + X) / 2 - dx * 4, (y + Y) / 2), (X, Y)], 1.7, 1.3, z)
    if tipo == "foco": b.bola(X, Y - 3, 5.5, 6, z + 4, b.nuevo(), BRILLO); b.despues.append(lambda: (b.p(X - 2, Y + 3, TINTA, 5, 1), b.p(X - 2, Y + 5, TINTA, 5, 1), b.p(X - 1, Y - 4, TINTA, 1, 5), b.p(X + 1, Y - 4, TINTA, 1, 5))); b.rasgos.append("luminífera")
    elif tipo == "bandera": b.despues.append(lambda: [b.p(X, Y - 2 + j, ACENTO if 0 < j < 7 else TINTA, max(2, 12 - abs(j - 3) * 2)) for j in range(8)]); b.rasgos.append("patriótica")
    elif tipo == "ojo": ojo(b, X, Y, 6, (a.uniform(-.6, .6), a.uniform(-.4, .8)), a.randrange(4)); b.bola(X, Y, 7, 7, z + 5, b.nuevo())
    elif tipo == "borla": b.bola(X, Y, 4.5, 4.5, z + 4, b.nuevo(), PIEL2)
    elif tipo == "hoja": k = b.nuevo(); [b.bola(X + i * 5, Y + j * 4, 5, 3.6, z + 4, k, PIEL2) for i, j in ((-1, 0), (1, 0), (0, -1))]; b.rasgos.append("trebolar")

def cara(b, cx, cy, r, n=None, ancho=1.):
    """Ojos y boca en una zona de radio r. Los ojos nunca se pisan entre sí."""
    a = b.a; n = n or a.choice((1, 1, 2, 2, 2, 3, 3, 4, 5) if r > 23 else (1, 1, 2, 2, 3)); mira = (a.uniform(-.7, .7), a.uniform(-.1, .7)); tipo = a.randrange(4); par = a.choice((0, 0, .25, .42)); bizco = a.random() < .3
    if n == 1: ojo(b, cx, cy - r * .22, r * .42, mira, tipo, par); b.rasgos.append("cíclopa")
    elif n == 2:
        q, w = r * a.uniform(.2, .3), r * a.uniform(.12, .3) if a.random() < .4 else 0
        for l in (-1, 1): ojo(b, cx + l * r * .42 * ancho, cy - r * .24, max(2.2, q + (w * l if w else 0) * .5), ((-l * .8, .1) if bizco else mira), tipo, par)
        if bizco: b.rasgos.append("bizcor")
    elif n == 3: ojo(b, cx, cy - r * .5, r * .25, mira, tipo, par); [ojo(b, cx + l * r * .46 * ancho, cy - r * .1, r * .19, mira, tipo, par) for l in (-1, 1)]
    else:
        for i in range(n): t = (i - (n - 1) / 2) / (n - 1) * 2; ojo(b, cx + t * r * .66 * ancho, cy - r * (.42 - .22 * t * t), min(r * (.21 - .012 * n), r * .66 * ancho / (n - 1) * .86) * (1.12 if i % 2 else .78), mira, tipo, 0)
    boca(b, round(cx), round(cy + r * .42), round(r * a.uniform(.42, .66) * ancho), a.choice(("muelas", "muelas", "colmillos", "lengua", "bigote", "mueca")), a.uniform(-.05, .32))

def verrugas(b, cx, cy, rx, ry, z, k):
    for _ in range(b.a.randrange(4, 9)): t, q = b.a.uniform(0, math.tau), b.a.uniform(.55, .92); r = b.a.uniform(1.6, 3.4); b.bola(cx + rx * q * math.cos(t), cy + ry * q * math.sin(t), r, r, z + 60, b.nuevo(), PIEL2)
    b.rasgos.append("verrugosa")

def pelos(b, cx, cy, rx, ry, t0=math.pi, t1=math.tau, largo=7):
    a = b.a; m = [(t0 + (t1 - t0) * i / 40 + a.uniform(-.04, .04), a.uniform(.5, 1.2) * largo) for i in range(41)]
    b.despues.append(lambda: [b.raya(cx + rx * .93 * math.cos(t), cy + ry * .93 * math.sin(t), cx + (rx + L) * math.cos(t + .12), cy + (ry + L) * math.sin(t + .12), TINTA) for t, L in m]); b.rasgos.append("peluda")

def ala(b, x, y, l, tipo, z):
    k = b.nuevo()
    if tipo == 0:  # de murciélago, demasiado chica
        for i in range(4): t = -1.15 + i * .42; X, Y = x + l * 27 * math.cos(t), y + 24 * math.sin(t); b.tubo([(x, y), ((x + X) / 2, (y + Y) / 2 - 4), (X, Y)], 5 - i * .5, 3, z, k, PIEL2)
    elif tipo == 1: b.bola(x + l * 14, y - 10, 17, 7, z, k, BRILLO, lambda u, v, h: -.8 if abs(math.sin(u * 7)) < .16 or abs(v) < .08 else 0, -l * .6); b.bola(x + l * 12, y + 3, 12, 5, z - 2, b.nuevo(), BRILLO, lambda u, v, h: -.8 if abs(math.sin(u * 7)) < .16 else 0, l * .3)
    else:
        for i in range(5): t = .2 - i * .3; b.bola(x + l * 13 * math.cos(t), y + 13 * math.sin(t), 13, 4.4, z - i, b.nuevo(), PIEL2 if i % 2 else PIEL, None, l * t)
    b.rasgos.append("alada")

PIES = ("bota", "bota", "garra", "pie", "taco", "rueda", "ventosa"); PUNTAS = ("foco", "bandera", "ojo", "borla", "hoja", "cuerno", "cuerno", "oreja")

def saco(b):
    a = b.a; rx, ry = a.uniform(33, 44), a.uniform(34, 44); cx, cy = 73, PISO - 14 - ry; k = b.nuevo(); d = pelaje(a); pie = a.choice(PIES)
    for i in range(n := a.choice((2, 2, 3, 4))): t = (i - (n - 1) / 2) / max(1, n - 1) * 2; pata(b, cx + t * rx * .55, cy + ry * .75, cx + t * rx * .72, PISO, 5, -20, pie, 1 if t >= 0 else -1)
    b.bola(cx, cy + 5, rx, ry - 5, 0, k, PIEL, d); b.bola(cx, cy - ry * .42, rx * a.uniform(.62, .85), ry * .58, 0, k, PIEL, d)
    if a.random() < .6: [ala(b, cx + l * rx * .8, cy - 4, l, q, -30) for q in [a.randrange(3)] for l in (-1, 1)]
    else:
        for l in (-1, 1): b.tubo([(cx + l * rx * .85, cy), (cx + l * (rx + 11), cy + a.uniform(-4, 14)), (cx + l * (rx + a.uniform(4, 16)), cy + a.uniform(-22, 26))], 4.4, 3, 6, None, PIEL)
    q = a.choice(PUNTAS); [cosa(b, cx + l * rx * .35, cy - ry * .85, l * .5, -.9, a.uniform(16, 24), q, -8) for l in (-1, 1)]
    if a.random() < .5: verrugas(b, cx, cy, rx, ry, 0, k)
    if a.random() < .5: pelos(b, cx, cy - ry * .3, rx * .8, ry * .68)
    cara(b, cx, cy - 2, min(rx, ry) * .92)
    return cx, cy, rx, ry

def zancudo(b):
    a = b.a; r = a.uniform(19, 25); cx, cy = 73, a.uniform(36, 48); n = a.choice((3, 4, 5, 6)); pie = a.choice(("bota", "taco", "garra", "ventosa", "pie")); k = b.nuevo()
    for i in range(n): t = (i - (n - 1) / 2) / (n - 1) * 2; pata(b, cx + t * r * .6, cy + r * .6, cx + t * 52 + a.uniform(-3, 3), PISO - (i % 2) * 5, 2.8, -20 - (i % 2) * 6, pie, 1 if t >= 0 else -1, t * 26 or a.choice((-9, 9)))
    b.bola(cx, cy, r * a.uniform(1, 1.35), r, 0, k, PIEL, pelaje(a))
    q = a.choice(("foco", "bandera", "borla", "hoja", "cuerno")); [cosa(b, cx + l * r * .4, cy - r * .8, l * .7, -.8, 17, q, -8) for l in ((-1, 1) if a.random() < .6 else (0,))]
    if a.random() < .5: pelos(b, cx, cy, r, r, .5, 2.6, 9)
    cara(b, cx, cy, r * .98, ancho=1.1)
    return cx, cy, r, r

def gusano(b):
    a = b.a; n = a.randrange(7, 10); k = b.nuevo(); d = pelaje(a); pie = a.choice(("bota", "garra", "ventosa", "taco")); l = a.choice((-1, 1)); lomo = a.uniform(5, 16)
    p = curva([(73 - l * 58, PISO - 17), (73 - l * 36, PISO - 20 - lomo), (73 - l * 8, PISO - 17), (73 + l * 24, PISO - 28), (73 + l * 30, 72), (73 + l * 14, 42)], 20); q = [p[round(i * (len(p) - 1) / n)] for i in range(n + 1)]
    for i, (x, y) in enumerate(q):
        r = 10 + 5 * i / n + (4 if i == n else 0)
        if i < n and y > 84: pata(b, x, y + 4, x + l * 3, PISO, 2.4, -20, pie, l)
        if i < n: b.bola(x, y, r, r, i * 2, b.nuevo(), PIEL if i % 2 else PIEL2, d if i % 2 else None)
    x, y = q[-1]; b.bola(x, y, 24, 21, 30, b.nuevo(), PIEL)
    u = a.choice(PUNTAS); [cosa(b, x + s * 9, y - 15, s * .6, -.8, a.uniform(12, 18), u, 10) for s in (-1, 1)]
    if a.random() < .6: b.tubo([q[0], (q[0][0] - l * 5, q[0][1] - 14), (q[0][0] + l * 5, q[0][1] - 26)], 4, 1.3, -5)
    if a.random() < .5: [pelos(b, *v, 11, 11, 3.6, 5.8, 6) for v in q[1:-2]]
    cara(b, x, y, 21, ancho=1.15)
    return x, y, 24, 21

def medusa(b):
    a = b.a; rx, ry = a.uniform(40, 50), a.uniform(30, 38); cx, cy = 73, 58; k = b.nuevo(); n = a.randrange(5, 9); f = a.uniform(.5, 1.1); punta = a.choice(("nada", "zapato", "ojo", "nudo"))
    for i in range(n):
        t = (i - (n - 1) / 2) / (n - 1) * 2; X = cx + t * rx * .82; L = a.uniform(40, 62) * (1 - .25 * abs(t)); s = a.choice((-1, 1)); y0 = cy + 6
        q = [(X, y0), (X + s * 8 * f, y0 + L * .3), (X - s * 8 * f, y0 + L * .65), (X + t * 10, min(PISO - 6, y0 + L))]
        b.tubo(q, 5 - abs(t), 2, -10 - i % 2 * 9, None, PIEL2 if i % 2 else PIEL, lambda u, v, h: -.3 if v % 1.2 < .4 else 0); x, y = q[-1]
        if punta == "zapato": m = b.nuevo(); b.bola(x, y, 4, 4, 0, m, PIEL2); b.bola(x + (1 if t >= 0 else -1) * 4, y + 3, 7, 3.4, 1, m, PIEL2); b.patas += 1
        elif punta == "ojo" and i % 2 == 0: b.bola(x, y, 6, 6, 0, b.nuevo()); ojo(b, x, y, 5, (0, .6), 0)
        elif punta == "nudo": b.bola(x, y, 4, 4, 0, b.nuevo(), PIEL2)
    if punta != "zapato": b.patas += n
    b.rasgos.append("calzata" if punta == "zapato" else "colgante"); d = pelaje(a)
    b.bola(cx, cy - 4, rx, ry, 0, k, PIEL, d); b.bola(cx, cy + ry * .5, rx * 1.02, ry * .36, 4, k, PIEL)
    for i in range(9): t = (i - 4) / 4; b.bola(cx + t * rx * .92, cy + ry * .74 - abs(t) * 5, 6, 5, 22 - abs(t) * 12, b.nuevo(), PIEL2)
    if a.random() < .6: q = a.choice(PUNTAS); cosa(b, cx, cy - ry, a.uniform(-.3, .3), -.9, 14, q, 10)
    cara(b, cx, cy - 3, ry * .84, ancho=1.25)
    return cx, cy - 4, rx, ry

def cuelludo(b):
    a = b.a; l = a.choice((-1, 1)); rx, ry = a.uniform(30, 37), a.uniform(20, 26); cx, cy = 73 - l * 8, 92; k = b.nuevo(); d = pelaje(a); pie = a.choice(PIES)
    for i, (x, z) in enumerate(((-.62, -14), (.5, -14), (-.4, 8), (.72, 8))): pata(b, cx + x * rx, cy + ry * .5, cx + x * rx * 1.1, PISO - (4 if z < 0 else 0), 4.6, z, pie, l, 0, PIEL2 if z < 0 else PIEL)
    b.bola(cx, cy, rx, ry, 0, k, PIEL, d)
    m = a.choice((1, 1, 2, 3)); fin = [[(20, 34)], [(36, 30), (-14, 38)], [(44, 48), (12, 24), (-26, 42)]][m - 1]
    for i, (x, y) in enumerate(fin):
        X = cx + l * x; R = (18, 14.5, 12.5)[m - 1]; s = b.nuevo(); b.tubo([(cx + l * rx * (.5 - i * .4), cy - 4), (cx + l * (rx * (.75 - i * .5) + 4), (cy + y) / 2 + 6), (X, y + 5)], 9 - m, 6, 4 - i * 2, s, PIEL, lambda u, v, h: -.3 if v % 1.6 < .5 else 0)
        b.bola(X, y, R * 1.12, R, 24, b.nuevo(), PIEL); b.bola(X + l * R * .6, y + R * .35, R * .8, R * .6, 28, b.n, PIEL)
        q = a.choice(("cuerno", "oreja", "foco", "borla")); [cosa(b, X + e * R * .5, y - R * .7, e * .5, -.85, 11, q, 12) for e in (-1, 1)]
        cara(b, X + l * 2, y + 1, R, a.choice((1, 2, 2, 3)))
    if m > 1: b.rasgos.append(("", "", "bicéfala", "tricéfala")[m])
    X = cx - l * rx; b.tubo([(X + l * 5, cy - 4), (X - l * 10, cy - 14), (X - l * 6, cy - 30)], 4.5, 2, -4); q = a.randrange(3)
    if q == 0: b.bola(X - l * 6, cy - 31, 6, 6, 0, b.nuevo(), PIEL2)
    elif q == 1: pelos(b, X - l * 6, cy - 31, 2, 2, 3.4, 6, 9)
    if a.random() < .6:
        for i in range(5): t = -1 + i * .5; b.bola(cx + t * rx * .62, cy - ry * math.sqrt(1 - (t * .62) ** 2) - 1, 4, 7, -6, b.nuevo(), PIEL2)
        b.rasgos.append("crestada")
    return cx, cy, rx, ry

def caracol(b):
    a = b.a; l = a.choice((-1, 1)); k = b.nuevo(); R = a.uniform(33, 39); cx, cy = 73 - l * 12, PISO - 8 - R; f = a.uniform(1.5, 2.4); casa = a.random() < .65
    b.tubo([(73 - l * 62, PISO - 3), (73 - l * 20, PISO - 6), (73 + l * 26, PISO - 7), (73 + l * 44, PISO - 24), (73 + l * 42, 74)], 5, 11, -12, k, PIEL2)
    b.bola(cx, cy, R, R, 0, b.nuevo(), PIEL, lambda u, v, h: -.5 if (math.hypot(u, v) * 3.1 - l * math.atan2(v, u) / math.tau) % 1 < .2 else .02 if (math.atan2(v, u) * 9 + math.hypot(u, v) * f) % 1 > .5 else -.08)
    X, Y = 73 + l * 40, 66; b.bola(X, Y, 19, 17, 20, b.nuevo(), PIEL2 if a.random() < .5 else PIEL)
    if a.random() < .6: [cosa(b, X + e * 7, Y - 12, e * .4, -.9, a.uniform(14, 24), "ojo", 10) for e in (-1, 1)]; boca(b, round(X), round(Y + 1), 12, a.choice(("muelas", "lengua", "bigote", "colmillos")), .15)
    else: [cosa(b, X + e * 7, Y - 12, e * .5, -.9, 16, q, 10) for q in [a.choice(PUNTAS)] for e in (-1, 1)]; cara(b, X, Y, 17)
    if casa:  # vive en serio adentro
        b.rasgos.append("inquilina"); x, y = round(cx), round(cy)
        def amueblar():
            b.p(x - 7, y + R - 21, TINTA, 15, 21); b.p(x - 5, y + R - 19, ACENTO, 11, 19); b.p(x + 3, y + R - 10, BRILLO, 2, 2)
            for X_, Y_ in ((-19, -8), (8, -14)): b.p(x + X_, y + Y_, TINTA, 13, 13); b.p(x + X_ + 2, y + Y_ + 2, BRILLO, 9, 9); b.p(x + X_ + 6, y + Y_ + 2, TINTA, 1, 9); b.p(x + X_ + 2, y + Y_ + 6, TINTA, 9, 1)
        b.despues.append(amueblar); c = cx - l * 14; b.tubo([(c, cy - R * .7), (c, cy - R - 11)], 5, 5, -6, None, PIEL2); b.despues.append(lambda: (b.p(c - 7, cy - R - 16, TINTA, 15, 4), b.p(c - 5, cy - R - 15, PIEL2, 11, 2)))
    else: verrugas(b, cx, cy, R, R, 0, k)
    return cx, cy, R, R

def rueda(b):
    a = b.a; n = a.randrange(5, 10); cx, cy = 73, 72; R = a.uniform(24, 30); k = b.nuevo(); g = a.uniform(0, 1); w = a.choice((-1, 1)) * a.uniform(.15, .5); fin = a.choice(("mano", "ojo", "nudo", "bota"))
    for i in range(n):
        t = (i + g) / n * math.tau; L = 57 - i % 2 * 9; X, Y = cx + L * math.cos(t + w), min(PISO, cy + L * math.sin(t + w))
        b.tubo([(cx + R * .7 * math.cos(t), cy + R * .7 * math.sin(t)), (cx + (R + 12) * math.cos(t), cy + (R + 12) * math.sin(t)), (X, Y)], 9, 4, -10 - i % 2 * 8, None, PIEL2 if i % 2 else PIEL, lambda u, v, h: -.3 if v % 1.5 < .5 else 0)
        if fin == "mano": [b.tubo([(X, Y), (X + 9 * math.cos(t + w + q), Y + 9 * math.sin(t + w + q))], 2.4, 1.8, 0, None) for q in (-.7, 0, .7)]
        elif fin == "ojo": b.bola(X, Y, 7, 7, 0, b.nuevo()); ojo(b, X, Y, 5.5, (math.cos(t) * .7, math.sin(t) * .7), 0)
        elif fin == "nudo": b.bola(X, Y, 6, 6, 0, b.nuevo(), PIEL2)
        else: m = b.nuevo(); b.bola(X, Y, 5, 5, 0, m, PIEL2); b.bola(X + 5 * math.cos(t + 1.4), Y + 5 * math.sin(t + 1.4), 5, 4, 1, m, PIEL2)
    b.patas += n; b.rasgos.append("rotatoria"); b.bola(cx, cy, R, R, 0, k, PIEL, pelaje(a))
    if a.random() < .5: pelos(b, cx, cy, R, R, 0, math.tau, 5)
    cara(b, cx, cy, R * .98)
    return cx, cy, R, R

def pajaro(b):
    a = b.a; l = a.choice((-1, 1)); rx, ry = a.uniform(27, 33), a.uniform(33, 40); cx, cy = 73, PISO - 28 - ry; k = b.nuevo(); pie = a.choice(("garra", "bota", "taco", "pie", "rueda")); d = pelaje(a)
    for s in (-1, 1): pata(b, cx + s * 10, cy + ry * .8, cx + s * 13, PISO, 2.6, -12, pie, s)
    b.bola(cx, cy, rx, ry, 0, k, PIEL, d); b.bola(cx, cy + ry * .3, rx * .66, ry * .55, 19, b.nuevo(), BRILLO, lambda u, v, h: -.45 if (v * 5 + abs(math.sin(u * 8)) * .7) % 1 < .3 else 0)
    q = a.randrange(3); [ala(b, cx + s * rx * .8, cy + 2, s, q, -8 if q else 5) for s in (-1, 1)]
    for i in range(n := a.randrange(3, 7)): t = (i - (n - 1) / 2) * .32; b.tubo([(cx + t * 8, cy - ry + 4), (cx + t * 22, cy - ry - 9), (cx + t * 46, max(8, cy - ry - 17 - (i % 2) * 5))], 2, 3.4, -9, None, PIEL2 if i % 2 else PIEL)
    ey = cy - ry * .45; mira = (a.uniform(-.6, .6), .3); r = a.uniform(7, 11); tipo = a.randrange(4)
    if a.random() < .75: [ojo(b, cx + s * (r + 1.5), ey, r + (s * 1.6 if a.random() < .5 else 0), mira, tipo, a.choice((0, .3))) for s in (-1, 1)]
    else: ojo(b, cx, ey - 1, r + 4, mira, tipo, .2); b.rasgos.append("cíclopa")
    y = ey + r + 4; L = a.uniform(8, 25); m = b.nuevo()
    b.tubo([(cx, y), (cx + l * L * .6, y + 3), (cx + l * L, y + 10)], 7, 1.6, 38, m, PIEL2, lambda u, v, h: -.3 if u > .2 else .1)
    if a.random() < .5: b.despues.append(lambda: [b.p(cx + l * (4 + i * 4), y + 7 + i * .8, BRILLO, 2, 4) for i in range(max(1, int(L / 5)))]); b.dientes += int(L / 5); b.rasgos.append("dentudus")
    b.rasgos.append("picuda" if L > 16 else "ñata")
    return cx, cy, rx, ry

def mano(b):
    a = b.a; cx, cy = 73, 88; k = b.nuevo(); n = a.choice((4, 5, 5, 6)); pie = a.choice(("bota", "pie", "taco", "garra")); u = a.choice(("ojo", "ojo", "uña"))
    for s in (-1, 1): pata(b, cx + s * 12, cy + 22, cx + s * 15, PISO, 4.6, -16, pie, s)
    b.bola(cx, cy, 31, 28, 0, k, PIEL, None)
    for i in range(n):
        t = (i - (n - 1) / 2) / (n - 1) * 2; L = 56 - 15 * t * t - (13 if i == 0 else 0) + a.uniform(-3, 3); q = t * .62; X, Y = cx + t * 26 + math.sin(q) * L * .7, cy - 12 - math.cos(q) * L
        b.tubo([(cx + t * 22, cy - 8), (cx + t * 26 + math.sin(q) * L * .3, cy - 12 - L * .5), (X, Y)], 7.4, 6.4, 3 - abs(t) * 6, k if 0 else None, PIEL, lambda u, v, h: -.4 if v % 3 < .35 else 0)
        if u == "ojo": ojo(b, X, Y - 1, 5, (a.uniform(-.7, .7), a.uniform(-.6, .6)), a.randrange(4))
        else: b.despues.append(lambda X=X, Y=Y: (b.disco(X, Y - 1, 4.4, TINTA), b.disco(X, Y - 1, 3.4, PIEL2)))
    b.rasgos.append("manual"); 
    if a.random() < .5: pelos(b, cx, cy, 31, 28, -.4, 1.1, 5); pelos(b, cx, cy, 31, 28, 2.04, 3.5, 5)
    if u == "ojo": boca(b, cx, cy + 4, 19, a.choice(("muelas", "colmillos", "lengua", "bigote")), .25)
    else: cara(b, cx, cy + 2, 25)
    return cx, cy, 31, 28

def pila(b):
    a = b.a; n = a.choice((3, 3, 4)); pie = a.choice(PIES); alto = [0, 0, 0, 34, 27][n]; d = pelaje(a); r0 = 0
    for s in (-1, 1): pata(b, 73 + s * 14, PISO - 16, 73 + s * 18, PISO, 5, -16, pie, s)
    for i in range(n):
        x, y = 73 + (a.uniform(-7, 7) if i else 0), PISO - 26 - i * alto; R = alto * .66 - i * 1.2; q = 1.55 - i * .18; b.bola(x, y, R * q, R, i * 14, b.nuevo(), PIEL if i % 2 == 0 else PIEL2, d if i % 2 == 0 else None)
        if i and a.random() < .8: [b.tubo([(x + s * R * q * .85, y), (x + s * (R * q + 12), y + 4), (x + s * (R * q + 13), y - 9)], 3.4, 2.6, i * 14 - 6, None, PIEL) for s in (-1, 1)]
        cara(b, x, y, R * .95, a.choice((1, 2, 2, 3)), 1.3); r0 = R
    q = a.choice(PUNTAS); [cosa(b, x + s * 8, y - r0 * .7, s * .55, -.85, 13, q, 30) for s in (-1, 1)]; b.rasgos.append("apilada")
    return 73, PISO - 26 - alto, alto, alto

PLANES = [(saco, "Panz Bols Gord Morr"), (cuelludo, "Cog Pescuez Jiraf Camell"), (medusa, "Paragu Lampar Campan Flec"), (gusano, "Oruj Lomb Cient Trenz"), (mano, "Ded Manop Palm Guant"),
          (zancudo, "Zanc Pint Canill Tripod"), (caracol, "Bab Carac Alquil Espir"), (pajaro, "Plum Cacar Gorj Picot"), (rueda, "Rul Estrell Molin Vuelt"), (pila, "Monton Torr Pis Empar")]
LUGARES = ["el cajón de los cables", "atrás de la heladera", "los bolsillos de campera", "abajo del sillón", "las filas de los bancos", "la bolsa de las bolsas", "el fondo del mate cocido", "los ascensores lentos", "la pestaña que no cerraste",
           "las medias sin par", "el techo del colectivo", "los tuppers sin tapa", "el eco de los patios", "las macetas vacías", "el control remoto"]
COMIDAS = ["pelusa y tornillos", "contraseñas viejas", "la punta del pan", "boletos usados", "pilas gastadas", "siestas ajenas", "botones sueltos", "migas de factura", "lunes enteros", "tapitas de birome", "sombras tibias", "recibos de luz", "yerba lavada"]
MODOS = ["Saluda tarde y mal.", "Se asusta de los globos.", "Finge que es un mueble.", "Ronca en do menor.", "Pide turno para llorar.", "Camina solo si no lo miran.", "Colecciona tapas de olla.", "Aplaude cuando llueve.", "Contesta con otra pregunta.",
         "Duerme parado y de perfil.", "Junta servilletas de bares.", "Se ríe antes del chiste.", "Hace la cama ajena."]

class Ficha:
    """El bicho de una fecha y todo lo que se dice de él. Se arma una vez por día."""
    def __init__(s, f):
        s.f = f; s.num = f.toordinal(); a = random.Random(s.num * 104729); s.dia = f.timetuple().tm_yday; s.vistas = {}; s.a = a
        plan, raices = PLANES[(s.num * 3 + s.num // 10) % len(PLANES)]; s.b = b = Bicho(a); s.cx, s.cy, s.rx, s.ry = plan(b)
        s.color = (s.num * 5 + s.num // 8) % len(DIAS); s.cielo = a.randrange(5)
        s.genero = a.choice(raices.split()) + a.choice(("ur", "ol", "ib", "end", "ar", "ot", "uf", "il", "om", "and", "esc", "irr", "unt", "elm", "astr", "ov", "ig", "umb", "ank", "ez", "ulg", "orr", "ip", "aj")) + a.choice(("ia", "ops", "ella", "odon", "ax", "ina", "ucha", "onia", "uz", "erio", "ito", "azo", "ensis"))
        s.especie = a.choice([r for r in b.rasgos if r != "cíclopa" or len(b.ojos) == 1] or ["vulgaris"]); s.alto = 4 + s.dia * 7919 % 2900 / 10
        s.lugar, s.comida, s.modo = LUGARES[s.num * 4 % len(LUGARES)], COMIDAS[s.num * 5 % len(COMIDAS)], MODOS[s.num * 6 % len(MODOS)]
        s.mascara = [bytes(1 if v else 0 for v in r) for r in b.id]; b.contorno(); [g() for g in b.despues]; [g() for g in b.bocas]; s.base = [bytes(r) for r in b.c]
        # lo que solo se ve con luz ultravioleta: un dibujo en el cuerpo y ojos que de día no están
        s.uv = a.randrange(4); s.ocultos = []
        for i_ in range(600):
            x, y, r = a.uniform(12, W - 12), a.uniform(12, PISO - 12), a.choice((3, 4, 5)) if i_ < 350 else 3; f = 1.7 if i_ < 350 else 1.1
            if len(s.ocultos) < 2 + s.num % 4 and all(b.id[min(H - 1, int(y + j * r * f))][min(W - 1, int(x + i * r * f))] not in (0, 255) for i in (-1, 0, 1) for j in (-1, 0, 1)) and all(math.dist((x, y), o[:2]) > r + o[2] + 4 for o in (*b.ojos, *s.ocultos)) and not any(abs(x - X) < w + r and -r - 5 < y - Y < r + 11 for X, Y, w in b.zonas): s.ocultos.append((x, y, r, (a.uniform(-.8, .8), a.uniform(-.8, .8)), 0, 0))

    def cuerpo(s, cerrado, noche, sopla):
        b = s.b; b.c = [bytearray(r) for r in s.base]
        if noche:
            for y in range(H):
                for x in range(W):
                    if b.c[y][x] in (PIEL, PIEL2, BRILLO) and b.id[y][x] != 255:
                        u, v = (x - s.cx) / s.rx, (y - s.cy) / s.ry; d = math.hypot(u, v)
                        t = [d * 5 % 1 < .22, (math.atan2(v, u) * 12 / math.tau + d * 2) % 1 < .2, (x + (y // 3 % 2) * 4) % 8 < 2 and y % 6 < 2, (y + abs((x % 14) - 7)) % 10 < 2][s.uv]
                        if t: b.c[y][x] = OCULTO
            for o in s.ocultos: abrir(b, o, cerrado, True)
        for o in b.ojos: abrir(b, o, cerrado, noche)
        r = b.c
        if sopla: q = int(min(PISO - 20, s.cy + 4)); r = [*r[1:q], r[q], *r[q:]]  # respira: de la cintura para arriba sube un punto
        return r

    def imagen(s, cerrado, noche, sopla):
        clave_ = cerrado, noche, sopla
        if clave_ not in s.vistas:
            if len(s.vistas) > 7: s.vistas.clear()
            s.vistas[clave_] = s.armar(*clave_)
        return s.vistas[clave_]

    def armar(s, cerrado, noche, sopla):
        c = NOCHES[s.num % 3] if noche else (*DIAS[s.color], "#FFFFFF")
        l = Lienzo(440, 440, [c[4], c[5], c[6], c[7], c[8], c[9], c[10], c[11], c[12]]); T = BRILLO if noche else TINTA; claro = PAPEL if not noche else BRILLO
        # la faja con el número y la fecha, y el nombre
        l.rect(0, 0, 440, 66, T); l.rect(2, 2, 436, 24, ACENTO); l.rect(2, 28, 436, 36, PAPEL)
        l.texto(10, 8, f"N.º {s.num // 1000}.{s.num % 1000:03d}", claro, "6x13B"); q = f"{s.f.day} {MESES[s.f.month - 1]} {s.f.year}"; l.texto(430 - ancho(q), 8, q, claro, "6x13B")
        q = "LUZ ULTRAVIOLETA" if noche else "ÚNICO EJEMPLAR"; l.texto(220 - ancho(q) // 2, 8, q, OCULTO if noche else claro)
        q = f"{s.genero} {s.especie}"; l.texto(220 - ancho(q, "6x13B", 2) // 2, 33, q, OCULTO if noche else T, "6x13B", 2)
        # la escena
        l.rect(0, 70, 300, 300, T); esc = Lienzo(W, H, []); piso = PISO - 14
        for y in range(H):
            f, b = esc.f[y], BAYER[y & 7]
            for x in range(W):
                if y > piso: t = .75 - .55 * (y - piso) / (H - piso) if (y - piso) ** .7 * 2 % 3 > 1 else .85
                elif s.cielo == 0: t = .55 + .75 * y / piso - .5
                elif s.cielo == 1: t = 1 if math.hypot(x - 73, y - 62) > 58 else .62 - .3 * y / piso
                elif s.cielo == 2: t = .72 if (math.atan2(y - piso, x - 73) * 9 / math.pi) % 1 > .5 else 1
                elif s.cielo == 3: t = .66 if y > piso - 26 - 16 * math.sin(x * .05 + s.num) - 5 * math.sin(x * .13) else 1
                else: t = .7 if (x // 12 + y // 12) % 2 else 1
                f[x] = (ESCENA if t > b[x & 7] else GRIS if not noche else ACENTO)
            if y == piso: f[:] = bytes([TINTA]) * W
        for i in range(-46, 47):  # la sombra en el piso
            for j in range(-6, 7):
                if (i / 46) ** 2 + (j / 6) ** 2 < 1 and i + j & 1: esc.punto(73 + i, PISO + 2 + j, TINTA)
        r = s.cuerpo(cerrado, noche, sopla)
        for y in range(H):
            for x in range(W):
                if r[y][x]:
                    for i, j in ((-2, 0), (2, 0), (0, -2), (0, 2), (-1, -1), (1, 1), (-1, 1), (1, -1)):  # un borde limpio que lo separa del fondo
                        if 0 <= x + i < W and 0 <= y + j < H and not r[y + j][x + i] and y + j < PISO + 2: esc.f[y + j][x + i] = ESCENA
        for y in range(H):
            f = bytes(q or p for p, q in zip(esc.f[y], r[y])); f = b"".join(bytes([v, v]) for v in f)
            l.f[74 + y * 2][4:4 + 2 * W] = f; l.f[75 + y * 2][4:4 + 2 * W] = f
        def panel(x, y, w, h, t):
            l.rect(x, y, w, h, T); l.rect(x + 2, y + 2, w - 4, h - 4, PAPEL); l.rect(x + 2, y + 2, w - 4, 15, ACENTO); l.texto(x + 7, y + 3, t, claro)
        # al lado de qué
        panel(306, 70, 134, 126, "Tamaño"); obj, m = next(((o, m) for o, m in (("mate", 11), ("silla", 90), ("puerta", 200)) if s.alto < m * 3), ("puerta", 200))
        E = 74 / max(m, s.alto); base = 176; k = max(2, s.alto * E); xs = [x for f in s.mascara for x, v in enumerate(f) if v]; ys = [y for y, f in enumerate(s.mascara) if any(f)]
        x0, y0, aw, ah = min(xs), ys[0], max(xs) - min(xs) + 1, ys[-1] - ys[0] + 1; k = min(k, 72 * ah / aw)
        E = k / s.alto; an = max(2, round(aw * k / ah)); k = round(k)
        for j in range(k):
            for i in range(an):
                if s.mascara[y0 + j * ah // k][x0 + i * aw // an]: l.punto(350 - an // 2 + i, base - k + j, OCULTO if noche else T)
        objeto(l, obj, 410, base, max(3, m * E), T); l.rect(312, base, 122, 1, T); q = f"{s.alto:.1f} cm".replace(".", ","); l.texto(350 - ancho(q) // 2, base + 3, q, T); l.texto(410 - ancho(obj) // 2, base + 3, obj, T)
        panel(306, 202, 134, 84, "Se le cuentan"); b = s.b
        for i, (n, v) in enumerate((("ojos", len(b.ojos)), ("patas", b.patas), ("dientes", b.dientes), ("ocultos", len(s.ocultos) if noche else "?"))):
            y = 220 + i * 16; l.texto(313, y, n, T); q = str(v); l.texto(432 - ancho(q, "6x13B"), y, q, OCULTO if noche and i == 3 else T, "6x13B")
            for x in range(313 + ancho(n) + 4, 428 - ancho(q, "6x13B"), 4): l.rect(x, y + 9, 1, 1, T)
        panel(306, 292, 134, 78, "Carácter")
        for i, (n, v) in enumerate((("hambre", s.f.day / 31), ("pudor", s.f.month / 12), ("ruido", s.dia / 366))):
            y = 311 + i * 18; l.texto(313, y, n, T); l.marco(356, y + 1, 78, 11, T)
            for j in range(round(v * 18)): l.rect(359 + j * 4, y + 4, 3, 5, OCULTO if noche else T)
        # lo que se sabe
        l.rect(0, 376, 440, 64, T); l.rect(2, 378, 436, 60, PAPEL)
        for i, (n, v) in enumerate((("Vive en", s.lugar), ("Come", s.comida), ("Modales", s.modo))): l.texto(10, 383 + i * 17, n, T, "6x13B"); l.texto(66, 383 + i * 17, v, T)
        n = (s.f.replace(month=12, day=31) - s.f).days; l.rect(300, 378, 2, 60, T); l.texto(310, 383, "Vuelve", T, "6x13B"); l.texto(358, 383, "nunca", T); l.texto(310, 400, "Quedan", T, "6x13B"); l.texto(358, 400, f"{n} en {s.f.year}", T); l.texto(310, 417, "Se va", T, "6x13B"); l.texto(358, 417, "a las 0:00", T)
        return l.png()

def objeto(l, q, x, b, h, c):
    if q == "mate":
        w = h * .3; l.disco(x, b - h * .36, h * .36, c); l.rect(x - w, b - h * .74, 2 * w, h * .1 + 1, c); l.linea(x + 2, b - h * .7, x + h * .3, b - h, c, max(1, h // 24))
    elif q == "silla": g = max(1, h // 16); w = h * .4; l.rect(x - w / 2, b - h, g, h, c); l.rect(x + w / 2 - g, b - h * .48, g, h * .48, c); l.rect(x - w / 2, b - h * .5, w, g * 1.6, c); l.rect(x - w / 2 - g, b - h, g * 2.2, h * .3, c)
    else: w = h * .42; l.marco(x - w / 2, b - h, w, h, c, 2); l.marco(x - w / 2 + 5, b - h + 6, w - 10, h * .36, c); l.marco(x - w / 2 + 5, b - h * .48, w - 10, h * .4, c); l.disco(x + w / 2 - 5, b - h * .46, 1.6, c)

def colgar(s, tema, c, noche):
    """De la barra cuelga algo suyo: huevos, patas o pelos."""
    a = random.Random(s.num); g = Lienzo(3840, 36, [barra(tema[3]), c[4], c[5], c[6], c[7], tema[1]]); x, q = 276, s.num % 3; B, TI, PI, BR, P2, LU = range(1, 7)
    while x < 3800:
        if q == 0:  # huevos con lunares
            r = a.choice((4, 5, 6, 7)); L = a.randrange(3, 24 - 2 * r - 2); cy = L + r + 1; g.rect(x + r, 0, 2, L + 2, B)
            for j in range(-r - 2, r + 2):
                t = (j + .5) / (r + 1.6); m = r * math.sqrt(max(0, 1 - t * t)) * (1 + .14 * t)
                if m > 0: g.rect(x + r + 1 - m - 1, cy + j, 2 * m + 2, 1, TI); g.rect(x + r + 1 - m, cy + j, 2 * m, 1, BR if j > -r - 1 and j < r else TI)
            for _ in range(r): i, j = a.randrange(-r + 3, r - 2), a.randrange(-r + 3, r - 1); g.rect(x + r + i, cy + j, 2, 2, PI)
            x += 2 * r + a.randrange(12, 34)
        elif q == 1:  # patas con botas
            L = a.randrange(5, 15); d = a.choice((-1, 1)); x += 8; w = 4; g.rect(x, 0, w, L, B)
            g.rect(x - 1, L - 4, w + 2, 9, TI); g.rect(x, L - 3, w, 7, P2); g.rect(x - (7 if d < 0 else 1), L + 3, w + 8, 6, TI); g.rect(x - (6 if d < 0 else 0), L + 4, w + 6, 3, P2); x += a.randrange(16, 34)
        else:  # pelos de a mechones
            n = a.randrange(3, 8)
            for i in range(n):
                L = a.randrange(7, 24)
                for j in range(L): g.rect(x + i * 2 + round(2 * math.sin(j * .16 + i)), j, 2 if j < L * .6 else 1, 1, B)
            g.rect(x - 1, 0, n * 2 + 3, 2, B)
            if a.random() < .4: g.disco(x + n, 9, 4, TI); g.disco(x + n, 9, 3, BR); g.rect(x + n, 9, 2, 2, TI)
            x += n * 2 + a.randrange(12, 26)
    return g.png()

_f, _gota = None, {}
def cuadro(e):
    global _f
    f = e.ahora.date(); noche = e.hora >= 20 or e.hora < 6
    if _f is None or _f.f != f: _f = Ficha(f); _gota.clear()
    c = NOCHES[_f.num % 3] if noche else DIAS[_f.color]; tema = c[:4]; s = int(e.hora * 3600)
    if noche not in _gota: _gota[noche] = colgar(_f, tema, c, noche)
    n = f"{_f.genero} {_f.especie}"; q = f"Hoy: {n}. No vuelve."
    return {"tema": tema, "goteo": _gota[noche], "dibujo": _f.imagen(s % 11 == 5, noche, s % 8 >= 4),
            "ajustes": {"inicio.frase": q if len(q) <= 30 else f"Hoy: {n}" if len(n) < 26 else n, "rojo.uso": tema[3]}}
