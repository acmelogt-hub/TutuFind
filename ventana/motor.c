// ---- WebKit, para lo que el núcleo no puede. Corre en bin/tutufind-webkit, un proceso para todas las pestañas, que
// arranca con la primera página que lo necesita. Dibuja en una memoria compartida; acá se copia a una textura.

#define FALTA "Esta página necesita WebKit: sudo pacman -S wpewebkit gst-plugins-base gst-plugins-good gst-plugins-bad gst-libav"
typedef struct { int ve, w, h, tw, th, de; float e; SDL_Texture *t; Uint32 cuadro; } Vidrio;  // `ve`, `w`, `h`: lo último que se le pidió; `de`: de qué pestaña es la textura
static struct {
    pid_t pid;
    Vidrio v[2];               // la vista dividida puede mostrar dos: 0 a la izquierda, 1 a la derecha
    int entra, sale, botones, foco, completa;  // `foco`: la que tiene el teclado, o -1; `completa`: la que ocupa toda la pantalla, o -1
    char *va, *viene, cursor[32], enlace[LARGO];
    size_t nva, nviene;
    bool listo, falta;
    int ajustes, arranque;     // `arranque`: los que solo valen al arrancar
    char *bloqueo;             // lo último que se le dijo de los anuncios
    const Uint8 *puntos;
    Pestana *apretada;         // donde se apretó el mouse, hasta que se suelte
    Campo menu;                // una lista de opciones abierta, y dónde
    int menu_de, ox, oy, ow, oh;
} wk;
static void wk_vaciar(void) {
    memset(&wk, 0, sizeof wk);
    for (int k = 0; k < 2; k++) wk.v[k].ve = wk.v[k].de = -1;
    wk.foco = wk.completa = wk.ajustes = -1;
}
#define MAX_WK (256u << 20)    // como TOPE en webkit.c

// Lo que se sabe de cada sitio, si el usuario cambió algo: ver sesion.c.
typedef struct { char *nombre; int zoom; char motor; bool con_anuncios; } Sitio;  // `motor`: n, w, o 0 si da igual
static Sitio *sitio_de(const char *url, bool crear);
static char *sitios_con_anuncios(void);
static void bajada_de_wk(int id, long long total, const char *nombre, const char *url);
static void bajada_wk_dice(int id, long long van, int como, const char *que);
static void contexto_de_wk(Pestana *p, float x, float y, bool editable, char *enlace, char *imagen, char *sel);
static void contaron(Pestana *p, int n);
static void wk_corto_bajadas(void);
static void despertar(Pestana *p);
static bool hay_contexto(void);
static int orden_de(SDL_Keysym q);

