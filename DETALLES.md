# TutuFind por dentro

Cómo está hecho, qué está demostrado y qué no. Para instalarlo y usarlo, ver `README.md`.

## El archivo de configuración

`~/.config/tutufind/tutufind.conf` se crea solo la primera vez, con cada ajuste y sus opciones explicadas. El archivo manda: al guardarlo, la ventana abierta cambia, y el panel de Ajustes escribe en ese mismo archivo. Una línea que no vale usa el valor por defecto y avisa cuál es.

```
modo = Noche
estilo.ascii = No
buscador = https://html.duckduckgo.com/html/?q=
pagina.imagenes = En caracteres
pagina.javascript = No
pagina.css = No
webkit = No
webkit.sitios = youtube.com, youtu.be, mail.google.com
```

Un archivo de una versión anterior no trae los ajustes nuevos: se agregan a mano, o los agrega el panel cuando los cambiás.

`pagina.css` vale `Sí` o `No`. Con `No`, todas las páginas usan el diseño de TutuFind, como en la etapa 4, y no se pide ninguna hoja de estilo. `pagina.imagenes` vale `Sí`, `En caracteres` (dibujadas con letras, solo en estilo ASCII) o `No` (no se piden). Las fotos salen como fotos aunque el estilo sea ASCII. `pagina.javascript` vale `Sí` o `No`.

`buscador` no estaba en el diseño: es la dirección a la que se le agrega lo que buscás. El historial y los marcadores están en `~/.local/share/tutufind/`, en texto.

## WebKit

WebKit es el motor de Safari. Viene prendido, y entra solo en estos tres casos:

1. **El sitio está en `webkit.sitios`:** de fábrica, YouTube, Vimeo, Twitch, Gmail, Google Docs, Drive y Maps, y WhatsApp Web. Vale también para lo que cuelga de cada uno, como `m.youtube.com`.
2. **La página queda vacía** en el núcleo, porque su JavaScript necesita algo que TutuFind no tiene.
3. **Lo pedís vos,** con Ctrl+E o en el menú. Otra vez Ctrl+E y vuelve al núcleo.

Lo demás lo abre el núcleo. Dentro de una página de WebKit, los enlaces siguen en WebKit; al escribir otra dirección se decide de nuevo.

**Cómo se nota:** la línea de la dirección pasa a ser cortada y a su derecha dice «WebKit». Esas páginas no pasan por el núcleo demostrado.

**Cómo se apaga:** `webkit = No` en `tutufind.conf`, o en Ajustes. Se cierra en el momento y no se usa para nada, tampoco con Ctrl+E. Con `pagina.javascript = No` tampoco entra solo.

Las páginas de WebKit se ven como las hizo el sitio: ni el estilo ASCII ni `pagina.css` les llegan. Sí les llegan el modo Noche, si el sitio tiene uno, `pagina.imagenes = No` y `pagina.javascript = No`.

## Cómo conviven el estilo de un sitio y el de TutuFind

- El estilo de una página llega solo hasta la página. La barra, las pestañas, los menús y Ajustes siguen igual.
- Lo que el sitio no elige lo pone TutuFind: letra, colores, márgenes. Las letras siempre son las de TutuFind; del sitio se toman tamaño, negrita, cursiva y si es de ancho fijo.
- Botones y campos conservan el dibujo de TutuFind.
- **Noche:** se le avisa al sitio que preferís oscuro. Si tiene colores para eso, se usan. Si no, los suyos se dan vuelta sin cambiar el tono: el blanco queda como el fondo de Noche y el negro como su tinta. Las imágenes no cambian.
- **ASCII:** los fondos del sitio quedan como color de cada letra, y los bordes, como guiones y barras.
- Una página que no elige su ancho queda en la columna de 600 o 720; una que lo elige usa toda la ventana.

## Cómo se une la ventana con el núcleo

Rattle puede llamar a bibliotecas en C, pero entonces lo demostrado pasa a depender de suposiciones sobre ese código y deja de cubrir el programa entero. Por eso son dos programas que hablan por tuberías:

