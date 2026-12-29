# Interfaces internas

Un solo crate binario `texto` (Rattle, sin dialecto Rust), `#![targets("x86_64-linux")]`.

src/main.rt    entrada y salida: ARCHIVO, --direccion URL, --buscar BUSCADOR PALABRAS, --pagina, --ventana VISTA, --decodificar, --enlace, --formulario. #[unconfined].
src/address.rt mod address
src/answer.rt  mod answer
src/chars.rt   mod chars
src/tokens.rt  mod tokens  (agente 2)
src/tree.rt    mod tree    (agente 3)
src/text.rt    mod text    (agente 4)
src/value.rt   mod value
src/css.rt     mod css
src/style.rt   mod style
src/layout.rt  mod layout

specs/<Modulo>.antt y proofs/<Modulo>.antt por módulo; Lib.antt de specs/ y proofs/ los integra el coordinador.

## tokens
    #[derive(Drop)]
    pub enum Token {
        Start { name: Vec<u8>, attributes: Vec<u8> },   // name en minúsculas ASCII, no vacío; attributes tal como vienen
        End { name: Vec<u8> },                         // idem
        Text { bytes: Vec<u8> },                       // no vacío; entidades ya convertidas, con chars::named y chars::numbered
    }
    pub fn tokenize(input: &[u8]) -> Vec<Token>       // #[total]. Comentarios, <!DOCTYPE>, <?..?> se descartan.
                                                      // Dentro de <script>/<style> el contenido es texto crudo hasta </script>/</style>;
                                                      // en <title>/<textarea> también, pero con entidades.
    pub fn attribute(tag: &[u8], wanted: &[u8]) -> Option<Vec<u8>>  // el valor de un atributo, con entidades convertidas

## tree  (arena con índices)
    #[derive(Drop)]
    pub struct Node { name: Vec<u8>, attributes: Vec<u8>, text: Vec<u8>, children: Vec<usize> }  // name vacío = nodo de texto; nodo 0 = raíz (name vacío, text vacío)
    #[derive(Drop)]
    pub struct Document { nodes: Vec<Node> }
    Invariante a demostrar: nodes no vacío y todo índice en children < nodes.len(), y cada hijo > su padre (orden de creación: árbol sin ciclos).
    pub fn build(tokens: &[Token]) -> Document         // #[total]. Elementos vacíos (area base br col embed hr img input link meta source track wbr)
                                                      // no se apilan; Start con self_closing tampoco. End sin abierto igual se ignora;
                                                      // End con abierto igual más abajo cierra hasta él, sin salir de una celda.
                                                      // td, th, tr, tbody y option cierran al anterior, y un bloque cierra un <p> abierto.
    accesores mínimos que text necesite (pub fn len, pub fn node(&self, i) requires i < len).

## text
    pub fn visible_text(doc: &Document) -> Vec<u8>    // #[total]. Recorrido en orden con pila explícita (sin recursión).
                                                      // Omite script, style, title (head no: si falta </head> se perdería el body). Junta espacios en blanco en uno.
                                                      // Elementos de bloque (p div h1-h6 li br tr section article header footer ul ol table pre blockquote) cortan línea.
                                                      // Los bytes de control cuentan como espacio; U+0080 a U+009F salen como U+00A0.

## address
    pub fn parse(typed: &[u8]) -> Option<Vec<u8>>     // #[total]. URL http(s) en ASCII visible sin `"` ni `\`, o None.

    pub fn resolve(base: &[u8], link: &[u8]) -> Option<Vec<u8>>     // un enlace de la página base; mismas garantías que parse
    pub fn fill(url: &[u8], fields: &[u8], post: bool) -> Option<(Vec<u8>, Vec<u8>)>  // dirección y cuerpo de un envío; fields = nombre\0valor\0…
    pub fn search(engine: &[u8], words: &[u8]) -> Option<Vec<u8>>   // engine + words con %XX

## answer
    pub struct Answer { size: usize, code: u32, status: u32, is_text: bool }
    pub fn read(output: &[u8]) -> Option<Answer>      // #[total]. La página son los primeros `size` bytes; las dos últimas líneas son
                                                      // la dirección final y "código_de_curl estado_http tipo" (--write-out de curl).
    pub fn problem(answer: &Answer) -> Option<&'static str>

## chars
    pub fn decode(page: &[u8]) -> String              // #[total]. Lo que no es UTF-8 se lee como windows-1252. Una página UTF-8 sale igual.
    pub fn numbered(code: u32) -> char                // &#N;, con 128 a 159 leídos como windows-1252, igual que los navegadores
    pub fn named(name: &[u8]) -> Option<char>         // sin `&` ni `;`

