"""Hornea en recursos/ lo que la ventana necesita y la maqueta no traía: las tiras de goteo y el logo con papel.

    python3 -I herramientas/texturas.py     # necesita pillow, numpy y cairosvg

Las gotas salen de la misma cuenta que `drips` en visual-r14/visual/fuente/maquetas_v3.py, en una tira de 3840 px.
Copia además las fuentes y las texturas de visual-r14/ que usa la ventana. Las negritas (Inter-SemiBold.otf y
IBMPlexMono-Bold.ttf) no están ahí: vienen de los paquetes fonts-inter y fonts-ibm-plex de Ubuntu.
"""

import random
import shutil
from pathlib import Path

import cairosvg
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
VISUAL, OUT = ROOT / "visual-r14/visual", ROOT / "recursos"
WIDTH, HEIGHT = 3840, 36
LOGO_HEIGHT, PAD = 440, 24
SEED = 3  # sin gotas largas sobre los botones de atrás, adelante y recargar


def drips(longer=1.0, most=99.0, wide=WIDTH, gap=(70, 230), seed=SEED):
    rnd = random.Random(seed)
    path, cx = f"M0 -1 L{wide} -1 L{wide} 0 ", wide - rnd.randint(20, 60)
    while cx > 20:
        n, length = rnd.uniform(7, 12), rnd.choice([rnd.uniform(8, 16)] * 3 + [rnd.uniform(20, 30)])
        b = rnd.uniform(3, 5) if length > 12 else rnd.uniform(2.6, 3.6)
        length = min(max(length * longer, b * 1.6), most)
        path += (f"L{cx + n:.1f} 0 C{cx + n * .35:.1f} 2 {cx + b:.1f} {length * .45:.1f} {cx + b:.1f} {length - b:.1f} "
                 f"A{b:.1f} {b:.1f} 0 1 1 {cx - b:.1f} {length - b:.1f} "
                 f"C{cx - b:.1f} {length * .45:.1f} {cx - n * .35:.1f} 2 {cx - n:.1f} 0 ")
        cx -= rnd.randint(*gap)
    return f'<path d="{path}L0 0 Z" fill="#fff"/>'


def strip(name, body, WIDTH=WIDTH):
    svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="{WIDTH}" height="{HEIGHT}">{body}</svg>'
    for scale in (1, 2):
        cairosvg.svg2png(bytestring=svg.encode(), write_to=str(OUT / f"{name}@{scale}x.png"), scale=scale)


def bullet():
    """La viñeta en gota, blanca para teñirla (`drop` en maquetas.py, a 0,8)."""
    path = "M12 6 C12 9 16 11 16 14 A4 4 0 1 1 8 14 C8 11 12 9 12 6 Z"
    svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24"><path d="{path}" fill="#fff"/></svg>'
    for scale in (1, 2):
        cairosvg.svg2png(bytestring=svg.encode(), write_to=str(OUT / f"gota@{scale}x.png"), scale=scale)


def grown(mask, radius):
    out = np.zeros_like(mask)
    for dy in range(-radius, radius + 1):
        for dx in range(-radius, radius + 1):
            if dx * dx + dy * dy <= radius * radius:
                out |= np.roll(mask, (dy, dx), (0, 1))
    return out


def paper():
    """El dibujo de Noche sobre su silueta clara (ilustracion.papel = sí)."""
    art = Image.open(VISUAL / "icono-alfa.png").convert("RGBA")
    k = LOGO_HEIGHT / art.height
    small = Image.new("L", ((art.width + 2 * PAD) // 4 + 40, (art.height + 2 * PAD) // 4 + 40))
    small.paste(art.getchannel("A").resize((art.width // 4, art.height // 4), Image.LANCZOS), (20 + PAD // 4, 20 + PAD // 4))
    joined = Image.fromarray(255 * grown(np.array(small) > 40, 17).astype(np.uint8)).copy()  # une los trazos sueltos
    ImageDraw.floodfill(joined, (0, 0), 128)
    shape = Image.fromarray(255 * (~grown(np.array(joined) == 128, 15)).astype(np.uint8))
    shape = shape.crop((20, 20, small.width - 20, small.height - 20)).filter(ImageFilter.GaussianBlur(1.5))
    shape = shape.resize((art.width + 2 * PAD, art.height + 2 * PAD), Image.BICUBIC)
    shape = shape.point(lambda v: max(0, min(255, (v - 128) * 4 + 128)))
    for scale in (1, 2):
        base = Image.open(VISUAL / f"v3/logo-noche@{scale}x.png").convert("RGBA")
        size = (round(shape.width * k * scale), round(shape.height * k * scale))
        sheet = Image.new("RGBA", base.size)
        sheet.paste((0xF4, 0xF1, 0xEA, 255), (0, 0), shape.resize(size, Image.LANCZOS))
        drawing = np.array(art.resize((round(art.width * k * scale), round(art.height * k * scale)), Image.LANCZOS))
        sheet.alpha_composite(Image.fromarray(drawing), (round(PAD * k * scale), round(PAD * k * scale)))
        drops = base.crop((0, round((art.height + PAD) * k * scale), base.width, base.height))
        sheet.alpha_composite(drops, (0, base.height - drops.height))
        sheet.save(OUT / f"logo-papel@{scale}x.png")


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    strip("goteo", drips())
    strip("goteo-corto", drips(longer=.4))
    strip("goteo-caja", drips(most=16))
    strip("goteo-mini", drips(wide=216, gap=(60, 100), seed=3), 216)  # las de las tarjetas de Ajustes, a la mitad
    strip("goteo-mini-corto", drips(longer=.4, wide=216, gap=(60, 100), seed=3), 216)
    bullet()
    paper()
    for font in ("Inter-Regular.otf", "IBMPlexMono-Regular.ttf", "IBMPlexMono-Medium.ttf", "InstrumentSerif-Regular.ttf"):
        shutil.copy(VISUAL / "fuente" / font, OUT)
    for name in ("iconos", "icono-40", "logo-tinta", "logo-noche", "logo-tinta-220", "logo-noche-220",
                 "logotipo-tinta", "logotipo-noche", "gota-cuadros-tinta", "gota-cuadros-noche"):
        for scale in (1, 2):
            shutil.copy(VISUAL / f"v3/{name}@{scale}x.png", OUT)
    alpha = np.array(Image.open(VISUAL / "icono-alfa.png").getchannel("A"))
    tip = int(np.nonzero(alpha.max(1) > 128)[0].max())
    print("dibujo", alpha.shape[::-1], "punta", int(np.nonzero(alpha[tip] > 128)[0].mean()), tip)