static void wk_decir(char que, const char *formato, ...) {
    char *s = 0, cabeza[40];
    va_list v;
    va_start(v, formato);
    int n = vasprintf(&s, formato, v);
    va_end(v);
    if (n < 0) return;
    if (wk.pid) {
        size_t k = snprintf(cabeza, sizeof cabeza, "%c %d\n", que, n);
        wk.va = pedir(wk.va, wk.nva + k + n);
        memcpy(wk.va + wk.nva, cabeza, k);
        memcpy(wk.va + wk.nva + k, s, n);
        wk.nva += k + n;
    }
    free(s);
}
static void wk_soltar_menu(void) { free(wk.menu.op); free(wk.menu.valor); wk.menu = (Campo){0}; sucio = true; }
static void completar(int num) {
    if (wk.completa == num) return;
    if ((wk.completa < 0) == (num < 0)) { wk.completa = num; return; }
    wk.completa = num;
    SDL_SetWindowFullscreen(win, num >= 0 ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    sucio = true;
}
static bool wk_prendido(void) { return !cfg[WEBKIT] && !en_terminal; }

// Se terminó: porque lo apagaron, porque falta o porque se cayó. Lo que él mostraba queda con un aviso, o pasa al núcleo.
static void wk_terminar(const char *por) {
    int como = 0;
    if (!wk.pid) return;
    kill(wk.pid, SIGTERM);
    waitpid(wk.pid, &como, 0);
    close(wk.entra); close(wk.sale);
    bool nunca = !wk.listo;
    wk_corto_bajadas();
    if (wk.puntos) munmap((void *)wk.puntos, 2ul * MAX_WK);
    for (int k = 0; k < 2; k++) if (wk.v[k].t) soltar_textura(wk.v[k].t);
    free(wk.va); free(wk.viene); free(wk.bloqueo);
    wk_soltar_menu();
    completar(-1);
    wk_vaciar();
    wk.falta = nunca;
    for (int i = 0; i < ntabs; i++) {
        Pestana *p = tab[i];
        if (!p->v[p->iv].wk) continue;
        p->wk_atras = p->wk_adelante = p->wk_carga = p->suena = false;
        p->agrandada = 0;
        if (p->dormida) continue;
        if (nunca) { p->fija = true; char *u = strdup(p->v[p->iv].url); abrir(p, u, REPETIR, false); free(u); }
        else copiar(p->error, sizeof p->error, por);
    }
    if (nunca) copiar(aviso, sizeof aviso, WIFEXITED(como) && WEXITSTATUS(como) == 127 ? FALTA : "WebKit no pudo arrancar; abrí la página con el núcleo.");
    sucio = true;
}
static char *wk_bloqueo(void) {  // «1» y los sitios donde no se bloquea, o «0»
    char *menos = sitios_con_anuncios(), *s = 0;
    if (cfg[ANUNCIOS] || asprintf(&s, "1%s", menos) < 0) s = strdup("0");
    free(menos);
    return s;
}
static int wk_de_arranque(void) { return cfg[CUENTAS] * 4 + cfg[MEMORIA]; }
static bool wk_arrancar(void) {
    char prog[PATH_MAX + 24], lista[PATH_MAX + 128], guarda[PATH_MAX + 24], cache[PATH_MAX + 24], *bloqueo;
    if (wk.pid) return true;
    snprintf(prog, sizeof prog, "%s/tutufind-webkit", aqui);
    snprintf(guarda, sizeof guarda, "%s/webkit", datos); snprintf(cache, sizeof cache, "%s/webkit/cache", datos);
    copiar(lista, sizeof lista, recurso("bloqueo.txt"));
    bloqueo = wk_bloqueo();
    char *argv[12] = {prog, "--memoria", (char *[]){"4096", "2048", "1024"}[cfg[MEMORIA]], "--anuncios", lista, *bloqueo == '1' ? bloqueo + 1 : "-"};
    if (cfg[CUENTAS]) { mkdir(guarda, 0700); argv[6] = "--recordar"; argv[7] = guarda; argv[8] = cache; }
    pid_t pid = lanzar(argv, &wk.entra, &wk.sale, -1, 0, false);
    if (pid < 0) { free(bloqueo); return false; }
    wk.pid = pid;
    wk.bloqueo = bloqueo;
    wk.arranque = wk_de_arranque();
    fcntl(wk.entra, F_SETFL, O_NONBLOCK); fcntl(wk.sale, F_SETFL, O_NONBLOCK);
    return true;
}

// ¿Es de un sitio de la lista, o de uno que cuelga de él?
static bool wk_sitio(const char *url) {
    char este[300], lista[LARGO], *resto = lista, *uno;
    Sitio *suyo = sitio_de(url, false);
    if (suyo && suyo->motor) return suyo->motor == 'w';
    sitio(este, sizeof este, url);
    copiar(lista, sizeof lista, sitios);
    while ((uno = strsep(&resto, ","))) {
        uno = recortar(uno);
        size_t n = strlen(uno), m = strlen(este);
        if (n && m >= n && !strcasecmp(este + m - n, uno) && (m == n || este[m - n - 1] == '.')) return true;
    }
    return false;
}
static void wk_abrir(Pestana *p, const char *url, int modo) {
    char *u = strdup(url);
    if (!wk_arrancar()) { copiar(aviso, sizeof aviso, "WebKit no pudo arrancar."); free(u); return; }
    frenar(p);
    if (p->iv >= 0 && p->v[p->iv].wk) modo = REPETIR;  // WebKit lleva su propio atrás y adelante
    else wk_decir('x', "%d", p->num);
    p->por_wk = true;
    llegar(p, u, 0, 0, modo, false);
    p->wk_atras = p->wk_adelante = p->suena = false;
    p->wk_carga = true;
    p->agrandada = 0;
    wk_decir('a', "%d %s", p->num, u);
    if (p->callada) wk_decir('q', "%d 1", p->num);
}
static Pestana *wk_de(int num) {
    for (int i = 0; i < ntabs; i++) if (tab[i]->num == num) return tab[i];
    return 0;
}

static void wk_oir(char que, char *s) {
    int n = 0, a, b, c, k = 0;
    char *resto = strchr(s, '\n');
    if (resto) *resto++ = 0;
    switch (que) {
    case 'm': {                // la memoria compartida: ya está listo
        int fd = open(s, O_RDONLY | O_CLOEXEC);
        void *m = fd < 0 ? MAP_FAILED : mmap(0, 2ul * MAX_WK, PROT_READ, MAP_SHARED, fd, 0);
        if (fd >= 0) close(fd);
        if (m == MAP_FAILED) { wk_terminar(""); return; }
        wk.puntos = m;
        wk.listo = true;
        break;
    }
    case 'c': {                // un cuadro: de qué lado, de qué pestaña, su tamaño y la parte que cambió
        int w, h, x0, y0, x1, y1;
        k = atoi(s);
        if (k < 0 || k > 1) return;
        wk_decir('l', "%d", k);
        Vidrio *v = &wk.v[k];
        if (!wk.puntos || sscanf(s, "%*d %d %d %d %d %d %d %d", &n, &w, &h, &x0, &y0, &x1, &y1) < 7) return;
        if (w < 1 || h < 1 || w > 16384 || h > 16384 || (size_t)w * h * 4 > MAX_WK || x0 < 0 || y0 < 0 || x1 <= x0 || y1 <= y0 || x1 > w || y1 > h) return;
        if (!v->t || v->tw != w || v->th != h) {
            if (v->t) soltar_textura(v->t);
            v->t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, v->tw = w, v->th = h);
            if (!v->t) return;
            SDL_SetTextureBlendMode(v->t, SDL_BLENDMODE_NONE);
            x0 = y0 = 0; x1 = w; y1 = h;
        }
        SDL_UpdateTexture(v->t, &(SDL_Rect){x0, y0, x1 - x0, y1 - y0}, wk.puntos + (size_t)k * MAX_WK + ((size_t)y0 * w + x0) * 4, w * 4);
        v->de = n;
        v->cuadro = SDL_GetTicks();
        break;
    }
    case 'u': {                // dónde está: atrás, adelante, cargando; la dirección y el título
        if (sscanf(s, "%d %d %d %d", &n, &a, &b, &c) < 4 || !resto) return;
        Pestana *p = wk_de(n);
        Visita *v = p ? &p->v[p->iv] : 0;
        char *titulo_ = strchr(resto, '\n');
        if (!v || !v->wk || !titulo_) return;
        *titulo_++ = 0;
        p->wk_atras = a; p->wk_adelante = b;
        if (c && !p->wk_carga) p->error[0] = 0, p->escrito = false;
        p->wk_carga = c;
        if (*resto && strlen(resto) < LARGO && strcmp(resto, v->url)) { free(v->url); v->url = strdup(resto); }
        copiar(p->titulo, sizeof p->titulo, *titulo_ ? titulo_ : sin_esquema(v->url));
        if (!c && *titulo_ && !p->error[0] && empieza(v->url, "http")) anotar(&historial, v->url, p->titulo);
        break;
    }
    case 'e': {
        Pestana *p = sscanf(s, "%d %n", &n, &k) == 1 ? wk_de(n) : 0;
        if (p && p->v[p->iv].wk) { copiar(p->error, sizeof p->error, resto && *resto ? resto : "WebKit no pudo abrir la página"); p->wk_carga = false; }
        break;
    }
    case 'a': if (resto) resto[-1] = ' '; copiar(aviso, sizeof aviso, s); for (char *q = aviso; *q; q++) if ((unsigned char)*q < 32) *q = ' '; break;
    case 'n': if (P()->v[P()->iv].wk) nueva(s, true); break;
    case 't': if (resto) resto[-1] = '\n'; SDL_SetClipboardText(s); break;
    case 'g': if (sscanf(s, "%d %n", &n, &k) == 1) { copiar(wk.cursor, sizeof wk.cursor, s + k); mover_mouse(rmx, rmy); } return;
    case 'h': if (sscanf(s, "%d %n", &n, &k) == 1) copiar(wk.enlace, sizeof wk.enlace, s + k); break;
    case 's':
        if (sscanf(s, "%d %d", &n, &a) < 2 || !en_pantalla(wk_de(n))) return;
        completar(a ? n : -1);
        wk_decir('s', "%d %d", n, a);
        break;
    case 'b': if (sscanf(s, "%d %d", &n, &a) == 2) contaron(wk_de(n), a); break;
    case 'w': { Pestana *p = sscanf(s, "%d %d", &n, &a) == 2 ? wk_de(n) : 0; if (p) p->suena = a; break; }
    case 'd': case 'p': {
        long long total = 0;
        char *mas = resto ? strchr(resto, '\n') : 0;
        if (sscanf(s, "%d %lld %d", &n, &total, &a) < 2 || !resto) return;
        if (mas) *mas++ = 0;
        if (que == 'd') bajada_de_wk(n, total, resto, mas ? mas : ""); else bajada_wk_dice(n, total, a, resto);
        break;
    }
    case 'M': {                // el botón derecho: enlace, imagen y lo seleccionado, un renglón cada uno
        float x, y;
        char *imagen = resto ? strchr(resto, '\n') : 0, *sel = 0;
        if (imagen) *imagen++ = 0, sel = strchr(imagen, '\n');
        if (!sel || sscanf(s, "%d %f %f %d", &n, &x, &y, &a) < 4) return;
        *sel++ = 0;
        if (en_pantalla(wk_de(n))) contexto_de_wk(wk_de(n), x, y, a, resto, imagen, sel);
        break;
    }
    case 'q': wk_soltar_menu(); break;
    case 'o':
        wk_soltar_menu();
        if (sscanf(s, "%d %d %d %d %d %d", &wk.menu_de, &wk.ox, &wk.oy, &wk.ow, &wk.oh, &wk.menu.opcion) < 6 || !resto) return;
        wk.menu.valor = strdup(resto);
        for (char *r = wk.menu.valor, *una; (una = strsep(&r, "\n"));) {
            wk.menu.op = pedir(wk.menu.op, (wk.menu.nop + 1) * sizeof *wk.menu.op);
            wk.menu.op[wk.menu.nop++] = (Opcion){una, *una ? una + 1 : una};
        }
        corrido = SDL_max(0, wk.menu.opcion - 4);
        break;
    }
    sucio = true;
}