1. `texto --direccion` (Rattle) valida lo que escribiste, o el enlace que tocaste.
2. `tutufind-ventana --bajar` baja la página, y cada hoja de estilo que pida, con libcurl, en un proceso aparte.
3. `texto --ventana` (Rattle) lee el HTML y el CSS, acomoda cada línea y devuelve una lista de cosas para dibujar: texto, cajas, enlaces, rayas, imágenes, campos.
4. `tutufind-ventana` (C, SDL) dibuja esa lista y atiende el teclado y el mouse. No interpreta el HTML ni el CSS.
5. Cada imagen la baja un proceso y la abre otro, `tutufind-ventana --imagen`, que devuelve solo los puntos.
6. `tutufind-guiones` corre el JavaScript. Recibe el HTML y, cuando la página cambia, devuelve otro HTML, que vuelve a pasar por el paso 3.
7. `texto --formulario` (Rattle) arma el envío de un formulario.
8. `tutufind-webkit` corre WPE WebKit para las páginas que el núcleo no puede. No tiene ventana: dibuja en una memoria compartida y `tutufind-ventana` lo muestra en el lugar de la página. Por eso anda igual en Wayland y en X11. Arranca recién cuando hace falta.

| Archivo | Qué hace |
|---|---|
| `src/address.rt` | Valida direcciones, resuelve enlaces relativos y arma búsquedas. |
| `src/answer.rt` | Lee cómo terminó la descarga y elige el mensaje de error. |
| `src/chars.rt`, `tokens.rt`, `tree.rt` | Codificación, etiquetas y árbol del documento. |
| `src/css.rt` | Lee las hojas de estilo y dice qué reglas le tocan a cada elemento. |
| `src/value.rt` | Los valores del CSS: medidas, cuentas (`calc`) y colores. |
| `src/style.rt` | El estilo de cada elemento, con herencia y variables. |
| `src/layout.rt` | Acomoda la página en líneas, cajas, filas y grillas. |
| `src/text.rt` | Texto para la terminal (etapas 1 y 2). |
| `specs/`, `proofs/` | Contratos y demostraciones. |
| `ventana/ventana.c` | Arranque y vuelta principal; incluye a los demás. |
| `ventana/ajustes.c`, `temas.c` | `tutufind.conf`, los temas y los colores. |
| `ventana/dibujo.c`, `campos.c`, `cuadro.c` | Letras, dibujos, estilo ASCII, formularios y qué se dibuja en cada cuadro. |
| `ventana/disposicion.c`, `interfaz.c`, `propias.c` | Dónde va cada parte, las barras, y las pantallas propias. |
| `ventana/pestanas.c`, `paginas.c`, `motor.c` | Pestañas, pedir y acomodar páginas, y hablar con WebKit. |
| `ventana/ordenes.c`, `entrada.c` | Órdenes, teclas, paleta, botón derecho, mouse y teclado. |
| `ventana/sesion.c`, `bajadas.c`, `buscar.c` | Sesión, sitios y marcadores; descargas; buscar y elegir texto. |
| `ventana/aparte.c` | Los procesos aparte: bajar y abrir imágenes. |
| `ventana/encierro.h` | Lo que no puede hacer un proceso que lee contenido ajeno. |
| `ventana/guiones.c`, `dom.js` | El JavaScript: QuickJS y la parte del DOM que ofrece. |
| `ventana/webkit.c` | WebKit sin ventana, y lo que una página suya no puede. |
| `recursos/` | Letras y dibujos; `herramientas/texturas.py` los arma desde `visual-r14/`. |
| `bin/tutufind` | Solo el texto de una página: `./bin/tutufind ejemplo.com`. |
| `bin/tutufind-terminal` | TutuFind en la terminal. Es un enlace a `tutufind-ventana`, que mira con qué nombre lo llaman; `ventana/terminal.c` dibuja y atiende las teclas, y lo demás es lo mismo que en la ventana. |

## Seguridad

