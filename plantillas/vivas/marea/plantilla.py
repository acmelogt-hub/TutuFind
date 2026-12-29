"""Marea: la luna de hoy sobre un mar que sube y baja dos veces por día, y todas las páginas escritas con agua. La marea es simulada: no sirve para navegar."""
from viva import *
from pixel import Lienzo
CADA = 1
AJUSTES = {"estilo.ascii": "Sí", "ascii.donde": "En todo", "ascii.tamano": "Normal", "ascii.color": "De la página", "pagina.imagenes": "En caracteres", "titulos.fuente": "AQUI/letra.ttf",
           "pestanas.lugar": "Al costado", "lateral.lado": "Derecha", "lateral.forma": "Solo íconos", "barra.forma": "Línea abajo", "pagina.ancho_columna": "600", "rojo.uso": "Sin rojo"}
CAMBIA = ("inicio.frase", "ascii.caracteres")
# once signos: diez del más vacío al más lleno, y el último para las rayas paradas. El tercero hace las rayas acostadas.
CALMO, PICADO = ".·~≈∞∫§%▒▓)", "'ˇ^√∂∆§&▒▓}"
NOCHE, DIA = ("#071521", "#F1E4C0", "#8FA9AC", "#5FC3C0"), ("#0B2B3A", "#F6EACB", "#A5BFC0", "#7AD6CF")

# ---- el agua: dos pleamares por día lunar, con más amplitud en luna nueva y llena
def marea(hora, luna):
    f = 4 * math.pi * (hora / 24 - .5 - luna); a = .62 + .38 * math.cos(4 * math.pi * luna)
    return a * math.cos(f), -a * math.sin(f)  # altura y corriente, de -1 a 1
def vuelta(hora, luna):
    """Horas que faltan para que cambie de sentido."""
    v = (-(hora / 24 - .5 - luna) * 4 % 1) * 12.4206 / 2; return v if v > .02 else 12.4206 / 2

# ---- el dibujo: cada celda de 8×14 se llena justo lo necesario para que TutuFind elija el signo que queremos
COLS, FILAS = 55, 30
LLENO = ((2, 2), (3, 4), (7, 2), (7, 4), (7, 5), (7, 7), (7, 8), (7, 10), (7, 11), (7, 13), (2, 13))  # ancho y alto de lo pintado
RAYA, PALO = 2, 10
def fondo_del_mar(c): return 20 + 7.6 * (1 / (1 + math.exp(-(c - 23) / 3.2))) + .7 * math.sin(c * .7) * (c > 20)

