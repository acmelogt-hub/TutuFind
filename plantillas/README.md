# Plantillas

Le cambian la cara a TutuFind sin tocar el programa. Las hay de dos clases:

- **[Vivas](#vivas):** un programa chico las redibuja mientras navegás, según la hora, la luna o lo que hace tu PC.
- **[De dibujo](#tranquilas):** cambian colores, letra, dibujo del inicio y lo que gotea de la barra.

## Poner una

1. Bajá el repo: botón verde **Code**, **Download ZIP**, y descomprimilo. O con git: `git clone https://github.com/acmelogt-hub/TutuFind`
2. Abrí una terminal en la carpeta `plantillas`.
3. Escribí el nombre de la que te guste:

```
sh poner.sh tablero
```

Si TutuFind está abierto, cambia solo. Para volver a lo que tenías antes:

```
sh poner.sh quitar
```

La plantilla cambia unos pocos ajustes y deja los demás como estaban.

## Vivas

Necesitan Python 3, que en Linux casi siempre ya está. Cada foto muestra dos momentos.

| | |
|---|---|
| ![tablero](vivas/tablero/vista.png) | ![tablero, en otro momento](vivas/tablero/otra.png) |
| **tablero**: la PC entera en ventanitas: programas, procesador, memoria, bajada y cañerías que crecen | Cambia con: todo |
| ![cabina](vivas/cabina/vista.png) | ![cabina, en otro momento](vivas/cabina/otra.png) |
| **cabina**: una perilla por núcleo, y un ojo que mira al más ocupado | Cambia con: procesador y red |
| ![insomnio](vivas/insomnio/vista.png) | ![insomnio, en otro momento](vivas/insomnio/otra.png) |
| **insomnio**: una almohada que no puede dormir; de madrugada se apaga el navegador | Cambia con: hora |
| ![bestiario](vivas/bestiario/vista.png) | ![bestiario, en otro momento](vivas/bestiario/otra.png) |
| **bestiario**: un bicho por día, con su ficha; de noche, luz ultravioleta | Cambia con: fecha |
| ![imprenta](vivas/imprenta/vista.png) | ![imprenta, en otro momento](vivas/imprenta/otra.png) |
| **imprenta**: todo sitio se lee como un diario, y el inicio es la tapa del día | Cambia con: fecha y hora |
| ![fusible](vivas/fusible/vista.png) | ![fusible, en otro momento](vivas/fusible/otra.png) |
| **fusible**: los títulos de las páginas se derriten cuando la PC trabaja | Cambia con: procesador |
| ![vela](vivas/vela/vista.png) | ![vela, en otro momento](vivas/vela/otra.png) |
| **vela**: se consume de 7 a 24, y la cera cuelga de la barra | Cambia con: hora |
| ![lluvia](vivas/lluvia/vista.png) | ![lluvia, en otro momento](vivas/lluvia/otra.png) |
| **lluvia**: llueve según lo que estás bajando | Cambia con: red |
| ![automata](vivas/automata/vista.png) | ![automata, en otro momento](vivas/automata/otra.png) |
| **automata**: un mundo de células avanza una generación por segundo | Cambia con: tiempo |
| ![pecera](vivas/pecera/vista.png) | ![pecera, en otro momento](vivas/pecera/otra.png) |
| **pecera**: el agua es la memoria usada; cada pez, un programa | Cambia con: memoria |
| ![marea](vivas/marea/vista.png) | ![marea, en otro momento](vivas/marea/otra.png) |
| **marea**: la luna de hoy, y las páginas escritas con signos de agua | Cambia con: luna y hora |
| ![estaciones](vivas/estaciones/vista.png) | ![estaciones, en otro momento](vivas/estaciones/otra.png) |
| **estaciones**: un árbol y un cielo que siguen el año en el sur | Cambia con: fecha y hora |
| ![jardin](vivas/jardin/vista.png) | ![jardin, en otro momento](vivas/jardin/otra.png) |
| **jardin**: una planta crece mientras navegás y avisa cuándo cortar | Cambia con: minutos de uso |
| ![reloj](vivas/reloj/vista.png) | ![reloj, en otro momento](vivas/reloj/otra.png) |
| **reloj**: de la barra cuelgan los minutos | Cambia con: hora |

**Para que ande siempre.** Al reiniciar la PC queda quieta en el último dibujo. Para que arranque sola, agregá el comando al inicio de tu escritorio. En Hyprland, con la ruta donde lo bajaste:

```
exec-once = python3 /ruta/a/TutuFind/plantillas/vivas/viva.py tablero
```

**Qué mira.** Solo datos de tu PC: hora, memoria, uso del procesador y de la red, y nombres de los programas abiertos. No usa internet. Lo único que escribe son la plantilla y sus ajustes, en `~/.config/tutufind/`.

**Antes de compartir una captura:** `tablero`, `insomnio` y `pecera` muestran los nombres de tus programas abiertos.

**Límites.** `marea` es una marea simulada: no sirve para navegar. `estaciones` calcula el sol para Buenos Aires. Con una pantalla a doble resolución, las de puntos se ven más blandas. Las fotos usan datos de prueba.

## Tranquilas

| | |
|---|---|
| ![cinta](cinta/vista.png)<br>**cinta**: letras que gotean y una espiral de tipografía | ![partitura](partitura/vista.png)<br>**partitura**: corcheas y un pentagrama que ondula |
| ![estraza](estraza/vista.png)<br>**estraza**: papel rasgado y una carta en birome | ![lunar](lunar/vista.png)<br>**lunar**: luna de píxeles en pantalla verde |
| ![arcilla](arcilla/vista.png)<br>**arcilla**: tablilla con cuñas inventadas | ![telar](telar/vista.png)<br>**telar**: tejido con flecos |
| ![subte](subte/vista.png)<br>**subte**: mapa de un subte que no existe | ![plano](plano/vista.png)<br>**plano**: edificio en azul de plano |
| ![grabado](grabado/vista.png)<br>**grabado**: sol de taco de madera | ![constelacion](constelacion/vista.png)<br>**constelacion**: carta de un cielo inventado |

## Delirantes

| | |
|---|---|
| ![abduccion](abduccion/vista.png)<br>**abduccion**: una oveja se lleva una vaca, un sillón y una heladera | ![caracol](caracol/vista.png)<br>**caracol**: una ciudad en el caparazón |
| ![circo](circo/vista.png)<br>**circo**: una carpa con el mar adentro | ![enchufe](enchufe/vista.png)<br>**enchufe**: enchufes con cara y un nudo de cables |
| ![engranajes](engranajes/vista.png)<br>**engranajes**: una máquina que no sirve para nada | ![escaleras](escaleras/vista.png)<br>**escaleras**: islas, puertas y peces en el aire |
| ![fideos](fideos/vista.png)<br>**fideos**: el plato cobró vida | ![gallinero](gallinero/vista.png)<br>**gallinero**: una gallina adentro de otra |
| ![hongos](hongos/vista.png)<br>**hongos**: un bosque que sale de una tetera | ![huevo](huevo/vista.png)<br>**huevo**: un huevo frito que es sistema solar |
| ![interferencia](interferencia/vista.png)<br>**interferencia**: un televisor que se derrite | ![lavarropas](lavarropas/vista.png)<br>**lavarropas**: una galaxia que centrifuga medias |
| ![mareo](mareo/vista.png)<br>**mareo**: remolinos y un velero perdido | ![mortadela](mortadela/vista.png)<br>**mortadela**: un planeta de fiambre |
| ![muelas](muelas/vista.png)<br>**muelas**: una boca que te mira | ![naipes](naipes/vista.png)<br>**naipes**: un castillo con palos inventados |
| ![ojos](ojos/vista.png)<br>**ojos**: una flor que te vigila | ![pinball](pinball/vista.png)<br>**pinball**: un flipper con planetas |
| ![pulpo](pulpo/vista.png)<br>**pulpo**: se tejió los tentáculos | ![robot](robot/vista.png)<br>**robot**: chatarra que riega su propia planta |
| ![volcan](volcan/vista.png)<br>**volcan**: erupción de paraguas y galeras | |

Todas las imágenes son capturas de TutuFind.

## Poner a mano una de dibujo

Es lo que hace `poner.sh`, con `fideos` de ejemplo:

1. Copiá `fideos.tema` a `~/.config/tutufind/temas/`.
2. Copiá `goteo.png` y `dibujo.png` a `~/.config/tutufind/plantillas/fideos/`.
3. Abrí `~/.config/tutufind/tutufind.conf`, borrá las líneas que empiecen con las mismas claves que `ajustes.conf` y pegá las de ese archivo.

## Hacer la tuya, de dibujo

Copiá una carpeta, cambiale el nombre (minúsculas, sin espacios ni tildes) y editá estos archivos:

- **NOMBRE.tema:** cuatro colores: `fondo`, `tinta`, `gris` y `acento`. La barra sale del acento, oscurecido si hace falta.
- **goteo.png:** 3840 × 36 píxeles, con fondo transparente. Cada pieza va separada de la otra por columnas vacías, hasta 256 piezas. Los colores se ven tal cual: para que parezca salir de la barra, usá el color de la barra arriba.
- **dibujo.png:** 960 × 960 con fondo transparente.
- **ajustes.conf:** cambiá el nombre viejo por el tuyo en las tres líneas donde aparece. La letra puede ser `Plex Mono`, `Instrument` o `Inter`.
- **vista.png:** una captura, para la galería.

Que se lea: la tinta tiene que contrastar bien con el fondo (7 a 1 o más), y el gris y el acento también (4,5 a 1 o más).

## Hacer la tuya, viva

Copiá `vivas/reloj`, que es la más corta, y cambiá `plantilla.py`. La función `cuadro(e)` recibe lo que pasa en la PC y devuelve cuatro cosas:

- **tema:** los cuatro colores, en orden: fondo, tinta, gris y acento.
- **goteo** y **dibujo:** un SVG, o un PNG hecho con `pixel.py`.
- **ajustes:** cualquier clave de `tutufind.conf`, como la frase del inicio o el lugar de las pestañas.

`CADA` dice cada cuántos segundos se redibuja. Todo lo que trae `e` está explicado en `vivas/viva.py`, en `Estado`.

## Licencias

GPL-3.0 o posterior, como TutuFind. Las letras de `vivas/` que vienen de Plex Mono, Inter e Instrument Serif siguen con la OFL, en `vivas/LICENCIA-LETRAS.txt`.