static float zoom_del_sitio(Pestana *p) { Sitio *q = sitio_de(p->v[p->iv].url, false); return q ? q->zoom / 100.f : 1; }
static bool wk_se_ve(Pestana *p) { return p && p->iv >= 0 && p->v[p->iv].wk && !p->error[0] && !p->dormida; }
static Vidrio *wk_vidrio(Pestana *p) {  // donde está lo que dibujó de esa pestaña
    for (int k = 0; k < 2; k++) if (wk.v[k].t && wk.v[k].de == p->num && wk.v[k].ve == p->num) return &wk.v[k];
    return 0;
}

// En cada vuelta: le cuenta qué se ve, y escucha. Dice si hay que volver pronto.
static bool wk_atender(void) {
    if (!wk_prendido()) {
        wk_terminar("WebKit está apagado en tus ajustes");
        wk.falta = false;
    }
    if (wk.pid && wk.listo && wk.arranque != wk_de_arranque()) {  // estos ajustes solo valen al arrancar: que empiece de nuevo
        for (int i = 0; i < ntabs; i++) if (tab[i]->v[tab[i]->iv].wk) tab[i]->dormida = true;
        wk_terminar("");
        for (int i = 0; i < ntabs; i++) if (en_pantalla(tab[i])) despertar(tab[i]);
    }
    bool pronto = wk.pid;
    for (int i = 0; i < ntabs; i++) {
        Pestana *p = tab[i];
        bool falta = false;
        for (Trabajo *t_ = trabajos; t_; t_ = t_->sigue) falta |= t_->p == p;
        if (p->vacia && !falta && SDL_GetTicks() >= p->vacia) p->a_webkit = true;
        if (p->a_webkit) { p->a_webkit = false; p->vacia = 0; wk_abrir(p, p->v[p->iv].url, REPETIR); }
        pronto |= p->vacia > 0;
    }
    if (!wk.pid) return pronto;
    if (wk.listo) {
        int ajustes = (!cfg[JAVASCRIPT]) | (cfg[IMAGENES] != 2) << 1 | oscuro << 2, antes = wk.foco;
        bool movida = false;  // pasó a la otra mitad: WebKit le sacó el teclado
        if (ajustes != wk.ajustes) wk_decir('c', "%d%d%d", ajustes & 1, ajustes >> 1 & 1, ajustes >> 2);
        wk.ajustes = ajustes;
        char *bloqueo = wk_bloqueo();
        if (strcmp(bloqueo, wk.bloqueo)) { wk_decir('n', "%s", bloqueo); free(wk.bloqueo); wk.bloqueo = bloqueo; } else free(bloqueo);
        if (wk.completa >= 0 && (!en_pantalla(wk_de(wk.completa)) || !wk_se_ve(wk_de(wk.completa)))) completar(-1);
        for (int k = 0; k < 2; k++) {
            Pestana *p = en_lado(k);
            Vidrio *v = &wk.v[k];
            int ve = wk_se_ve(p) && (wk.completa < 0 || wk.completa == p->num) ? p->num : -1;
            Caja c = ve < 0 ? (Caja){0} : panel_de(p);
            int w = c.w, h = c.h;
            if (ve != v->ve || (ve >= 0 && (w != v->w || h != v->h || EV != v->e))) wk_decir('v', "%d %d %d %d %g", k, ve, w, h, EV);
            movida |= ve != v->ve && ve >= 0 && ve == antes;
            if (ve != v->ve) { if (wk.menu_de == v->ve) wk_soltar_menu(); wk.enlace[0] = wk.cursor[0] = 0; wk.botones = 0; wk.apretada = 0; }
            v->ve = ve; v->w = w; v->h = h; v->e = EV;
            if (ve >= 0 && p->agrandada != zoom_del_sitio(p)) {
                p->agrandada = zoom_del_sitio(p);
                wk_decir('e', "%d %g", p->num, p->agrandada);
            }
        }
        wk.foco = wk_se_ve(P()) && !ed.en && !menu && !hay_contexto() && SDL_GetWindowFlags(win) & SDL_WINDOW_INPUT_FOCUS ? P()->num : -1;
        if (antes != wk.foco && antes >= 0) wk_decir('f', "%d 0", antes);
        if ((antes != wk.foco || movida) && wk.foco >= 0) wk_decir('f', "%d 1", wk.foco);
    }
    ssize_t k;
    while (wk.nva && (k = write(wk.entra, wk.va, wk.nva)) > 0) memmove(wk.va, wk.va + k, wk.nva -= k);
    for (;;) {
        wk.viene = pedir(wk.viene, wk.nviene + 65537);
        k = read(wk.sale, wk.viene + wk.nviene, 65536);
        if (k < 0 && errno == EINTR) continue;
        if (k < 0 && errno == EAGAIN) break;
        if (k <= 0 || wk.nviene > MAX_BAJADA) { wk_terminar("WebKit se cerró"); return true; }
        wk.nviene += k;
        char *fin;
        size_t n;
        while (wk.pid && (fin = memchr(wk.viene, '\n', SDL_min(wk.nviene, 32))) && (n = strtoul(wk.viene + 1, 0, 10)) <= wk.nviene - (fin + 1 - wk.viene)) {
            char *s = strndup(fin + 1, n), que = wk.viene[0];
            wk.nviene -= fin + 1 + n - wk.viene;
            memmove(wk.viene, fin + 1 + n, wk.nviene);
            wk_oir(que, s);
            free(s);
        }
        if (!wk.pid) return true;
    }
    return true;
}

