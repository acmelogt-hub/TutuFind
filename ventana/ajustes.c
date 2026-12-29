// ---------------------------------------------------------------- ajustes

enum { GOTEO, BARRA, TITULOS, ROJO, NUEVA, MODO, CAE, ERRORES, SUGIERE, COLUMNA, PAPEL, ASCII, IMAGENES, JAVASCRIPT, ESTILO, WEBKIT,
    PESTANAS, LADO, FORMA, COMPACTO, TAMANO, ANIMA, SIGNOS, CELDA, DONDE, UNCOLOR, ABRIR, FRASE, DIBUJO, CUENTAS, ANUNCIOS, DORMIR, MEMORIA, AJUSTES };

// La primera opción es el valor por defecto. Con `propia`, la última es un valor que escribe el usuario.
static const struct { const char *clave, *titulo, *nota, *op[8]; const char *propia; } AJ[AJUSTES] = {
    {"pestanas.goteo", "Goteo de las pestañas", "Cómo chorrea la barra azul sobre la página.", {"Como está", "Corto", "Sin goteo", "Tira propia"}, "Escribir ruta…"},
    {"barra.forma", "Barra de dirección", "La forma del campo donde escribís.", {"Línea abajo", "Caja", "Píldora"}, 0},
    {"titulos.fuente", "Letra de los títulos", "Encabezados de las páginas y de la interfaz.", {"Plex Mono", "Instrument", "Inter", "Otro archivo"}, "Escribir ruta…"},
    {"rojo.uso", "Uso del rojo", "El único color que no es azul ni tinta.", {"Solo el punto", "Punto y carga", "Sin rojo", "Otro color"}, "Escribir color…"},
    {"pestana_nueva", "Pestaña nueva", "Lo que ves al abrir una pestaña.", {"Ícono y buscador", "Solo buscador", "En blanco", "Otra dirección"}, "Escribir URL…"},
    {"modo", "Tema", "Los colores de todo. «Según la hora» usa tema.dia y tema.noche.", {"Tinta", "Noche", "Papel cálido", "Terminal", "Ámbar", "Alto contraste", "Según la hora", "Tema propio"}, "Escribir ruta…"},
    {"gota.cae", "Gota que cae", "La gota del dibujo se suelta.", {"Sí", "No"}, 0},
    {"rojo.errores", "Rojo en errores", "Con «No»: línea punteada gris.", {"No", "Sí"}, 0},
    {"sugerencias.fuentes", "Sugerencias", "De dónde salen (podés marcar varias).", {"Historial", "Marcadores", "Buscador"}, 0},
    {"pagina.ancho_columna", "Ancho de columna", "Texto de las páginas; las tablas pueden exceder.", {"600", "720", "Completa"}, 0},
    {"ilustracion.papel", "Papel en Noche", "Silueta clara detrás del dibujo.", {"No", "Sí"}, 0},
    {"estilo.ascii", "Estilo ASCII", "Todo bajo la línea roja en caracteres. Menús y pestañas no.", {"Sí", "No"}, 0},
    {"pagina.imagenes", "Imágenes", "Las de las páginas. Con «No» queda su descripción.", {"Sí", "En caracteres", "No"}, 0},
    {"pagina.javascript", "JavaScript", "Los programas de las páginas, aislados de tu PC.", {"Sí", "No"}, 0},
    {"pagina.css", "Estilo de las páginas", "Los colores y la forma que eligió cada sitio (CSS).", {"Sí", "No"}, 0},
    {"webkit", "WebKit", "Abre lo que el núcleo no puede, como YouTube.", {"Sí", "No"}, 0},
    {"pestanas.lugar", "Lugar de las pestañas", "Una barra al costado, o la fila de arriba.", {"Al costado", "Arriba"}, 0},
    {"lateral.lado", "Lado de la barra", "Su ancho se cambia arrastrando el borde.", {"Izquierda", "Derecha"}, 0},
    {"lateral.forma", "Forma de la barra", "Con «Solo íconos» ocupa lo mínimo.", {"Con títulos", "Solo íconos"}, 0},
    {"modo_compacto", "Modo compacto", "Las barras se esconden y vuelven al acercar el mouse al borde.", {"No", "Sí"}, 0},
    {"interfaz.tamano", "Tamaño de la interfaz", "El de las páginas se cambia con Ctrl y +.", {"Cómoda", "Compacta"}, 0},
    {"animaciones", "Animaciones", "Cortas. Se apagan solas si la PC no llega.", {"Sí", "No"}, 0},
    {"ascii.caracteres", "Caracteres del estilo ASCII", "Del más vacío al más lleno; el último es para líneas.", {"De fábrica", "Bloques", "Puntos", "Otros"}, "Escribir signos…"},
    {"ascii.tamano", "Tamaño de los caracteres", "Más chicos dan más detalle; más grandes gastan menos.", {"Normal", "Chico", "Grande"}, 0},
    {"ascii.donde", "Dónde va el estilo ASCII", "La interfaz es el inicio y las demás pantallas propias.", {"En todo", "Solo la interfaz", "Solo las páginas"}, 0},
    {"ascii.color", "Color del estilo ASCII", "El de cada página, o todo en la tinta del tema.", {"De la página", "Un solo color"}, 0},
    {"al_abrir", "Al abrir TutuFind", "Recuperar guarda en tu disco las direcciones abiertas.", {"Empezar de cero", "Recuperar todo", "Solo las fijadas"}, 0},
    {"inicio.frase", "Frase del inicio", "La del buscador, cuando está vacío.", {"De fábrica", "Otra frase"}, "Escribir frase…"},
    {"inicio.ilustracion", "Ilustración del inicio", "Un PNG con fondo transparente queda mejor.", {"La gota", "Imagen propia"}, "Escribir ruta…"},
    {"webkit.sesiones", "Sesiones iniciadas", "Recordar guarda en tu disco las cookies de WebKit.", {"Olvidar al salir", "Recordar"}, 0},
    {"webkit.anuncios", "Anuncios y rastreo", "En WebKit. El menú lo cambia para un solo sitio.", {"Bloquear", "Permitir"}, 0},
    {"webkit.dormir", "Dormir pestañas", "Las de WebKit que no mirás. Ni fijadas ni con sonido.", {"30 minutos", "10 minutos", "2 horas", "Nunca"}, 0},
    {"webkit.memoria", "Memoria por página", "Si una de WebKit se pasa, se corta.", {"4 GB", "2 GB", "1 GB"}, 0},
};
static int cfg[AJUSTES];       // la opción elegida; en SUGIERE, un bit por fuente
static char propio[AJUSTES][1024];
#define BUSCADOR "https://html.duckduckgo.com/html/?q="
#define SITIOS "youtube.com, youtu.be, vimeo.com, twitch.tv, mail.google.com, docs.google.com, drive.google.com, maps.google.com, web.whatsapp.com"
// Lo que no entra en una tarjeta: solo está en tutufind.conf.
#define ACCESOS_MAX 8
static struct { char clave[24], valor[512]; } atajos[32], teclas[64];  // «buscar.CLAVE» y «tecla.ORDEN»
static int natajos, nteclas;
static struct { char nombre[60], url[1024]; } accesos[ACCESOS_MAX];
static int naccesos, lateral_ancho, hora_dia, hora_noche;
static char tema_dia[1024], tema_noche[1024];
static void leer_teclas(void);
static void elegir_tema(void);
static bool vale_tema(const char *v);
static char buscador[LARGO], sitios[LARGO], aviso[512], *antes_de_restablecer;
static struct timespec leido;