- Toda dirección (enlace, imagen, hoja de estilo, formulario, JavaScript) pasa por la misma validación que lo que escribís: solo `http` y `https`. Una página no puede leer archivos locales.
- **Red de tu casa:** una página de internet no llega a direcciones privadas (`192.168…`, `127.0.0.1` y las demás) con imágenes, hojas de estilo, JavaScript ni formularios. Se mira la dirección real de cada conexión, también tras una redirección. Una página de tu propia red sí llega a tu red, y un enlace lo abrís vos, así que tampoco se frena. Si usás un proxy, el que se conecta es él y esta revisión no se puede hacer.
- **Imágenes:** se abren en un proceso sin archivos, red ni otros procesos (seccomp), con 1,5 GB de memoria y 10 s de procesador. Una rota deja su descripción. Tope: 256 por página, 10 MB cada una, 256 MB de puntos por página. Las de 1 o 2 píxeles, que solo cuentan visitas, no se piden.
- **Hojas de estilo:** las lee el núcleo en Rattle. No pueden pedir nada más: ni imágenes de fondo, ni letras, ni otras hojas, así que un sitio no puede usar el CSS para contarle a otro lo que hacés. A otro sitio van sin cookies, tienen que venir como `text/css`, y una página `https` no carga las de `http`. Tope: 64 por página, 4 MB cada una y un límite de trabajo; lo que pasa de ahí se ignora. Si tardan más de 3 s, la página se muestra sin ellas y se acomoda cuando llegan.
- **JavaScript:** el mismo encierro, con 256 MB de memoria y 5 s de procesador por cada cosa que hace. Si se pasa, se corta y la página queda como estaba. Pide datos solo a su propio sitio, a través de la ventana. No ve cookies, configuración, historial ni otras pestañas. No te saca de la página si no tocaste algo: pregunta arriba, con «Ir».
- **Formularios:** lo escrito va por tubería, nunca a un shell ni a la lista de procesos. Una contraseña se ve como puntos, no se puede copiar y no queda en el historial. Si el envío va por `http`, avisa antes y espera «Mandar igual». Si el formulario pondría la contraseña en la dirección, no lo manda.
- **Cookies:** las mínimas para que un formulario sirva. Viven en la memoria de la ventana, nunca en disco, y se pierden al cerrarla: hay que volver a iniciar sesión cada vez. No van en imágenes, envíos ni pedidos a otro sitio.
- **WebKit** es otro motor, con sus propias defensas y sin nada demostrado. Mantiene su encierro: cada página corre en procesos aparte que no ven tus archivos (bubblewrap y seccomp). Lo que decidí para él, siempre lo más prudente:
  - Cookies, caché y datos de los sitios viven en memoria y se pierden al cerrar TutuFind. Con `webkit.sesiones = Recordar` se guardan sin cifrar en `~/.local/share/tutufind/webkit`, una carpeta que solo abre tu usuario; se borran desde Ajustes. No comparte cookies con el núcleo, y las de terceros no se aceptan.
  - Cámara, micrófono, ubicación y avisos: siempre no, y te cuenta que lo pidieron.
  - No sube archivos, no abre `file://` y no guarda contraseñas.
  - **Bloqueo de anuncios:** no carga nada de los dominios de `recursos/bloqueo.txt`. Es una lista corta y propia: frena rastreadores comunes, no todos los anuncios, y no los de YouTube.
  - **Red de tu casa:** una página de internet no llega a direcciones como `192.168…`, `localhost` o `algo.local`. Acá se mira la dirección escrita y no la real, así que es más débil que en el núcleo: un sitio malicioso con un nombre propio que apunte a tu red podría pasar.
  - Una página solo abre otra pestaña si tocaste algo. A las preguntas (`confirm`, `prompt`) contesta que no, y te avisa.
  - Lee tu portapapeles solo cuando pegás.
  - Una página que pasa los 4 GB de memoria, o un tercio de la que tiene la PC, se corta.
  - Se actualiza con el sistema: `sudo pacman -Syu`. Es importante, porque sus arreglos de seguridad son frecuentes.
- **Descargas:** ninguna empieza sin que toques «Bajar»; Enter no alcanza. Van siempre a tu carpeta de Descargas, no pisan otro archivo, no quedan como programas y no se abren solas. El nombre que propone el sitio se limpia: sin carpetas, sin punto adelante y sin los signos que dan vuelta el texto. Mientras bajan se llaman `nombre.parte`.
- **Al importar marcadores** se toman solo direcciones `http` y `https`.
- La página no puede cambiar la configuración: el archivo solo lo escribe el panel.
- Se mantienen los límites: 10 redirecciones, 10 s para conectar, 30 s en total, 10 MB, sin `~/.curlrc`.
- Lo que buscás va a DuckDuckGo, salvo que cambies `buscador`. No hay sugerencias en línea mientras escribís.

## Qué está demostrado y qué no

Demostrado con el compilador real de Rattle (23/12/2026, en la nube). El binario verificado es `bin/texto`.

