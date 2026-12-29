// ---------------------------------------------------------------- lo que se puede tocar

typedef void (*Accion)(int);
static struct { SDL_FRect r; Accion f; int arg, boton; } zonas[2048];
static int nzonas, encima = -1;
static bool dentro(float x, float y, float w, float h) { return mx >= x && mx < x + w && my >= y && my < y + h && my >= techo; }
static void zona(float x, float y, float w, float h, Accion f, int arg) {
    if (y < techo) { h -= techo - y; y = techo; }
    // Se guarda medida en la ventana, y solo lo que se ve de ella.
    float x0 = SDL_max(ox + x * z, caja.x), y0 = SDL_max(oy + y * z, caja.y), x1 = SDL_min(ox + (x + w) * z, caja.x + caja.w), y1 = SDL_min(oy + (y + h) * z, caja.y + caja.h);
    if (nzonas < N(zonas) && x1 > x0 && y1 > y0) zonas[nzonas].r = (SDL_FRect){x0, y0, x1 - x0, y1 - y0}, zonas[nzonas].f = f, zonas[nzonas].boton = 1, zonas[nzonas++].arg = arg;
}
static void subrayar(float x, float y, float w, Color c) {
    if (!en_ascii) { R(x, y + 3, w, 1, c); return; }
    char s[400];  // en caracteres, siempre a la misma distancia del texto
    int n = SDL_clamp((int)(w / 7.8f + .5f), 1, N(s) - 1);
    memset(s, '-', n);
    s[n] = 0;
    T(x, y + 10, s, MONOM, 13, c);
}
static void enlace(float x, float y, const char *s, float tam, Accion f, int arg) {
    float w = T(x, y, s, INTER, tam, t.enlace);
    subrayar(x, y, w, t.enlace);
    zona(x, y - tam, w, tam + 8, f, arg);
}

// ---------------------------------------------------------------- pestañas y procesos

// `datos` es lo que se bajó, o nada en tutu://. `casera`: vino de esta PC o de la red de la casa.
// Con `wk`, la muestra WebKit; con `fija`, el usuario pidió que sea el núcleo; `envio`: fue la respuesta a un envío.
typedef struct { char *url, *datos; size_t n; float y; bool casera, wk, fija, envio; } Visita;
typedef struct { char que; int letra, tam, estilo, color, enlace, elem, k, x, y, w, h; const char *s; } Cosa;  // `k`: campo o imagen
typedef struct { int x, y, w, h, fondo, radio, borde[4][2]; } Bloque;  // un fondo y sus bordes: grosor y color de cada lado
typedef struct { bool post; const char *url; } Formulario;
typedef struct { const char *valor, *rotulo; } Opcion;
typedef struct {               // el tipo es el de `Field` en src/layout.rt
    char tipo, *valor;
    bool marcado, apagado;
    int form, elem, nop, opcion;
    const char *nombre, *rotulo;
    Opcion *op;
} Campo;
typedef struct { char *url; int w, h; unsigned char *puntos; int pw, ph, fw, fh, fpw, fph; Uint32 foto; SDL_Texture *t; enum { PENDIENTE, BAJANDO, LISTA, PERDIDA } es; } Imagen;
typedef struct { char *url, *css; size_t n; bool lista; } Hoja;
typedef struct {
    Visita v[50];
    int nv, iv;
    char titulo[256], error[256], *crudo, **enlaces;
    int codigo, estado;
    Uint64 firma;
    Cosa *cosas;
    int nc, ne;
    Campo *campos;
    Formulario *forms;
    int ncampos, nforms;
    Imagen *img;
    int nimg, orden[256];      // qué imagen va en cada lugar de la página
    Bloque *bloques;
    int nb, lienzo;            // el color de toda la página, o 0
    bool ancha;                // la página elige su ancho, y usa toda la ventana
    Hoja *hojas;
    int nhojas, orden_hojas[HOJAS];
    Uint32 espera;             // hasta cuándo se esperan las hojas para mostrarla
    size_t puntos;             // de sus imágenes, en bytes
    float alto;                // de la página, para desplazarla
    char *volver;              // la dirección de una dormida, mientras se la vuelve a pedir
    float largo;               // lo mismo, como quedó dibujada
    pid_t pid;                 // la descarga de la página
    int fd, fdc, modo;
    char *pide, *baja, *sent;  // `sent`: las cookies que llevó
    size_t nbaja;
    Uint32 desde;
    struct Guion *js;          // el JavaScript de la página, si corre
    Uint32 reacomodar;         // cuándo, si llegaron imágenes
    int num;                   // su número para WebKit
    Uint32 vacia;              // cuándo pasarle una página en la que el núcleo no ve nada
    bool wk_atras, wk_adelante, wk_carga;
    bool a_webkit, por_wk, fija, envio;  // para la visita que viene
    bool fijada, dormida, suena, callada, escrito;  // `dormida`: soltó su memoria y se vuelve a armar cuando la miren
    bool lectura;              // sin el estilo del sitio
    float agrandada;           // lo último que se le dijo a WebKit
    Uint32 vista;              // la última vez que estuvo en pantalla
} Pestana;
enum { IR, REPETIR };          // una página nueva, o la misma otra vez