## layout
    pub fn lay_out(doc: &Document, widths: &[u8], images: &[u8], view: View, sheets: &[Vec<u8>], base: &[u8]) -> Drawing   // #[total]
    Drawing { items, blocks (cajas), moves (cuánto se corre cada item), canvas (color de la página), sized (si la página elige su ancho) }
    Tres pasadas: style::styles (estilo de cada nodo), sizes (ancho mínimo y máximo) y lay_out.
    Una fila (flex), una grilla y una tabla son lo mismo: `lanes` o las columnas reparten lugares (Slot) y cada hijo se acomoda en el suyo.

## value
    length(bytes, Scale) -> Option<Length>            // px, em, rem, %, vw…, calc, min, max, clamp; Length = px en milésimos + parte del todo
    color(bytes) -> Option<(usize, usize)>            // 0xRRGGBB y opacidad de 0 a 255
    at, cut, after, blanks, scan, word                // leen sin salirse nunca de rango; las usa todo lo del CSS

## css
    View { column, width, height, styled, dark }
    sheet() / add(&mut Sheet, css, View) / declare    // #[total]. @media se resuelve al leer
    family(doc) -> Family                             // padre, hermano anterior y nombres (con hash) de cada elemento
    matches(sheet, doc, family, elemento, work)       // las reglas que le tocan, por peso. WORK es el tope de comparaciones de una página

## style
    styles(doc, View, sheets, base) -> Styles         // Look (lo que se hereda) y Shape (la caja) de cada nodo
    sheet_url(node, View, base) -> Option<Vec<u8>>    // la hoja de un <link>; mismas garantías que address::parse

## ventana: `texto --ventana "COLUMNA ANCHO ALTO MARCAS"`
MARCAS: 1 usa el estilo de la página, 2 es de noche; se suman.
Entra: los anchos de las letras (4: cuerpo, mono, título, cuerpo en negrita; 0x2500 caracteres cada una; 2 bytes, primero el bajo; milésimos del
tamaño), las medidas de las 256 primeras imágenes (ancho y alto, 2 bytes cada uno; 0×0 = no llegó, 0×1 = no se puede ver), el largo de 64 hojas de estilo (4 bytes
cada uno, primero el bajo; 0 = no llegó), las hojas y la página descargada.
Sale, una cosa por línea, en píxeles desde la esquina de la página. Los COLORES: 0 lo elige TutuFind (en un fondo, ninguno), 1 su tinta (en un
fondo, el de código) y los demás, 2 más que 0xRRGGBB. ENLACE y FORM se cuentan desde 1 y 0 es ninguno. ELEM es el
elemento, contado como los cuenta dom.js:
    s CURL HTTP                       cómo terminó curl
    u URL                             dirección final
    e MENSAJE                         no se puede mostrar
    n TÍTULO
    z COLOR ANCHA                     color de la página, y si elige su ancho
    b X Y ANCHO ALTO FONDO REDONDEO y cuatro veces GROSOR COLOR (arriba, derecha, abajo, izquierda)    caja; van en orden de dibujo
    h URL                             hoja de estilo que pide la página
    l URL                             enlace
    t LETRA TAMAÑO ESTILO COLOR ENLACE ELEM X Y TEXTO    y = línea de base. ESTILO suma: 1 gris, 2 negrita, 4 cursiva,
                                      8 sobre fondo oscuro, 16 enlace sin subrayar, 32 subrayado, 64 tachado
    g X Y OSCURO                      viñeta
    r X Y ANCHO FUERTE                raya
    i ORDEN ENLACE ELEM X Y ANCHO ALTO URL         imagen
    m POST URL                        formulario
    f TIPO MARCAS FORM ELEM X Y ANCHO ALTO         campo; siguen N nombre, V valor (uno por renglón) y P texto
    o ELEGIDA VALOR                   opción del último campo; sigue P texto

## Los otros pedidos a `texto` (todo por la entrada)
    --direccion, --buscar, --enlace (base, renglón, enlace), --formulario (P o G, url, \0, nombre\0valor\0…)
Contestan `url = "…"`, y en un envío por POST, el tipo en el segundo renglón y el cuerpo después.
    --decodificar                     la página descargada, en UTF-8, para el JavaScript

## `tutufind-ventana --bajar CLASE`
CLASE: p página, i imagen, s guion o dato; con r, sin direcciones privadas. Entra: el largo de las cookies, un renglón, las cookies y el pedido de
`texto`. Sale: lo bajado, la dirección final y "código_de_curl estado_http tipo". Por el descriptor 3, las cookies nuevas. Termina con 10 si la
página vino de una dirección privada.