static int opciones(int a) { int n = 0; while (n < 8 && AJ[a].op[n]) n++; return n; }

// Compara sin mayúsculas ni tildes: «si», «Sí» y «SÍ» son lo mismo.
static void llano(char *d, size_t n, const char *s) {
    size_t k = 0;
    for (; *s && k + 1 < n; s++) {
        unsigned char c = *s;
        if (c == 0xC3 && s[1]) {
            unsigned char v = (unsigned char)*++s | 0x20;
            c = v == 0xA1 ? 'a' : v == 0xA9 ? 'e' : v == 0xAD ? 'i' : v == 0xB3 ? 'o' : v == 0xBA ? 'u' : v == 0xB1 ? 'n' : '?';
        } else if (c >= 'A' && c <= 'Z') c += 32;
        d[k++] = c;
    }
    d[k] = 0;
}
static bool igual(const char *a, const char *b) {
    char x[128], y[128];
    llano(x, sizeof x, a); llano(y, sizeof y, b);
    return !strcmp(x, y);
}

static char *recortar(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    char *f = s + strlen(s);
    while (f > s && strchr(" \t\r\n", f[-1])) *--f = 0;
    return s;
}

static bool vale_propio(int a, char *v) {
    if (a == ROJO) return v[0] == '#' && strlen(v) == 7 && strspn(v + 1, "0123456789abcdefABCDEF") == 6;
    if (a == NUEVA) return strchr(v, '.') || strstr(v, "://");
    if (a == FRASE) return *v && strlen(v) <= 80;
    if (a == SIGNOS) return strlen(v) >= 3 && strlen(v) <= 33 && !strchr(v, ' ');
    if (a == MODO) return vale_tema(v);
    if (empieza(v, "~/") && getenv("HOME")) {
        char r[1024];
        if (snprintf(r, sizeof r, "%s%s", getenv("HOME"), v + 1) < N(r)) copiar(v, 1024, r);
    }
    return v[0] == '/' && !access(v, R_OK);
}