static Pestana *tab[64];
static int ntabs, act;
static Pestana *otra;          // la que está al lado, en la vista dividida
static bool act_der;           // la que se usa está a la derecha
static float corte = .5f;      // dónde se parte la ventana
static Pestana *P(void) { return tab[act]; }
static Visita *V(void) { return &P()->v[P()->iv]; }
static bool es(const char *url) { return !strcmp(V()->url, url); }

enum { NADA, DIRECCION, INICIO, AJUSTE, CAMPO, BUSCAR, PALETA, RUTA };
static struct { char s[LARGO]; int en, arg, cur; bool todo, tocado, puesto; } ed;  // lo que se está escribiendo
static char quiso[300];        // «¿Quisiste decir …?», la dirección que se propone
static char no_esta[300];
// Algo que solo se hace si el usuario lo toca. `no`: qué hacer si dice que no; `firme`: sigue aunque cambie de pestaña.
static struct { char s[400]; const char *si; void (*f)(void), (*no)(void); bool firme; } pregunta;
static void despreguntar(void) { void (*no)(void) = pregunta.no; pregunta.f = pregunta.no = 0; pregunta.firme = false; sucio = true; if (no) no(); }
static void preguntar(const char *si, void (*f)(void), void (*no)(void), bool firme) {  // lo que dice ya está en pregunta.s
    pregunta.si = si; pregunta.f = f; pregunta.no = no; pregunta.firme = firme;
    sucio = true;
}
// Dónde va cada página y cuánto está agrandada: ver disposicion.c.
static Caja panel_de(Pestana *p);
static float zoom_de(Pestana *p);
static Pestana *en_lado(int lado);
static Lugar_ entrar_en(Pestana *p) { return entrar(panel_de(p), zoom_de(p), 104); }
static bool en_pantalla(Pestana *p) { return p && (p == tab[act] || p == otra); }
static int abierto = -1, corrido;  // la lista de opciones que se ve, y desde cuál
static int fila;               // la sugerencia elegida
static bool menu;

typedef struct { char *url, *titulo; } Lugar;
typedef struct { Lugar *l; int n; const char *archivo; } Lista;
static Lista historial = {0, 0, "historial"}, marcadores = {0, 0, "marcadores"};

