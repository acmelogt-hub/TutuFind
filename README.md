# TutuFind

Un navegador web liviano para Linux, con estilo propio: tinta, goteo y, si querés, todo en caracteres.

![TutuFind en estilo ASCII, con el tema Noche](marca/capturas/noche.png)

Las páginas comunes las abre su propio núcleo, escrito en Rattle y demostrado: una página rota o hecha a propósito no puede colgarlo. Para los sitios pesados, como YouTube, usa WebKit, y se nota cuál de los dos está trabajando.

- Pestañas al costado o arriba, fijadas, y modo compacto que esconde las barras.
- Dos páginas a la vez en la misma ventana.
- Descargas que siempre preguntan antes.
- Buscar en la página, zoom por sitio, modo lectura y paleta de comandos.
- Ocho opciones de tema y los que quieras agregar.
- También en la terminal, con pestañas, fotos y mouse.
- Sin cuentas, sin telemetría y sin sugerencias en línea.

## Instalarlo

En Arch, CachyOS y derivadas:

```sh
sudo pacman -S --needed base-devel sdl2-compat sdl2_ttf sdl2_image curl
make
make instalar
```

Queda en `~/.local` y aparece en el menú de aplicaciones. No cambia tu navegador predeterminado. Para sacarlo, `make desinstalar`: tus ajustes y marcadores no se tocan.

Para YouTube y los demás sitios pesados, instalá esto antes de `make`:

```sh
sudo pacman -S --needed wpewebkit gst-plugins-base gst-plugins-good gst-plugins-bad gst-libav
```

Sin WebKit, TutuFind anda igual y avisa cuando una página lo necesita. También se puede usar sin instalar, con `./bin/tutufind-ventana`, o armar un paquete con `make tarball` y `makepkg` en `paquete/arch/`.

Necesita una PC de 64 bits (x86-64).

## Teclas

| Tecla | Hace |
|---|---|
| Ctrl+K | Paleta: escribís qué querés hacer |
| Ctrl+L | Escribir una dirección |
| Ctrl+T, Ctrl+W, Ctrl+Mayús+T | Pestaña nueva, cerrar, reabrir |
| Ctrl+Tab, Ctrl+1 a 9 | Cambiar de pestaña |
| Ctrl+Mayús+P, Ctrl+M | Fijar, silenciar |
| Ctrl+Mayús+D, F6 | Dividir la vista, pasar al otro lado |
| Ctrl+Mayús+S | Modo compacto |
| Ctrl+F, F3 | Buscar en la página, la que sigue |
| Ctrl++, Ctrl+−, Ctrl+0 | Agrandar, achicar, tamaño normal |
| F9 | Modo lectura: la página con el diseño de TutuFind |
| Ctrl+E | Cambiar de motor: núcleo o WebKit |
| Alt+←, Alt+→, Ctrl+R, Esc | Atrás, adelante, recargar, frenar |
| Ctrl+D, Ctrl+B, Ctrl+H, Ctrl+J | Marcar, marcadores, historial, descargas |
| Ctrl+, F11, Ctrl+Q | Ajustes, pantalla completa, salir |

## En la terminal

```sh
tutufind-terminal es.wikipedia.org
```

Usa el mismo núcleo, los mismos marcadores, historial y ajustes, y también corre formularios y JavaScript. Las fotos se ven de verdad en kitty y Ghostty; en las demás terminales salen en medias celdas de color. Lo que necesita WebKit, como YouTube, no se ve ahí: la tecla `v` lo abre en la ventana.

| Tecla | Hace |
|---|---|
| a, / | Escribir una dirección, buscar en la página |
| Tab, Enter, o | Elegir un enlace, abrirlo, abrirlo en otra pestaña |
| espacio, b, g, G, c | Bajar, subir, comienzo, final, título de la página |
| ←, → | Atrás, adelante |
| t, w, u, 1 a 9 | Pestaña nueva, cerrar, reabrir, ir a una |
| d, M, H, D | Marcar, Marcadores, Historial, Descargas |
| e, i | Estilo del sitio o de TutuFind; fotos, caracteres o nada |
| ?, q | Todas las teclas, salir |