static bool poner(int a, const char *valor) {
    if (a == SUGIERE) {
        char v[256], *resto = v, *uno;
        int bits = 0;
        copiar(v, sizeof v, valor);
        while ((uno = strsep(&resto, ","))) {
            uno = recortar(uno);
            int o = 0;
            while (o < 3 && !igual(uno, AJ[a].op[o])) o++;
            if (o < 3) bits |= 1 << o;
            else if (*uno && !igual(uno, "ninguna")) return false;
        }
        cfg[a] = bits;
        return true;
    }
    int n = opciones(a) - !!AJ[a].propia;
    for (int o = 0; o < n; o++)
        if (igual(valor, AJ[a].op[o])) { cfg[a] = o; return true; }
    char v[1024];
    copiar(v, sizeof v, valor);
    if (!AJ[a].propia || !vale_propio(a, v)) return false;
    cfg[a] = n;
    copiar(propio[a], sizeof propio[a], v);
    return true;
}

static char *leer_archivo(const char *ruta, size_t *n, size_t tope) {
    FILE *f = fopen(ruta, "rb");
    struct stat s;
    if (!f) return 0;
    if (fstat(fileno(f), &s) || !S_ISREG(s.st_mode) || (size_t)s.st_size > tope) { fclose(f); return 0; }
    char *b = pedir(0, s.st_size + 1);
    size_t k = fread(b, 1, s.st_size, f);
    b[k] = 0;
    if (n) *n = k;
    fclose(f);
    return b;
}

// Escribe aparte y reemplaza, sin romper un enlace simbólico (como los que hace NixOS o un repo de dotfiles).
static bool escribir_archivo(const char *ruta, const char *texto) {
    char real[PATH_MAX], nuevo[PATH_MAX + 8];
    if (!realpath(ruta, real)) copiar(real, sizeof real, ruta);
    snprintf(nuevo, sizeof nuevo, "%s.nuevo", real);
    FILE *f = fopen(nuevo, "wb");
    if (!f) return false;
    bool bien = fputs(texto, f) >= 0;
    bien = !fclose(f) && bien;
    if (bien && !rename(nuevo, real)) return true;
    unlink(nuevo);
    return false;
}