static void leer_lista(Lista *l) {
    char r[PATH_MAX + 32], *b, *resto, *linea;
    snprintf(r, sizeof r, "%s/%s", datos, l->archivo);
    b = resto = leer_archivo(r, 0, 32 << 20);
    while (b && (linea = strsep(&resto, "\n"))) {
        char *titulo_ = strchr(linea, '\t');
        if (!titulo_) continue;
        *titulo_++ = 0;
        l->l = pedir(l->l, (l->n + 1) * sizeof *l->l);
        l->l[l->n++] = (Lugar){linea, titulo_};
    }
}
static void guardar_lista(Lista *l) {
    char r[PATH_MAX + 32], *b = 0;
    size_t n = 0, desde = l == &historial && l->n > 5000 ? l->n - 5000 : 0;
    FILE *f = open_memstream(&b, &n);
    for (int i = desde; f && i < l->n; i++) fprintf(f, "%s\t%s\n", l->l[i].url, l->l[i].titulo);
    if (!f || fclose(f)) return;
    snprintf(r, sizeof r, "%s/%s", datos, l->archivo);
    escribir_archivo(r, b);
    free(b);
}
static int buscar_lugar(Lista *l, const char *url) {
    for (int i = l->n - 1; i >= 0; i--) if (!strcmp(l->l[i].url, url)) return i;
    return -1;
}
static void sacar_lugar(Lista *l, int i) { memmove(l->l + i, l->l + i + 1, (--l->n - i) * sizeof *l->l); }
static void anotar(Lista *l, const char *url, const char *titulo_) {  // la última visita a cada dirección, al final
    int i = buscar_lugar(l, url);
    if (i >= 0) sacar_lugar(l, i);
    l->l = pedir(l->l, (l->n + 1) * sizeof *l->l);
    l->l[l->n++] = (Lugar){strdup(url), strdup(titulo_)};
    guardar_lista(l);
}

// Lanza un programa sin shell. Da su pid, y los extremos de sus tuberías. Con `desde`, lee de ahí. Con `otra`, tiene
// una segunda salida. Lo que lee contenido ajeno (`ajeno`) no hereda nada más.
static pid_t lanzar(char *const argv[], int *entra, int *sale, int desde, int *otra, bool ajeno) {
    int a[2] = {desde, -1}, b[2], c[2] = {-1, -1};
    if (desde < 0 && pipe2(a, O_CLOEXEC)) return -1;
    if (pipe2(b, O_CLOEXEC)) { close(a[0]); if (desde < 0) close(a[1]); return -1; }
    if (otra && pipe2(c, O_CLOEXEC)) c[0] = c[1] = -1;
    pid_t pid = fork();
    if (!pid) {
        int nada = open("/dev/null", O_WRONLY);
        int c1 = fcntl(otra ? c[1] : nada, F_DUPFD, 10), b1 = fcntl(b[1], F_DUPFD, 10), a0 = fcntl(a[0], F_DUPFD, 10);
        dup2(a0, 0); dup2(b1, 1); dup2(c1, 3);
        if (ajeno) dup2(nada, 2);
        close_range(4, ~0u, 0);
        signal(SIGPIPE, SIG_DFL);
        if (ajeno) execve(argv[0], argv, (char *[]){0}); else execvp(argv[0], argv);
        _exit(127);
    }
    close(a[0]); close(b[1]);
    if (otra) { close(c[1]); *otra = c[0]; }
    if (pid < 0) { if (desde < 0) close(a[1]); close(b[0]); if (otra) close(c[0]); return -1; }
    if (entra) *entra = a[1];
    *sale = b[0];
    return pid;
}
static bool escribir(int fd, const char *p, size_t n) {
    while (n) {
        ssize_t k = write(fd, p, n);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) return false;
        p += k; n -= k;
    }
    return true;
}

// Corre `texto` hasta que termina. Siempre termina: está demostrado. Lee toda su entrada antes de escribir, así que no hay riesgo de trabarse.
static char *nucleo(char *const args[], const char *e1, size_t n1, const char *e2, size_t n2, const char *e3, size_t n3) {
    char prog[PATH_MAX + 8];
    snprintf(prog, sizeof prog, "%s/texto", aqui);
    char *argv[] = {prog, args[0], args[1], args[0] ? args[2] : 0, 0};
    int entra, sale;
    pid_t pid = lanzar(argv, &entra, &sale, -1, 0, false);
    if (pid < 0) return 0;
    if (escribir(entra, e1, n1) && escribir(entra, e2, n2)) escribir(entra, e3, n3);
    close(entra);
    char *b = 0;
    size_t n = 0, cabe = 0;
    for (;;) {
        if (cabe - n < 65537) b = pedir(b, cabe = cabe * 2 + 131072);
        ssize_t k = read(sale, b + n, cabe - n - 1);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) break;
        n += k;
    }
    b[n] = 0;
    close(sale);
    int como;
    waitpid(pid, &como, 0);
    if (WIFEXITED(como) && !WEXITSTATUS(como)) return b;
    free(b);
    return 0;
}