// ---- el mouse y las teclas, cuando son de la página

static int wk_modos(void) {
    SDL_Keymod m = SDL_GetModState();
    return (m & KMOD_CTRL ? 1 : 0) | (m & KMOD_SHIFT ? 2 : 0) | (m & KMOD_LALT ? 4 : 0) | (m & KMOD_GUI ? 8 : 0) | wk.botones << 4;
}
static Pestana *wk_mouse(void) {  // la página que está bajo el mouse, si no la tapa algo de TutuFind
    if (wk.botones && wk.apretada) return wk.apretada;
    if (menu || wk.menu.nop || hay_contexto()) return 0;
    for (int k = 0; k < 2; k++) {
        Pestana *p = en_lado(k);
        if (!wk_se_ve(p) || wk.v[k].ve != p->num) continue;
        if (wk.completa >= 0 || (en_caja(panel_de(p), rmx, rmy) && zona_en(rmx, rmy) < 0)) return p;
    }
    return 0;
}
static void wk_raton(Pestana *p, char que, int boton, float dx, float dy) {
    Caja c = panel_de(p);
    wk_decir('m', "%d %c %g %g %d %d %g %g", p->num, que, rmx - c.x, rmy - c.y, boton, wk_modos(), dx, dy);
}
static void wk_cursor(void) {
    static const struct { const char *css; SDL_SystemCursor c; } C_[] = {{"pointer", SDL_SYSTEM_CURSOR_HAND}, {"text", SDL_SYSTEM_CURSOR_IBEAM},
        {"wait", SDL_SYSTEM_CURSOR_WAIT}, {"progress", SDL_SYSTEM_CURSOR_WAITARROW}, {"crosshair", SDL_SYSTEM_CURSOR_CROSSHAIR}, {"not-allowed", SDL_SYSTEM_CURSOR_NO},
        {"move", SDL_SYSTEM_CURSOR_SIZEALL}, {"grab", SDL_SYSTEM_CURSOR_SIZEALL}, {"grabbing", SDL_SYSTEM_CURSOR_SIZEALL}, {"ew-resize", SDL_SYSTEM_CURSOR_SIZEWE},
        {"col-resize", SDL_SYSTEM_CURSOR_SIZEWE}, {"ns-resize", SDL_SYSTEM_CURSOR_SIZENS}, {"row-resize", SDL_SYSTEM_CURSOR_SIZENS}, {"", SDL_SYSTEM_CURSOR_ARROW}};
    static SDL_Cursor *hechos[N(C_)];
    int i = 0;
    while (i < N(C_) - 1 && strcmp(wk.cursor, C_[i].css)) i++;
    if (!hechos[i]) hechos[i] = SDL_CreateSystemCursor(C_[i].c);
    SDL_SetCursor(hechos[i]);
    SDL_ShowCursor(strcmp(wk.cursor, "none") ? SDL_ENABLE : SDL_DISABLE);
}