- Todas las funciones del núcleo salvo `main` son `#[total]`: no fallan y terminan. Ningún índice se sale de rango. Eso incluye todo lo que lee y aplica el CSS: una hoja de estilo rota o hecha a propósito no puede colgar ni tumbar al núcleo.
- Toda dirección aceptada (escrita, de un enlace, imagen, hoja de estilo o formulario) empieza con `http://` o `https://` y solo tiene ASCII visible sin `"` ni `\`: no puede agregarle otra orden al pedido.
- Lo escrito en un formulario sale todo codificado, en ASCII visible.
- Ningún texto que recibe la ventana, tampoco el de un campo, tiene bytes de control: una página no puede inventar una línea de la lista de dibujo.
- El árbol no tiene índices colgados ni ciclos.
- Sigue valiendo lo de la etapa 2: lectura a UTF-8 y salida limpia en la terminal.
- Sin axiomas propios. Al romper a propósito la validación de las hojas de estilo y un control de rango, el demostrador rechazó las dos cosas.

Sin demostrar, solo probado:
- Todo lo que muestra WebKit, que no pasa por el núcleo.
- La ventana entera, los procesos aparte, el DOM, QuickJS, las bibliotecas de imágenes, curl y `main`.
- Que la página quede bien acomodada, que el texto sea el correcto y que cada regla de CSS signifique lo que dice el estándar.
- Lo que Rattle mismo deja afuera (ver su THREAT_MODEL).

## Pruebas

```sh
make probar                                 # todas
sh herramientas/probar.sh                   # 7 ejemplos y 2 errores
python3 -I herramientas/probar_red.py       # 26 casos contra un servidor local
python3 -I herramientas/probar_guiones.py   # 27 casos de JavaScript
python3 -I herramientas/probar_aparte.py    # 32 casos de descargas e imágenes, con 400 imágenes rotas (pide ImageMagick)
python3 -I herramientas/probar_ventana.py   # 34 casos en una pantalla virtual (pide Xvfb, xdotool e ImageMagick)
python3 -I herramientas/probar_union.py     # 19 casos: cuándo entra WebKit, y qué pasa si está apagado, falta o se cae
python3 -I herramientas/probar_uso.py       # 47 casos: descargas, buscar, zoom, vista dividida, teclas, temas y marcadores
python3 -I herramientas/probar_webkit.py    # 46 casos con WebKit de verdad (pide wpewebkit y ffmpeg)
gcc -o /tmp/pe herramientas/probar_encierro.c && /tmp/pe   # 14 cosas que el encierro no deja hacer
```

Pasan todas con los binarios de `bin/`. Los formularios se probaron solo contra un servidor local. Las del núcleo (`herramientas/tests_*.rs`, 56 casos) prueban el CSS con el resultado esperado escrito a mano: selectores, cascada, `@media`, variables, colores, medidas, cajas, filas y grillas. Además: 200.000 páginas y hojas de estilo al azar contra el núcleo y unas 1.900 teclas y clics al azar contra la ventana con detector de errores de memoria, sin fallas. Se abrió en X11 y en Wayland (Weston). De internet, con su estilo, abrió jsr.io, pkg.go.dev, hex.pm, rubygems.org, schemastore.org, pypi.org y anthropic.com: se reconocen y se leen, sin ser iguales a como los muestra Chrome. Con jQuery 3.7, React 17, Preact 10, Vue 3.5 y Alpine 3.14 anduvo una página de prueba de cada una.

WebKit se probó con WPE WebKit 2.54.5, la misma versión que trae Arch, compilada en la nube en Ubuntu 24.04: video H.264 y VP9, video por partes como el de YouTube, pantalla completa, y anthropic.com. Un video de 720p a 60 cuadros anduvo sin perder ninguno, sin placa de video, en X11 y en Wayland (Weston). Además, 900 teclas y clics al azar entre el núcleo y WebKit con detector de errores de memoria en la ventana, sin fallas.

En una PC real se comprobó además que YouTube abre, que el sonido funciona y que se puede buscar en DuckDuckGo.

Sin probar con la barra lateral y la vista dividida: Hyprland y la placa de video, porque las pruebas corren en una pantalla virtual. Tampoco iniciar sesión en un sitio real ni la pantalla «Sin conexión» con la red caída de verdad.

### Rendimiento

Al desplazar una página larga, con dos núcleos y sin placa de video:

| | Etapa 6 | Versión 7 |
|---|---|---|
| Normal | 34 ms por cuadro | 20 ms |
| Estilo ASCII | 56 ms por cuadro | 31 ms |

Los 20 ms son el ritmo de la rueda simulada, así que puede ser más rápido. Una PC vieja tiene núcleos más lentos que esos: ahí no se midió.

## Límites

- **WebKit:** sin subir archivos, videollamadas ni videos con protección anticopia (Netflix, Disney+). Un inicio de sesión que abre una ventana aparte y le responde a la primera no anda. De fábrica hay que iniciar sesión cada vez que abrís TutuFind.
- **JavaScript:** mejora páginas simples: listas, contadores, formularios que se validan, contenido que se carga de su propio sitio, y sitios chicos hechos con las bibliotecas de arriba. No anda con videos, mapas, juegos, chats ni aplicaciones: para eso está WebKit. Faltan los módulos que importan otros, `canvas`, WebSocket, guardar datos entre visitas y medir dónde quedó cada cosa.
- **CSS, lo que anda:** hojas en `<style>`, `<link>` y `style=""`; selectores comunes, `:nth-child`, `:not`, `:is`; `@media`, variables, `calc`; colores y fondos lisos; letra, alineación, márgenes, rellenos, bordes, esquinas redondas y anchos; `display`, filas (`flex`), grillas simples (`grid`) y `float` como fila.
- **CSS, lo que no:** posiciones (`absolute`, `fixed`, `sticky`: queda en su lugar de la página, o se oculta si el sitio lo sacó de la vista), animaciones, imágenes de fondo, degradés, sombras, letras propias, `::before` y `::after`, cambios al pasar el mouse (los menús que se abren así no se ven), `@import`, márgenes negativos, alturas en porcentaje, texto que rodea una imagen, bordes punteados y grillas con áreas o filas propias. `@layer` cuenta como si no estuviera.
- **Formularios:** no se mandan archivos.
- **Imágenes:** PNG, JPG, WebP, SVG y el primer cuadro de los GIF. Sin AVIF, video ni audio. Los iconos dibujados dentro del HTML (`<svg>`) no salen.
- Los enlaces a otra parte de la misma página (`#algo`) salen como texto común, y un archivo local no enlaza a otro ni trae sus imágenes ni sus hojas de estilo (sí usa su `<style>`).
- Las letras no traen emojis, chino, japonés ni árabe.
- La tira, la letra, el color y la dirección propios se escriben en su tarjeta de Ajustes: SDL2 no trae un selector de archivos.
- En estilo ASCII, subrayados, viñetas y bordes son parejos (`----`, `::`), no irregulares como en la maqueta, y el tachado no se ve.
- Dominios con ñ o acentos: en su forma `xn--`. Sin direcciones IPv6 escritas a mano ni `usuario:clave@`.
- Las páginas que no están en UTF-8, windows-1252 o ISO-8859-1 salen ilegibles.
- Una página de 7 a 9 MB, o una hoja de estilo hecha a propósito para demorar, tarda hasta unos 2 s.