static float columna(void) { return en_terminal ? SDL_max(80, SDL_min(W - 32, cfg[COLUMNA] == 2 ? W : 800)) : SDL_max(200, SDL_min(W - 80, cfg[COLUMNA] == 0 ? 600 : cfg[COLUMNA] == 1 ? 720 : W - 160)); }

// Los anchos de las letras, en milésimos de su tamaño: texto, código, títulos y negrita.
static const char *anchos(void) {
    if (en_terminal) return anchos_celda();
    static unsigned char tabla[4 * GLIFOS * 2];
    static int hecha = -1;
    bool sin_ascii = !(!cfg[ASCII] && cfg[DONDE] != 1);
    int firma = sin_ascii * 8 + cfg[TITULOS];
    if (hecha == firma && cfg[TITULOS] != 3) return (char *)tabla;
    hecha = firma;
    int caras[] = {sin_ascii ? INTER : MONOM, sin_ascii ? MONO : MONOM, cara_titulo(), sin_ascii ? INTERB : MONOB};
    for (int i = 0; i < 4; i++) {
        const char *r = caras[i] == PROPIA ? propio[TITULOS] : recurso(ARCHIVO[caras[i]]);
        TTF_Font *f = TTF_OpenFont(r, 1000);
        if (!f) f = TTF_OpenFont(recurso(ARCHIVO[MONOM]), 1000);
        if (!f) exit(1);
        TTF_SetFontHinting(f, TTF_HINTING_NONE);
        for (int c = 32; c < GLIFOS; c++) {
            int w = 1000;
            TTF_GlyphMetrics32(f, c, 0, 0, 0, 0, &w);
            if (i % 3 == 0 && !sin_ascii) w = w * 14 / 17;     // en ASCII el texto va en Plex Mono de 14
            if (i == 2 && cfg[TITULOS] == 1) w = w * 6 / 5;
            if (i == 2 && caras[i] == MONOM && c == ' ') w = 330;
            w = SDL_clamp(w, 0, 65535);
            tabla[(i * GLIFOS + c) * 2] = w; tabla[(i * GLIFOS + c) * 2 + 1] = w >> 8;
        }
        TTF_CloseFont(f);
    }
    return (char *)tabla;
}

static bool ascii_paginas(void) { return !cfg[ASCII] && cfg[DONDE] != 1; }
static Uint64 firma(Pestana *p) {     // de esto depende la disposición de una página
    Lugar_ l = entrar_en(p);
    Uint64 f = (Uint64)columna() * 65536 + W, h = H;
    salir(l);
    return ((f * 65536 + (cfg[ESTILO] || p->lectura ? 0 : h * 2 + oscuro)) * 2 + (cfg[ESTILO] || p->lectura)) * 16 + cfg[IMAGENES] / 2 * 8 + !ascii_paginas() * 4 + cfg[TITULOS];
}

static char yo[PATH_MAX];