// Una tecla con letra espera su texto (así andan los acentos y las tildes muertas); las demás van enseguida.
static Uint32 apretadas[SDL_NUM_SCANCODES];  // qué se mandó con cada tecla
static SDL_Scancode por_escribir;
static void wk_mandar_tecla(bool baja, Uint32 simbolo, SDL_Scancode c) {
    static const Uint8 LINUX[] = {0, 0, 0, 0, 30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44, 2, 3, 4, 5, 6, 7, 8, 9,
        10, 11, 28, 1, 14, 15, 57, 12, 13, 26, 27, 43, 43, 39, 40, 41, 51, 52, 53, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 87, 88, 99, 70, 119, 110, 102, 104,
        111, 107, 109, 106, 105, 108, 103, 69, 98, 55, 74, 78, 96, 79, 80, 81, 75, 76, 77, 71, 72, 73, 82, 83, 86, 127};
    static const Uint8 MODOS[] = {29, 42, 56, 125, 97, 54, 100, 126};
    int codigo = c >= SDL_SCANCODE_LCTRL && c <= SDL_SCANCODE_RGUI ? MODOS[c - SDL_SCANCODE_LCTRL] : c < N(LINUX) ? LINUX[c] : 0;
    wk_decir('k', "%d %d %u %d %d", P()->num, baja, simbolo, codigo ? codigo + 8 : 0, wk_modos());
}
static Uint32 wk_simbolo(SDL_Keycode k) {  // el de X11, con el bit más alto; o la letra
    static const struct { SDL_Keycode k; Uint16 x; } S[] = {{SDLK_BACKSPACE, 0xff08}, {SDLK_TAB, 0xff09}, {SDLK_RETURN, 0xff0d}, {SDLK_ESCAPE, 0xff1b}, {SDLK_DELETE, 0xffff},
        {SDLK_HOME, 0xff50}, {SDLK_LEFT, 0xff51}, {SDLK_UP, 0xff52}, {SDLK_RIGHT, 0xff53}, {SDLK_DOWN, 0xff54}, {SDLK_PAGEUP, 0xff55}, {SDLK_PAGEDOWN, 0xff56}, {SDLK_END, 0xff57},
        {SDLK_INSERT, 0xff63}, {SDLK_KP_ENTER, 0xff8d}, {SDLK_LSHIFT, 0xffe1}, {SDLK_RSHIFT, 0xffe2}, {SDLK_LCTRL, 0xffe3}, {SDLK_RCTRL, 0xffe4}, {SDLK_LALT, 0xffe9}, {SDLK_RALT, 0xffea},
        {SDLK_LGUI, 0xffeb}, {SDLK_RGUI, 0xffec}};
    if (k == SDLK_TAB && SDL_GetModState() & KMOD_SHIFT) return 1u << 31 | 0xfe20;
    for (int i = 0; i < N(S); i++) if (S[i].k == k) return 1u << 31 | S[i].x;
    if (k >= SDLK_F1 && k <= SDLK_F12) return 1u << 31 | (0xffbe + (k - SDLK_F1));
    if (k & SDLK_SCANCODE_MASK) return 0;
    return SDL_GetModState() & KMOD_SHIFT && k >= 'a' && k <= 'z' ? k - 32 : k;
}
// Dice si la tecla fue para la página. Las de TutuFind (Ctrl+T, Ctrl+L y las demás) siguen siendo de TutuFind.
static bool wk_tecla(SDL_Keysym q, bool baja) {
    if (!baja) {
        if (apretadas[q.scancode]) wk_mandar_tecla(false, apretadas[q.scancode], q.scancode);
        apretadas[q.scancode] = 0;
        if (por_escribir == q.scancode) por_escribir = 0;
        return false;
    }
    if (wk.foco < 0 || ed.en || menu || hay_contexto() || wk.menu.nop || (pregunta.f && q.sym == SDLK_ESCAPE)) return false;
    bool ctrl = q.mod & KMOD_CTRL, alt = q.mod & KMOD_LALT;
    if (orden_de(q) >= 0) return false;
    Uint32 s = wk_simbolo(q.sym);
    por_escribir = 0;
    if (ctrl && q.sym == SDLK_v) P()->escrito = true;
    if (ctrl && q.sym == SDLK_v) { char *c = SDL_GetClipboardText(); if (c) wk_decir('p', "%s", c); SDL_free(c); }
    if (!s || (!(s >> 31) && !ctrl && !alt)) { por_escribir = q.scancode; return true; }
    wk_mandar_tecla(true, apretadas[q.scancode] = s, q.scancode);
    return true;
}
static bool wk_texto(const char *s) {
    if (wk.foco < 0 || ed.en || menu || hay_contexto()) return false;
    if (wk.menu.nop) return true;
    if (*s != ' ') P()->escrito = true;  // para no dormirla y perder lo escrito
    while (*s) {
        Uint32 u = (Uint8)*s++;
        int mas = u >= 0xF0 ? 3 : u >= 0xE0 ? 2 : u >= 0xC0 ? 1 : 0;
        if (mas) u &= 0x3F >> mas;
        while (mas-- && *s) u = u << 6 | (*s++ & 0x3F);
        SDL_Scancode c = por_escribir;
        wk_mandar_tecla(true, u, c);
        if (c) apretadas[c] = u; else wk_mandar_tecla(false, u, 0);
        por_escribir = 0;
    }
    return true;
}

static void a_opcion_wk(int o) { wk_soltar_menu(); wk_decir('o', "%d", o); }
static void a_cerrar_opcion_wk(int nada) { (void)nada; a_opcion_wk(-1); }

// Ctrl+E y el menú: la misma página con el otro motor.
static void cambiar_motor(int nada) {
    (void)nada;
    menu = false;
    Pestana *p = P();
    sucio = true;
    if (!empieza(V()->url, "http")) return;
    if (!wk_prendido()) { copiar(aviso, sizeof aviso, "WebKit está apagado: se prende en Ajustes, o con «webkit = Sí» en tutufind.conf."); return; }
    char *u = strdup(V()->url);
    if (V()->wk) { p->fija = true; abrir(p, u, REPETIR, false); } else { wk.falta = p->lectura = false; wk_abrir(p, u, REPETIR); }
    free(u);
}