static void crear_config(void) {
    static char b[32768];
    int k = snprintf(b, sizeof b, "# TutuFind: todos los ajustes. Este archivo manda; el panel de Ajustes (Ctrl+,) lo edita.\n"
        "# Una línea por ajuste, «clave = valor». Si una no vale, TutuFind avisa y usa el valor por defecto.\n");
    for (int a = 0; a < AJUSTES; a++) {
        k += snprintf(b + k, sizeof b - k, "\n# %s: ", AJ[a].titulo);
        for (int o = 0, n = opciones(a); o < n; o++)
            k += snprintf(b + k, sizeof b - k, "%s%s", o ? (a == SUGIERE ? ", " : " | ") : "",
                AJ[a].propia && o == n - 1 ? a == ROJO ? "#RRGGBB" : a == NUEVA ? "una dirección" : a == GOTEO || a == DIBUJO ? "/ruta/a/dibujo.png" : a == FRASE ? "una frase" : a == SIGNOS ? "hasta 11 signos" : a == MODO ? "nombre de un archivo de temas/" : "/ruta/a/letra.ttf" : AJ[a].op[o]);
        k += snprintf(b + k, sizeof b - k, "\n%s = %s\n", AJ[a].clave, a == SUGIERE ? "Historial, Marcadores, Buscador" : AJ[a].op[0]);
    }
    snprintf(b + k, sizeof b - k, "\n# Buscador: lo que escribís va al final de esta dirección.\nbuscador = %s\n"
        "\n# Sitios que se abren siempre con WebKit, si está prendido, separados por comas.\nwebkit.sitios = %s\n"
        "\n# Búsquedas cortas: «w gato» busca gato en Wikipedia. Podés sumar las que quieras.\n"
        "buscar.w = https://es.wikipedia.org/w/index.php?search=\nbuscar.yt = https://www.youtube.com/results?search_query=\n"
        "\n# Accesos del inicio: «Nombre > dirección», separados por comas. Hasta 8.\n#inicio.accesos = Wikipedia > es.wikipedia.org\n"
        "\n# Con el tema «Según la hora»: cuál de día, cuál de noche, y de qué hora a qué hora es de día.\ntema.dia = Tinta\ntema.noche = Noche\ntema.horario = 8-20\n"
        "\n# Un tema propio es un archivo en temas/, al lado de este: ver README.md.\n"
        "\n# Teclas: «tecla.ORDEN = Ctrl+Mayús+T», o «ninguna». Las órdenes están en README.md.\n#tecla.buscar = Ctrl+F\n", BUSCADOR, SITIOS);
    escribir_archivo(config, b);
}

static bool leer_suelto(const char *clave, char *valor) {  // las claves que no son una tarjeta
    int a, b;
    char resto;
    if (!strcmp(clave, "tema.dia") && *valor) { copiar(tema_dia, sizeof tema_dia, valor); return true; }
    if (!strcmp(clave, "tema.noche") && *valor) { copiar(tema_noche, sizeof tema_noche, valor); return true; }
    if (!strcmp(clave, "tema.horario") && sscanf(valor, "%d-%d%c", &a, &b, &resto) == 2 && a >= 0 && b <= 24 && a < b) { hora_dia = a; hora_noche = b; return true; }
    if (!strcmp(clave, "lateral.ancho") && sscanf(valor, "%d%c", &a, &resto) == 1 && a >= 140 && a <= 480) { lateral_ancho = a; return true; }
    if (!strcmp(clave, "inicio.accesos")) {
        for (char *uno; (uno = strsep(&valor, ","));) {
            char *url = strchr(uno, '>');
            if (!url) { if (*recortar(uno)) return false; continue; }
            *url++ = 0;
            if (naccesos == ACCESOS_MAX) break;
            copiar(accesos[naccesos].nombre, sizeof accesos[0].nombre, recortar(uno));
            copiar(accesos[naccesos++].url, sizeof accesos[0].url, recortar(url));
        }
        return true;
    }
    bool busca = empieza(clave, "buscar.");
    if (!busca && !empieza(clave, "tecla.")) return false;
    const char *que = strchr(clave, '.') + 1;
    int i = 0, *n = busca ? &natajos : &nteclas;
    __typeof__(&atajos[0]) l = busca ? atajos : (void *)teclas;
    if (!*que || strlen(que) >= sizeof l->clave || strchr(que, ' ') || (busca && !strstr(valor, "://"))) return false;
    while (i < *n && strcmp(l[i].clave, que)) i++;
    if (i == (busca ? N(atajos) : N(teclas))) return false;
    if (i == *n) ++*n;
    copiar(l[i].clave, sizeof l->clave, que); copiar(l[i].valor, sizeof l->valor, valor);
    return true;
}