// Las cookies viven solo en la memoria, en las líneas de curl, y se pierden al cerrar. Las que vuelven de una descarga
// reemplazan a las que llevó (`sent`), y las que otra pestaña sumó mientras tanto quedan.
static char *cookies;
static bool tiene_linea(const char *lineas, const char *una, size_t n) {
    for (const char *s = lineas; s && *s; s = strchr(s, '\n') + 1) if (!strncmp(s, una, n) && s[n] == '\n') return true;
    return false;
}
static void leer_cookies(int fd, const char *sent) {
    static char b[2 * MAX_COOKIES + 2];
    size_t n = 0;
    ssize_t k;
    for (const char *s = cookies; s && *s;) {
        size_t largo = strcspn(s, "\n") + 1;
        if (!tiene_linea(sent, s, largo - 1)) { memcpy(b + n, s, largo); n += largo; }
        s += largo;
    }
    while (n < sizeof b - 1 && (k = read(fd, b + n, sizeof b - 1 - n)) > 0) n += k;
    while (n && b[n - 1] != '\n') n--;
    b[n] = 0;
    char *desde = b;  // si no entran, se olvidan las más viejas
    while (strlen(desde) > MAX_COOKIES) desde = strchr(desde, '\n') + 1;
    free(cookies);
    cookies = strdup(desde);
}

// Baja algo en un proceso aparte. `pedido` es lo que escribió `texto`, y `galletas` lo que lleva de identificación.
static pid_t descargar(const char *clase, const char *pedido, size_t largo, const char *galletas, int *sale, int *fdc) {
    int entra;
    char n[32];
    pid_t pid = lanzar((char *[]){yo, "--bajar", (char *)clase, 0}, &entra, sale, -1, fdc, false);
    if (pid < 0) return -1;
    snprintf(n, sizeof n, "%zu\n", strlen(galletas));
    if (escribir(entra, n, strlen(n)) && escribir(entra, galletas, strlen(galletas))) escribir(entra, pedido, largo);
    close(entra);
    return pid;
}

static void frenar(Pestana *p) {
    if (!p->pid) return;
    kill(p->pid, SIGKILL);
    waitpid(p->pid, 0, 0);
    close(p->fd); close(p->fdc);
    free(p->pide); free(p->baja); free(p->sent);
    p->pid = 0; p->pide = p->baja = p->sent = 0; p->nbaja = 0;
    sucio = true;
}

static const char *sin_esquema(const char *url) { const char *s = strstr(url, "://"); return s ? s + 3 : url; }

static void sitio(char *d, size_t n, const char *url);
static void soltar_ed(void);

// ---- El JavaScript de una página corre en bin/tutufind-guiones, que recibe HTML y devuelve HTML. Se hablan de a
// mensajes: una letra, el largo y el contenido. Todo lo que vuelve pasa por el mismo camino que una página de internet.

struct Guion {
    pid_t pid;                 // 0 si terminó: queda la última página que dio
    int entra, sale;
    char *va, *viene, *html, *nuevo;
    size_t nva, nviene, nhtml, nnuevo;
    unsigned dichos, oidos;    // mensajes mandados, y cuántos había leído cuando mandó `nuevo`
    Uint32 toque, proximo;     // el último toque del usuario, y cuándo se puede acomodar de nuevo
    int pedidos;
};

static void decir(Pestana *p, char que, const char *s, size_t n) {
    struct Guion *g = p->js;
    char cabeza[40];
    if (!g || !g->pid) return;
    size_t k = snprintf(cabeza, sizeof cabeza, "%c %zu\n", que, n);
    g->va = pedir(g->va, g->nva + k + n);
    memcpy(g->va + g->nva, cabeza, k);
    memcpy(g->va + g->nva + k, s, n);
    g->nva += k + n;
    g->dichos++;
}
static void decir_de(Pestana *p, char que, int elem, const char *resto) {
    char *b = 0;
    if (!p->js || !p->js->pid || asprintf(&b, "%d\n%s", elem, resto) < 0) return;
    decir(p, que, b, strlen(b));
    free(b);
}
static void callar(Pestana *p) {
    struct Guion *g = p->js;
    if (!g) return;
    if (g->pid) { kill(g->pid, SIGKILL); waitpid(g->pid, 0, 0); close(g->entra); close(g->sale); }
    free(g->va); free(g->viene); free(g->html); free(g->nuevo); free(g);
    p->js = 0;
}

// ---- Lo que piden una página o su JavaScript además de ella: hasta 6 descargas a la vez.