Para sacar solo el texto de una página está `tutufind ejemplo.com`.

## A tu manera

Casi todo está en Ajustes (Ctrl+,). Los mismos ajustes, y algunos más, viven en `~/.config/tutufind/tutufind.conf`; al guardarlo, la ventana abierta cambia.

![Ajustes con el tema Papel cálido](marca/capturas/ajustes.png)

**Teclas.** `tecla.` y el nombre de la orden. Si dos chocan, gana la que elegiste vos, y te avisa.

```
tecla.dividir = Ctrl+Alt+D
tecla.lectura = F8
tecla.silenciar = ninguna
```

Los nombres son: `nueva`, `cerrar`, `reabrir`, `siguiente`, `anterior`, `pestana1` a `pestana8`, `ultima`, `fijar`, `silenciar`, `direccion`, `recargar`, `atras`, `adelante`, `buscar`, `otra`, `otra_antes`, `agrandar`, `achicar`, `tamano`, `dividir`, `otro_lado`, `compacto`, `lectura`, `motor`, `motor_siempre`, `anuncios`, `marcar`, `historial`, `marcadores`, `descargas`, `ajustes`, `paleta`, `completa`, `lugar`, `ascii`, `tema1` a `tema7`, `importar`, `exportar`, `borrar_historial`, `borrar_sitios` y `salir`.

**Búsquedas cortas.** Vienen `w gato`, para Wikipedia, y `yt gato`, para YouTube. Se agregan así:

```
buscar.rae = https://dle.rae.es/
```

**Inicio.** Accesos a tus sitios, tu frase y tu ilustración:

```
inicio.accesos = Radio > ejemplo.com/radio, Diario > ejemplo.org
inicio.frase = ¿Qué leemos hoy?
inicio.ilustracion = /home/vos/dibujo.png
```

**Un tema propio.** Un archivo en `~/.config/tutufind/temas/`, por ejemplo `mar.tema`, y después `modo = mar`. Los demás colores salen de estos cuatro:

```
fondo = #0E1B24
tinta = #E8EEF0
gris = #8FA3AD
acento = #3FA7C4
```

Con `modo = Según la hora`, estas líneas eligen cuáles y cuándo: `tema.dia = Tinta`, `tema.noche = Noche`, `tema.horario = 7-20`.

**Plantillas.** Hay 45 listas para usar, y 14 cambian solas mientras navegás: [verlas](plantillas/).

**Marcadores de otro navegador.** Exportalos a un archivo HTML y, en Marcadores, usá «Traer de otro navegador» o soltá el archivo en la ventana.

## Tus datos

- El historial y los marcadores están en `~/.local/share/tutufind/`, en texto.
- Al cerrar se olvidan las sesiones iniciadas y las pestañas abiertas. Las dos cosas se pueden recordar, desde Ajustes, y ahí mismo se borran.
- Bloquea rastreadores comunes en las páginas de WebKit. La lista es corta: no promete frenar todos los anuncios, y los de YouTube no los frena.
- Lo que buscás va a DuckDuckGo, salvo que cambies `buscador`.

## Lo que no hace

No sube archivos, no hace videollamadas y no pasa videos con protección anticopia, como los de Netflix. El núcleo entiende una parte del CSS y del JavaScript: si una página se ve mal, Ctrl+E la abre con WebKit. Hyprland y las placas de video todavía necesitan más pruebas con esta versión.

El resto de los límites, la seguridad, lo demostrado y las pruebas están en [DETALLES.md](DETALLES.md).

## Licencia

GPL-3.0 o posterior, © 2026 Oliverio. Las letras y QuickJS-ng tienen las suyas, en `LICENCIAS.txt`.

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset=".github/firma-oscura.png">
    <img src=".github/firma-clara.png" width="240" alt="Firma del autor">
  </picture>
</p>