static void leer_config(void) {
    struct stat s;
    for (int a = 0; a < AJUSTES; a++) cfg[a] = a == SUGIERE ? 7 : 0;
    copiar(buscador, sizeof buscador, BUSCADOR);
    copiar(sitios, sizeof sitios, SITIOS);
    copiar(tema_dia, sizeof tema_dia, "Tinta"); copiar(tema_noche, sizeof tema_noche, "Noche");
    hora_dia = 8; hora_noche = 20; lateral_ancho = 232; naccesos = nteclas = 0; natajos = 2;
    copiar(atajos[0].clave, sizeof atajos[0].clave, "w"); copiar(atajos[0].valor, sizeof atajos[0].valor, "https://es.wikipedia.org/w/index.php?search=");
    copiar(atajos[1].clave, sizeof atajos[1].clave, "yt"); copiar(atajos[1].valor, sizeof atajos[1].valor, "https://www.youtube.com/results?search_query=");
    aviso[0] = 0;
    if (!stat(config, &s)) leido = s.st_mtim;
    char *b = leer_archivo(config, 0, 1 << 20), *resto = b, *linea;
    for (int n = 1; b && (linea = strsep(&resto, "\n")); n++) {
        linea = recortar(linea);
        if (!*linea || *linea == '#') continue;
        char *valor = strchr(linea, '=');
        int a = 0;
        if (valor) {
            *valor++ = 0;
            valor = recortar(valor);
            linea = recortar(linea);
            while (a < AJUSTES && strcmp(linea, AJ[a].clave)) a++;
            if (a < AJUSTES && poner(a, valor)) continue;
            if (!strcmp(linea, "buscador") && strstr(valor, "://")) { copiar(buscador, sizeof buscador, valor); continue; }
            if (!strcmp(linea, "webkit.sitios")) { copiar(sitios, sizeof sitios, valor); continue; }
            if (leer_suelto(linea, valor)) continue;
        }
        snprintf(aviso, sizeof aviso, "tutufind.conf, línea %d: «%.60s%s%.60s» no vale%s", n, linea, valor ? " = " : "", valor ? valor : "",
            valor && a < AJUSTES ? "; uso el valor por defecto" : "; la salteo");
        fprintf(stderr, "tutufind: %s\n", aviso);
    }
    free(b);
    elegir_tema();
    leer_teclas();
    sucio = true;
}

// Cambia solo la línea de esa clave y deja lo demás como estaba.
static void guardar_ajuste(const char *clave, const char *valor) {
    char *b = leer_archivo(config, 0, 1 << 20), *resto = b, *linea;
    size_t n = (b ? strlen(b) : 0) + strlen(clave) + strlen(valor) + 16, k = 0;
    char *nuevo = pedir(0, n);
    bool puesto = false;
    nuevo[0] = 0;
    while (b && (linea = strsep(&resto, "\n"))) {
        size_t c = strlen(clave), hay = strspn(linea, " \t");
        bool es = !strncmp(linea + hay, clave, c) && linea[hay + c + strspn(linea + hay + c, " \t")] == '=';
        if (es && puesto) continue;
        if (es) k += snprintf(nuevo + k, n - k, "%s = %s\n", clave, valor), puesto = true;
        else if (resto || *linea) k += snprintf(nuevo + k, n - k, "%s\n", linea);
    }
    if (!puesto) snprintf(nuevo + k, n - k, "%s = %s\n", clave, valor);
    bool bien = escribir_archivo(config, nuevo);
    leer_config();
    if (!bien) copiar(aviso, sizeof aviso, "No se pudo escribir tutufind.conf: ¿es de solo lectura?");
    free(nuevo); free(b);
}

static void elegir(int a, int o) {
    char v[64] = "";
    if (a != SUGIERE) { guardar_ajuste(AJ[a].clave, AJ[a].op[o]); return; }
    int bits = cfg[a] ^ 1 << o;
    for (int i = 0; i < 3; i++)
        if (bits >> i & 1) { if (*v) strcat(v, ", "); strcat(v, AJ[a].op[i]); }
    guardar_ajuste(AJ[a].clave, *v ? v : "ninguna");
}
static bool cambiado(int a) { return cfg[a] != (a == SUGIERE ? 7 : 0); }