typedef struct Trabajo {
    struct Trabajo *sigue;
    Pestana *p;
    char que;                  // `i` imagen, `h` hoja de estilo, `g` guion, `f` lo que pide un guion
    int id;                    // la imagen, o el número que le puso el guion
    char *pedido, *sent, *b;
    size_t largo, n;
    pid_t baja, abre;          // la descarga y, si es una imagen, quien la decodifica
    int fd, fdc;
    bool propio;               // del mismo sitio que la página: lleva cookies
} Trabajo;
static Trabajo *trabajos;

static void soltar_trabajo(Trabajo *t_) {
    for (Trabajo **q = &trabajos; *q; q = &(*q)->sigue) if (*q == t_) { *q = t_->sigue; break; }
    if (t_->baja) { kill(t_->baja, SIGKILL); waitpid(t_->baja, 0, 0); close(t_->fd); close(t_->fdc); }
    if (t_->abre) { kill(t_->abre, SIGKILL); waitpid(t_->abre, 0, 0); }
    free(t_->pedido); free(t_->sent); free(t_->b); free(t_);
}
static size_t origen(const char *url) {  // el largo de `https://sitio:puerto`
    const char *s = strstr(url, "://");
    return s ? s + 3 - url + strcspn(s + 3, "/?#") : 0;
}
static bool mismo_origen(const char *a, const char *b) { return origen(a) && origen(a) == origen(b) && !strncasecmp(a, b, origen(a)); }

static void encargar(Pestana *p, char que, int id, char *pedido, size_t largo) {  // se queda con `pedido`
    Trabajo *n = pedir(0, sizeof *n), **q = &trabajos;
    *n = (Trabajo){.p = p, .que = que, .id = id, .pedido = pedido, .largo = largo, .propio = mismo_origen(pedido + 7, p->v[p->iv].url)};
    while (*q) q = &(*q)->sigue;
    *q = n;
}
static void soltar_puntos(Imagen *m);  // en terminal.c
static void soltar_pagina(Pestana *p) {  // lo que era de la página que se deja
    for (Trabajo *t_ = trabajos, *sigue; t_; t_ = sigue) { sigue = t_->sigue; if (t_->p == p) soltar_trabajo(t_); }
    callar(p);
    while (p->nimg) { Imagen *m = &p->img[--p->nimg]; free(m->url); soltar_puntos(m); if (m->t) soltar_textura(m->t); }
    while (p->nhojas) { Hoja *h = &p->hojas[--p->nhojas]; free(h->url); free(h->css); }
    memset(p->orden, -1, sizeof p->orden);
    memset(p->orden_hojas, -1, sizeof p->orden_hojas);
    p->espera = 0;
    p->puntos = 0;
    p->reacomodar = 0;
    if (tab[act] == p) { abierto = -1; if (!pregunta.firme) despreguntar(); if (ed.en == CAMPO) soltar_ed(); }
}

static void soltar_cosas(Pestana *p) {
    if (tab[act] == p) nzonas = 0;  // un clic que ya estaba en camino no cae en algo que ya no existe
    for (int i = 0; i < p->ncampos; i++) { free(p->campos[i].valor); free(p->campos[i].op); }
    free(p->cosas); free(p->enlaces); free(p->crudo); free(p->campos); free(p->forms); free(p->bloques);
    p->bloques = 0; p->nb = p->lienzo = 0; p->ancha = false;
    p->cosas = 0; p->enlaces = 0; p->crudo = 0; p->campos = 0; p->forms = 0;
    p->nc = p->ne = p->ncampos = p->nforms = 0;
}