def cuadro(e):
    h, luna = e.hora, e.luna % 1
    alto, corriente = marea(h, luna)
    dia = max(0, min(1, 1.6 * math.sin((h - 6.5) / 12 * math.pi) if 6.5 < h < 18.5 else 0))
    tema = tuple(mezcla(a, b, round(dia, 1)) for a, b in zip(NOCHE, DIA))
    fo, ti, gr, ac = tema
    picado = abs(corriente) > .6
    P = [ti, mezcla(ti, fo, .3), mezcla(fo, ti, .3), "#5FC3C0", "#2F8C96", "#1F6478", "#E0A23C", "#A8763A", "#6B5136", "#E2573B"]
    LUZ, LUZ2, SOMBRA, AGUA, AGUA2, AGUA3, ORO, ARENA, BARRO, ROJO = range(1, 11)
    g = {}
    def pon(c, f, n, k):
        if 0 <= c < COLS and 0 <= f < FILAS: g[int(c), int(f)] = (n, k)
    t = e.n
    # la luna: en el sur la creciente se ve encendida del lado izquierdo
    cx, cy, R = 31, 9.6, 9.6
    borde = math.cos(math.tau * luna)
    manchas = ((.4, .02, .4), (.2, .36, .3), (.5, .4, .22), (-.16, .3, .24), (-.4, .16, .17), (-.66, .4, .1), (.1, -.16, .12))  # mares, como se los ve desde el sur
    for f in range(FILAS):
        for c in range(COLS):
            x, y = (c + .5 - cx) * 8 / 14 / R, (f + .5 - cy) / R
            r = math.hypot(x, y)
            if r > 1.01: continue
            m = math.sqrt(max(0, 1 - y * y)); lx = -x if luna < .5 else x  # lx: hacia el lado encendido
            q = (lx - borde * m) / .13
            if q > 0:
                n = 9 if q > 1.6 else 7 if q > .7 else 5
                for a, b, z in manchas:
                    d = math.hypot(x - a, y - b) / z
                    if d < 1: n = min(n, 4 if d < .72 else 6)
                if .84 < r and n > 7: n = 8
                pon(c, f, n, LUZ if n > 6 or r > .88 else LUZ2)
            else: pon(c, f, 3 if r > .9 else 0 if (c + f) % 2 else 1, SOMBRA)
    # estrellas: fijas toda la noche
    s = random.Random(7)
    for i in range(26):
        c, f = s.randrange(COLS), s.randrange(15)
        if (c, f) not in g and dia < .5: pon(c, f, i % 9 // 8 + (i % 4 == 0), LUZ2 if i % 4 else ORO)
    # el agua y el fondo
    nivel = 19 - alto * 4.6
    for c in range(COLS):
        ola = (.75 if picado else .32) * math.sin(c * (.9 if picado else .42) - t * .55) + .2 * math.sin(c * .23 + t * .3)
        cima, suelo = nivel + ola, fondo_del_mar(c)
        fin = 29.6 - .010 * (c - 27) ** 2 + .6 * math.sin(c * 1.7)  # el corte de abajo, comido en las puntas
        for f in range(FILAS):
            if f > fin: continue
            if f >= suelo: d = f - suelo; pon(c, f, 8 if d < 1 else 7 if d < 3 and (c * 3 + f) % 5 else 6 if d < 5 else 3, ARENA if d < 1.6 else BARRO)
            elif f >= cima:
                d = f - cima; brillo = math.sin(c * .5 + f * 1.9 - t * .5 * (1 if corriente >= 0 else -1)) + .6 * math.sin(c * .21 - f * .8 + t * .23)
                if d < 1: n, k = (3 if picado else RAYA), LUZ
                elif d < 2: n, k = 4, AGUA
                else: n, k = 3 + (brillo > .1) + (brillo > .8) + (brillo > 1.25), AGUA2 if brillo > -.1 else AGUA3
                ancho_reflejo = 3 + d * .75
                if d >= 1 and abs(c + .5 - cx + math.sin(f * 1.3 + t * .4) * 2) < ancho_reflejo and brillo > -.2:
                    if (e_luz := (1 - math.cos(math.tau * luna)) / 2) > .08: n, k = (6 if e_luz > .5 else 4), LUZ if d < 5 else LUZ2
                pon(c, f, n, k)
    # el bote: flota, o queda acostado en el barro cuando se va el agua
    bc = 10; piso = min(fondo_del_mar(c) for c in range(bc - 4, bc + 6)); flota = nivel < piso - .6
    by = math.floor((nivel if flota else piso) + (.32 * math.sin(bc * .42 - t * .55) if flota else 0)) - 1
    if flota:
        dibujo_ = ("     )     ", "    ~)~    ", "   ~~)~~   ", "  ~~~)~~~  ", "     )     ", "%%%%%%%%%%%", "###########", " ######### ")
    else:
        dibujo_ = ("        )~  ", "       )~~~ ", "      )~~~~~", "     )~~~   ", "%%  )       ", "#%%%%%      ", " #####%%%%  ", "   ########%")
    for j, fila in enumerate(dibujo_):
        for i, q in enumerate(fila):
            if q != " ": pon(bc - 5 + i, by - 5 + j, {")": PALO, "~": 8, "%": 9, "#": 9}[q], {")": LUZ2, "~": ORO, "%": LUZ, "#": ROJO}[q])
    # la regla: marca cuánta agua hay
    for f in range(11, 28):
        mojada = f > nivel
        pon(51, f, PALO, AGUA if mojada else LUZ)
        if (f - 11) % 2 == 0: pon(50, f, RAYA, AGUA if mojada else LUZ); (f - 11) % 4 == 0 and pon(49, f, RAYA, AGUA if mojada else LUZ)
    f = math.floor(nivel); [pon(52 + i, f, 9 if i < 2 else 5, ROJO) for i in range(3)]
    l = Lienzo(456, 440, P)
    for (c, f), (n, k) in g.items():
        w, a = LLENO[n]
        if n == 9 and (c + 1, f) in g and (c, f - 1) in g and (c, f + 1) in g: w, a = 8, 14  # macizo solo si no salpica a una celda vacía
        l.rect(7 + c * 8 + (7 - w) // 2, 8 + f * 14 + (14 - a) // 2, w, a, k)
    # la barra gotea olas
    b = barra(ac); go = []
    for x in range(0, 3840, 24):
        y = 7 + 5 * math.sin(x * .02 - t * .5) * (1.5 if picado else 1)
        go.append(f'<path d="M{x} 0h22v{y:.1f}q-5.5 {6 + y * .6:.1f} -11 0t-11 0z" fill="{b}"/>')
    luz_ = round((1 - math.cos(math.tau * luna)) * 50)
    fase = "Luna nueva" if luz_ < 2 else "Luna llena" if luz_ > 98 else f"{'Creciente' if luna < .5 else 'Menguante'} {luz_}%"
    v = (h + vuelta(h, luna)) % 24
    return {"tema": tema, "goteo": goteo("".join(go)), "dibujo": l.png(),
            "ajustes": {"inicio.frase": f"{fase}, {'sube' if corriente > 0 else 'baja'} hasta {int(v)}:{int(v * 60) % 60:02d}", "ascii.caracteres": PICADO if picado else CALMO}}