## Volver a demostrarlo

Se hace con el compilador de Rattle (github.com/anthropics/rattle, commit 3237c14). Solo hace falta si se cambia algo de `src/`.

`tutufind-guiones` se rehace así, con el código oficial de QuickJS-ng v0.18.0 (github.com/quickjs-ng/quickjs, commit d7215b0) en `$Q`:

```sh
cd ventana && gcc -O2 -D_GNU_SOURCE -DNDEBUG -fwrapv -w -static -o ../bin/tutufind-guiones guiones.c -isystem $Q $Q/{quickjs,libregexp,libunicode,dtoa}.c -lm -lpthread
```

Licencias, en `LICENCIAS.txt`: QuickJS-ng v0.18.0 (MIT); IBM Plex Mono, Inter e Instrument Serif (OFL); Rattle, dentro de `bin/texto` (Apache-2.0), y glibc, dentro de `bin/tutufind-guiones` (LGPL-2.1). Inter SemiBold 4.0 e IBM Plex Mono Bold 6.1.1 son de los paquetes oficiales de Ubuntu. WebKit no va en el paquete: lo instala pacman (LGPL y BSD).

## Dibujar sin placa de video, y en caracteres

- Si no hay un `/dev/dri/renderD*` que se pueda usar, la ventana dibuja por su cuenta en vez de emular OpenGL: ocupa unos 130 MB menos. `TUTUFIND_PLACA=no` o `TUTUFIND_PLACA=sí` decide por ella.
- En el estilo ASCII las formas no se dibujan: se anotan en una lista. De ahí sale cada renglón de caracteres, y solo se rehacen los que no estaban en el cuadro anterior (`pasar_a_ascii`, en `ventana/dibujo.c`).
- En la terminal, el núcleo recibe letras de 8 píxeles por celda. `disponer_pagina` junta lo que está a la misma altura en un renglón, quita los espacios de más y corre a la derecha lo que se pisaría.
- Nada de una página llega a la terminal como orden: los controles, también los de 8 bits, y los signos que dan vuelta el texto se sacan en `letra_t`.