// El tamaño de cada imagen, dos bytes por número: 0 y 0 si falta, 0 y 1 si no va a estar.
static void medidas(Pestana *p, unsigned char *d) {
    for (int i = 0; i < N(p->orden); i++) {
        Imagen *m = p->orden[i] < 0 ? 0 : &p->img[p->orden[i]];
        int w = m && m->es == LISTA ? m->w : 0, h = m && m->es == LISTA ? m->h : cfg[IMAGENES] == 2 || (m && m->es == PERDIDA);
        d[i * 4] = w; d[i * 4 + 1] = w >> 8; d[i * 4 + 2] = h; d[i * 4 + 3] = h >> 8;
    }
}
static void ubicar_imagen(Pestana *p, int lugar, const char *url) {
    int i = 0;
    if (lugar >= N(p->orden) || cfg[IMAGENES] == 2) return;
    while (i < p->nimg && strcmp(p->img[i].url, url)) i++;
    if (i == N(p->orden)) return;
    if (i == p->nimg) {
        p->img = pedir(p->img, ++p->nimg * sizeof *p->img);
        p->img[i] = (Imagen){.url = strdup(url)};
        char *pedido = 0;
        int n = asprintf(&pedido, "url = \"%s\"\n", url);
        if (n > 0) encargar(p, 'i', i, pedido, n);
    }
    p->orden[lugar] = i;
}

// Pide una hoja de estilo. Devuelve su lugar en `hojas`.
static int ubicar_hoja(Pestana *p, const char *url) {
    int i = 0;
    while (i < p->nhojas && strcmp(p->hojas[i].url, url)) i++;
    if (i < p->nhojas || i == 4 * HOJAS) return i < p->nhojas ? i : -1;
    p->hojas = pedir(p->hojas, ++p->nhojas * sizeof *p->hojas);
    p->hojas[i] = (Hoja){.url = strdup(url)};
    char *pedido = 0;
    int n = empieza(p->v[p->iv].url, "https") && !empieza(url, "https") ? 0 : asprintf(&pedido, "url = \"%s\"\n", url);
    if (n > 0) encargar(p, 'h', i, pedido, n); else p->hojas[i].lista = true;
    if (!p->espera) p->espera = SDL_GetTicks() + 3000;
    return i;
}
static bool faltan_hojas(Pestana *p) {
    for (int i = 0; i < p->nhojas; i++) if (!p->hojas[i].lista) return true;
    return false;
}

static Opcion *opcion(Campo *k, int i) { return i < k->nop ? &k->op[i] : 0; }
static const char *valor_de(Campo *k) { return k->tipo != 'o' ? k->valor : opcion(k, k->opcion) ? k->op[k->opcion].valor : ""; }
static void poner_valor(Campo *k, const char *v) { char *n = strdup(v); free(k->valor); k->valor = n; }

// Lo que el usuario puso en los campos sigue en ellos, y lo que estaba escribiendo también.
static void conservar_campos(Pestana *p, Campo *antes, int n, bool todo) {
    for (int i = 0; i < p->ncampos; i++) {
        Campo *k = &p->campos[i], *v = 0;
        for (int j = k->elem ? 0 : i; j < n && !v; j++) {
            if (antes[j].tipo == k->tipo && antes[j].elem == k->elem && !strcmp(antes[j].nombre, k->nombre)) v = &antes[j];
            if (!k->elem) break;
        }
        if (!v) continue;
        bool aqui_ = ed.en == CAMPO && p == tab[act] && ed.arg == v - antes && !ed.puesto;
        if (todo && k->tipo != 'h' && k->tipo != 's' && k->tipo != 'b') {
            poner_valor(k, v->valor);
            k->marcado = v->marcado; k->opcion = v->opcion;
        }
        if (!aqui_) continue;
        ed.arg = i; ed.puesto = true;
        if (strcmp(ed.s, k->valor)) { copiar(ed.s, sizeof ed.s, k->valor); ed.cur = strlen(ed.s); ed.todo = false; }
    }
    if (ed.en == CAMPO && p == tab[act] && !ed.puesto) soltar_ed();
    ed.puesto = false;
}

static void abrir(Pestana *p, const char *dir, int modo, bool es_busqueda);
static void llegar(Pestana *p, char *url, char *b, size_t n, int modo, bool casera);
static void nueva(const char *url, bool ver_ya);
static void mover_mouse(int x, int y);
static int zona_en(float x, float y);