## `tutufind-ventana --imagen`
Entra el archivo. Sale: ancho y alto reales, ancho y alto de la copia (4 bytes cada uno) y sus puntos RGBA.

## `tutufind-guiones`
Mensajes: una letra, el largo, un renglón y el contenido.
A la ventana:
    p OÍDOS + HTML                    la página cambió; OÍDOS, cuántos mensajes de la ventana había leído
    s NÚMERO TIPO + dirección         pide un guion (s) o un dato (f), con el tipo y el cuerpo si manda algo
    i DIRECCIÓN                       quiere ir a otra página
    e ELEM + BOTÓN                    manda el formulario de ese campo
    a TEXTO                           aviso (alert)
    x TEXTO                           error de un guion, para la terminal
Al guion:
    u dirección, h página, r respuesta, k clic en ELEM, v ELEM y su valor nuevo, b dejó el campo ELEM, n Enter en el campo ELEM

## `tutufind-webkit`
Los mismos mensajes: una letra, el largo, un renglón y el contenido. N es el número de la pestaña; RANURA, 0 o 1, en qué mitad de la vista está; X e Y, en píxeles de diseño desde el borde de la página.
Al arrancar crea la memoria de los cuadros, 256 MB por ranura, y la dice con `m`. Escribe un cuadro, manda `c` y espera `l` antes de tocar esa ranura otra vez.
Argumentos, todos optativos: `--recordar DATOS CACHÉ`, las carpetas donde guarda las sesiones; `--memoria MB`, el tope de una página; `--anuncios LISTA SITIOS`, qué dominios bloquea y dónde no.
De la ventana:
    v RANURA N ANCHO ALTO ESCALA      muestra esa pestaña, de ese tamaño; N = -1, ninguna
    l RANURA                          leyó el cuadro
    a N DIRECCIÓN                     abre; crea la pestaña si falta
    z N QUÉ                           -1 atrás, 1 adelante, 0 recarga, 9 frena
    x N                               cierra la pestaña
    m N QUÉ X Y BOTÓN MODOS DX DY     mouse: m mueve, b aprieta, s suelta, r rueda, f sale
    k N BAJA SÍMBOLO CÓDIGO MODOS     tecla: el símbolo es Unicode, o con el bit 31 el de X11; el código es el de Linux más 8
    f N 0|1                           la página tiene el teclado
    s N 0|1                           está o no en pantalla completa
    e N ESCALA                        agranda la página
    q N 0|1                           la silencia
    b N QUÉ TEXTO                     busca: 0 empieza, 1 sigue, -1 vuelve; sin texto, termina
    E N ORDEN                         Copy, Cut, Paste o SelectAll
    i N DIRECCIÓN                     quiere guardar esa imagen: contesta con un pedido `d`
    d ID RUTA                         dónde va esa descarga; sin ruta, no se baja
    n 1 + sitios                      bloquea anuncios, salvo en esos sitios; 0, no bloquea
    p TEXTO                           lo que hay en el portapapeles, justo antes de pegar
    o I                               eligió esa opción de la lista; -1, ninguna
    c JAVASCRIPT IMÁGENES NOCHE       ajustes, un 0 o un 1 cada uno, sin espacios
MODOS: 1 Ctrl, 2 Mayúsculas, 4 Alt, 8 Super, 16, 32 y 64 los botones del mouse.
A la ventana:
    m RUTA                            la memoria compartida: ya está listo
    c RANURA N ANCHO ALTO X0 Y0 X1 Y1 un cuadro en ARGB, en píxeles reales, y la parte que cambió
    u N ATRÁS ADELANTE CARGA + dirección + título
    e N DIRECCIÓN + motivo            no se pudo abrir
    n DIRECCIÓN                       el usuario pidió otra pestaña
    o N X Y ANCHO ALTO ELEGIDA + opciones, una por renglón: s se puede, n no se puede, g título de grupo
    q .                               la lista de opciones ya no va
    g N CURSOR, h N DIRECCIÓN del enlace bajo el mouse, t TEXTO copiado, a TEXTO aviso, s N 0|1 pide pantalla completa
    b N TOTAL                         cuántas veces está lo buscado
    w N 0|1                           la página suena
    M N X Y EDITABLE + enlace + imagen + selección, uno por renglón: el botón derecho
    d ID TAMAÑO + nombre + dirección  un sitio quiere bajar un archivo; espera el `d` de la ventana
    p ID RECIBIDO ESTADO + motivo     cómo va: 0 en curso, 1 lista, 2 falló
