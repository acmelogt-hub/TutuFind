"""Reloj: de la barra cuelgan los minutos, uno por gota, y a la hora en punto caen todos."""
from viva import *
CADA = 1
AJUSTES = {"titulos.fuente": "Inter", "pestanas.lugar": "Arriba", "barra.forma": "Línea abajo", "pagina.ancho_columna": "720"}
CAMBIA = ("inicio.frase",)
TURNOS = [("#F2EBDD", "#16130F", "#5E574C", "#C8321E"), ("#F4C430", "#191307", "#5A4A12", "#1F3FA8"), ("#1C2B5A", "#F4EEDC", "#B3BAD0", "#F4C430"), ("#141414", "#F2EBDD", "#A39C8E", "#E8492F")]

def cuadro(e):
    a, h = e.ahora, e.ahora.hour
    tema = fo, ti, gr, ac = TURNOS[0 if 6 <= h < 12 else 1 if h < 18 and h >= 12 else 2 if h >= 18 else 3]
    b, s = barra(ac), a.second
    # un minuto cada 30 px desde la derecha de la pestaña, y se repite; el que corre se estira con los segundos
    g = []
    for i in range(60):
        x = 270 + i * 15
        if i < a.minute: r, L = (5, 26) if i % 5 == 4 else (3, 13); g.append(f'<path d="M{x - 1} 0h2v{L}h-2z" fill="{b}"/><circle cx="{x}" cy="{L}" r="{r}" fill="{b}"/>')
        elif i == a.minute: L = 2 + s * .5; g.append(f'<path d="M{x - 2} 0h4v{L}h-4z" fill="{ti}"/><circle cx="{x}" cy="{L}" r="4" fill="{ti}"/>')
    # la cara: hora = arco grueso, minuto = cuña, segundo = punto
    def en(r, t): v = t * math.tau - math.pi / 2; return 480 + r * math.cos(v), 480 + r * math.sin(v)
    def arco(r, t, ancho, c):
        t = min(max(t, .002), .998); x, y = en(r, t)
        return f'<path d="M480 {480 - r}A{r} {r} 0 {int(t > .5)} 1 {x:.1f} {y:.1f}" fill="none" stroke="{c}" stroke-width="{ancho}"/>'
    H, M, S = (h % 12 + a.minute / 60) / 12, (a.minute + s / 60) / 60, s / 60
    d = [f'<circle cx="480" cy="480" r="452" fill="{mezcla(fo, ti, .07)}"/>', arco(372, H, 150, ac), arco(236, M, 86, ti)]
    for i in range(12): (x, y), (u, v) = en(430, i / 12), en(452, i / 12); d.append(f'<path d="M{x:.1f} {y:.1f}L{u:.1f} {v:.1f}" stroke="{ti}" stroke-width="{16 if i % 3 == 0 else 5}"/>')
    x, y = en(236, M); d.append(f'<rect x="{x - 62:.1f}" y="{y - 62:.1f}" width="124" height="124" fill="{fo}" stroke="{ti}" stroke-width="12" transform="rotate({M * 360:.1f} {x:.1f} {y:.1f})"/>')
    x, y = en(110, S); d.append(f'<circle cx="480" cy="480" r="110" fill="none" stroke="{gr}" stroke-width="4"/><circle cx="{x:.1f}" cy="{y:.1f}" r="34" fill="{ac}"/><circle cx="480" cy="480" r="26" fill="{ti}"/>')
    x, y = en(372, H); d.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="75" fill="{b}"/><circle cx="{x:.1f}" cy="{y:.1f}" r="24" fill="{fo}"/>')
    f = 60 - a.minute
    return {"tema": tema, "goteo": goteo("".join(g) or f'<path d="M270 0h2v2h-2z" fill="{b}"/>'), "dibujo": dibujo("".join(d)),
            "ajustes": {"inicio.frase": f"{h}:{a.minute:02d}. {'Falta' if f == 1 else 'Faltan'} {f} para las {(h + 1) % 24}"}}
