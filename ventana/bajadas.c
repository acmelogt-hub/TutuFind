// ---------------------------------------------------------------- descargas

// Un archivo se baja solo si el usuario dice que sí, siempre a la carpeta de Descargas, sin pisar otro y sin abrirlo.
// Mientras baja se llama «nombre.parte». Las del núcleo las trae `--bajar`; las de WebKit las escribe él.
typedef struct {
    enum { PIDE, VIENE, LISTO, FALLO } es;
    char *nombre, *url, *datos, *sent;  // `datos`: ya está entera en la memoria
    char ruta[PATH_MAX], por[200];
    long long van, total;
    size_t n;
    int id, wk;                // `wk`: su número en WebKit, o 0
    pid_t pid;
    int fd, fdc, sale;
    bool casera;
} Bajada;
static Bajada *bajadas;
static int nbajadas, pide_id;  // `pide_id`: por cuál se está preguntando

static const char *carpeta_descargas(void) {
    static char r[PATH_MAX];
    char conf[PATH_MAX], *b, *s;
    const char *casa = getenv("HOME");
    if (*r) return r;
    const char *conf_ = getenv("XDG_CONFIG_HOME");
    if (conf_ && *conf_ == '/') snprintf(conf, sizeof conf, "%s/user-dirs.dirs", conf_);
    else snprintf(conf, sizeof conf, "%s/.config/user-dirs.dirs", casa ? casa : "");
    b = leer_archivo(conf, 0, 1 << 16);
    for (s = b; s && *s; s += strcspn(s, "\n"), s += *s == '\n') {
        static const char CLAVE[] = "XDG_DOWNLOAD_DIR=\"";
        s += strspn(s, " \t");
        if (!empieza(s, CLAVE)) continue;
        s += sizeof CLAVE - 1;
        int k = strcspn(s, "\"\n");
        if (empieza(s, "$HOME/")) snprintf(r, sizeof r, "%s/%.*s", casa ? casa : "/tmp", k - 6, s + 6);
        else if (*s == '/') snprintf(r, sizeof r, "%.*s", k, s);
    }
    free(b);
    if (!*r) snprintf(r, sizeof r, "%s/Descargas", casa ? casa : "/tmp");
    size_t n = strlen(r);
    while (n > 1 && r[n - 1] == '/') r[--n] = 0;
    mkdir(r, 0755);
    return r;
}
// Un nombre de internet: sin carpetas, sin signos raros, sin punto adelante y de largo razonable.
static void nombre_sano(char *d, size_t n, const char *s) {
    size_t k = 0;
    const char *barra = strrchr(s, '/');
    if (barra) s = barra + 1;
    while (*s == '.' || *s == ' ' || *s == '-') s++;
    for (; *s && k + 1 < SDL_min(n, 180); s++) d[k++] = (unsigned char)*s < 32 || *s == 127 || strchr("\\:*?\"<>|", *s) ? '_' : *s;
    while (k && ((d[k - 1] & 0xC0) == 0x80 || (unsigned char)d[k - 1] >= 0xC0) && *s) k--;  // no corta una letra al medio
    while (k && (d[k - 1] == ' ' || d[k - 1] == '.')) k--;
    d[k] = 0;
    // Los signos que dan vuelta el texto harían pasar un «.exe» por otra cosa.
    for (char *q; (q = strstr(d, "\u202E")) || (q = strstr(d, "\u202D")) || (q = strstr(d, "\u2066")) || (q = strstr(d, "\u2067"));) memmove(q, q + 3, strlen(q + 3) + 1);
    if (!*d) copiar(d, n, "descarga");
}
static bool ruta_libre(const char *nombre, char *ruta, size_t n) {
    const char *punto = strrchr(nombre, '.');
    int base = punto && punto != nombre ? punto - nombre : (int)strlen(nombre);
    char parte[PATH_MAX + 8];
    struct stat s;
    for (int i = 0; i < 1000; i++) {
        if (i) snprintf(ruta, n, "%s/%.*s (%d)%s", carpeta_descargas(), base, nombre, i, nombre + base);
        else snprintf(ruta, n, "%s/%s", carpeta_descargas(), nombre);
        snprintf(parte, sizeof parte, "%s.parte", ruta);
        if (lstat(ruta, &s) && lstat(parte, &s)) return true;
    }
    return false;
}
static FILE *crear_en_descargas(const char *nombre, char *ruta, size_t n) {
    int fd = ruta_libre(nombre, ruta, n) ? open(ruta, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644) : -1;
    return fd < 0 ? 0 : fdopen(fd, "wb");
}

static void tamano(char *d, size_t n, long long b) {
    if (b < 1000) snprintf(d, n, "%lld bytes", b);
    else if (b < 1000000) snprintf(d, n, "%lld kB", b / 1000);
    else snprintf(d, n, b < 100000000 ? "%.1f MB" : "%.0f MB", b / 1e6);
    for (char *s = d; *s; s++) if (*s == '.') *s = ',';
}
static Bajada *bajada_por(int id) { for (int i = 0; i < nbajadas; i++) if (bajadas[i].id == id) return &bajadas[i]; return 0; }
static Bajada *sumar_bajada(const char *nombre, const char *url, long long total) {
    static int ultima;
    char sano[256];
    int piden = 0;
    for (int i = 0; i < nbajadas; i++) piden += bajadas[i].es == PIDE;
    if (piden >= 20) return 0;  // una página no llena la pantalla de preguntas
    nombre_sano(sano, sizeof sano, nombre);
    bajadas = pedir(bajadas, (nbajadas + 1) * sizeof *bajadas);
    bajadas[nbajadas] = (Bajada){.id = ++ultima, .nombre = strdup(sano), .url = strdup(url), .total = total, .fd = -1, .fdc = -1, .sale = -1};
    sucio = true;
    return &bajadas[nbajadas++];
}
static void fallar_bajada(Bajada *q, const char *por) {
    char parte[PATH_MAX + 32];
    if (q->pid) { kill(q->pid, SIGKILL); waitpid(q->pid, 0, 0); close(q->fd); close(q->fdc); q->pid = 0; }
    if (q->sale >= 0) close(q->sale);
    q->sale = -1;
    if (q->es == VIENE) { snprintf(parte, sizeof parte, "%s.parte", q->ruta); unlink(parte); }
    if (q->es == VIENE && q->wk) { snprintf(parte + strlen(parte), sizeof parte - strlen(parte), ".wkdownload"); unlink(parte); }  // así la llama WebKit mientras baja
    q->es = FALLO;
    copiar(q->por, sizeof q->por, por);
    free(q->datos); q->datos = 0;
    sucio = true;
}
static void bajada_lista(Bajada *q) {
    char parte[PATH_MAX + 8];
    if (q->sale >= 0 && close(q->sale)) { q->sale = -1; fallar_bajada(q, "no se pudo escribir en el disco"); return; }
    q->sale = -1;
    snprintf(parte, sizeof parte, "%s.parte", q->ruta);
    if (renameat2(AT_FDCWD, parte, AT_FDCWD, q->ruta, RENAME_NOREPLACE) && (errno != EINVAL || rename(parte, q->ruta))) { fallar_bajada(q, "no se pudo guardar con su nombre"); return; }
    chmod(q->ruta, 0644);  // nunca queda como un programa
    q->es = LISTO;
    snprintf(aviso, sizeof aviso, "Listo: %.300s está en %.150s", strrchr(q->ruta, '/') + 1, strrchr(carpeta_descargas(), '/') + 1);
    sucio = true;
}

static void a_no_bajar(void) {
    Bajada *q = bajada_por(pide_id);
    if (!q || q->es != PIDE) return;
    if (q->wk) wk_decir('d', "%d ", q->wk);
    fallar_bajada(q, "no la quisiste");
}
static void a_bajar(void) {
    Bajada *q = bajada_por(pide_id);
    char parte[PATH_MAX + 8], *pedido = 0;
    if (!q || q->es != PIDE) return;
    if (!ruta_libre(q->nombre, q->ruta, sizeof q->ruta)) { fallar_bajada(q, "no hay lugar para otro archivo con ese nombre"); return; }
    snprintf(parte, sizeof parte, "%s.parte", q->ruta);
    if (q->wk) { q->es = VIENE; wk_decir('d', "%d %s", q->wk, parte); return; }
    if ((q->sale = open(parte, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644)) < 0) { fallar_bajada(q, "no se pudo crear el archivo"); return; }
    q->es = VIENE;
    if (q->datos) {
        bool bien = escribir(q->sale, q->datos, q->n);
        q->van = q->n;
        free(q->datos); q->datos = 0;
        if (bien) bajada_lista(q); else fallar_bajada(q, "no se pudo escribir en el disco");
        return;
    }
    int n = asprintf(&pedido, "url = \"%s\"\n", q->url);
    bool propio_ = false;
    for (int i = 0; i < ntabs; i++) propio_ |= mismo_origen(q->url, tab[i]->v[tab[i]->iv].url);
    q->sent = strdup(propio_ && cookies ? cookies : "");
    if (n < 0 || (q->pid = descargar(q->casera ? "d" : "dr", pedido, n, q->sent, &q->fd, &q->fdc)) < 0) { q->pid = 0; fallar_bajada(q, "no se pudo empezar"); }
    else { fcntl(q->fd, F_SETFL, O_NONBLOCK); fcntl(q->fdc, F_SETFL, O_NONBLOCK); fcntl(q->fd, F_SETPIPE_SZ, 1 << 20); }
    free(pedido);
}
static void a_cancelar_bajada(int id) {
    Bajada *q = bajada_por(id);
    if (!q || q->es != VIENE) return;
    if (q->wk) wk_decir('d', "%d ", q->wk);
    fallar_bajada(q, "la frenaste");
}

// En cada vuelta. Dice si hay alguna en marcha.
static bool atender_bajadas(void) {
    static char b[1 << 18];
    bool hay = false;
    if (pregunta.f != a_bajar) for (int i = 0; i < nbajadas && !pregunta.f; i++) {
        Bajada *q = &bajadas[i];
        char de[200], cuanto[40] = "";
        if (q->es != PIDE) continue;
        sitio(de, sizeof de, q->url);
        if (q->total > 0) { strcpy(cuanto, " · "); tamano(cuanto + 4, sizeof cuanto - 4, q->total); }
        snprintf(pregunta.s, sizeof pregunta.s, "¿Bajo %.150s%s, de %.120s?", q->nombre, cuanto, de);
        pide_id = q->id;
        preguntar("Bajar", a_bajar, a_no_bajar, true);
    }
    for (int i = 0; i < nbajadas; i++) {
        Bajada *q = &bajadas[i];
        hay |= q->es == VIENE;
        if (!q->pid) continue;
        ssize_t k;
        char largo[32];
        if (!q->total && (k = read(q->fdc, largo, sizeof largo - 1)) > 0) { largo[k] = 0; q->total = SDL_max(0, atoll(largo)); }
        long long antes = q->van;
        while ((k = read(q->fd, b, sizeof b)) > 0) {
            if (!escribir(q->sale, b, k)) { fallar_bajada(q, "no se pudo escribir en el disco"); break; }
            if ((q->van += k) - antes > 64 << 20) break;
        }
        if (q->van != antes && en_pantalla(P())) sucio = true;
        if (!q->pid || k > 0 || (k < 0 && (errno == EAGAIN || errno == EINTR))) continue;
        int como = 0;
        waitpid(q->pid, &como, 0);
        close(q->fd); close(q->fdc);
        q->pid = 0;
        if (WIFEXITED(como) && !WEXITSTATUS(como)) bajada_lista(q); else fallar_bajada(q, "se cortó");
    }
    return hay;
}
static void cerrar_bajadas(void) { for (int i = 0; i < nbajadas; i++) if (bajadas[i].es == VIENE) a_cancelar_bajada(bajadas[i].id); }

static void bajada_de_wk(int id, long long total, const char *nombre, const char *url) {
    Bajada *q = sumar_bajada(*nombre ? nombre : url, url, total);
    if (q) q->wk = id; else wk_decir('d', "%d ", id);
}
static void bajada_wk_dice(int id, long long van, int como, const char *que) {
    for (int i = 0; i < nbajadas; i++) {
        Bajada *q = &bajadas[i];
        if (q->wk != id || q->es != VIENE) continue;
        q->van = van;
        if (como == 1) bajada_lista(q); else if (como == 2) fallar_bajada(q, que);
    }
}
static void wk_corto_bajadas(void) { for (int i = 0; i < nbajadas; i++) if (bajadas[i].wk && bajadas[i].es <= VIENE) { fallar_bajada(&bajadas[i], "WebKit se cerró"); bajadas[i].wk = -1; } }

// Lo que llegó no es una página: una imagen se muestra, y lo demás se ofrece para guardar. Con `b` en 0, se lo quedó.
static bool es_un_archivo(Pestana *p, const char *pedida, char **b, size_t *n) {
    char *fin = *n < TOPE ? memrchr(*b, '\n', *n) : 0, *url = fin ? memrchr(*b, '\n', fin - *b) : 0, *hecha = 0;
    int codigo = 1, estado = 0, k = 0;
    (void)pedida;
    if (!url || sscanf(fin + 1, "%d %d %n", &codigo, &estado, &k) < 2 || !k || estado < 200 || estado > 299) return false;
    const char *clase = fin + 1 + k;
    if (codigo && codigo != 63) return false;
    if (!*clase || !strncasecmp(clase, "text/", 5) || strcasestr(clase, "html") || strcasestr(clase, "xml") || strcasestr(clase, "json")) return false;
    char *u = strndup(url + 1, fin - url - 1), nombre[256];
    if (strpbrk(u, "\"<>\n ") || !empieza(u, "http")) { free(u); return false; }
    char *corte_ = strpbrk(u + origen(u), "?#");
    snprintf(nombre, sizeof nombre, "%.*s", corte_ ? (int)SDL_min(corte_ - u - origen(u), 250) : 250, u + origen(u));
    if (!codigo && !strncasecmp(clase, "image/", 6)) {
        nombre_sano(nombre, sizeof nombre, nombre);
        size_t largo = 0;
        FILE *f = open_memstream(&hecha, &largo);
        if (f) {
            fputs("<title>", f); en_html(f, nombre); fputs("</title><p><img src=\"", f); en_html(f, u);
            fprintf(f, "\"></p>\n%s\n0 200 text/html", u);
            fclose(f);
            free(*b); *b = hecha; *n = largo;
        }
        free(u);
        return false;
    }
    Bajada *q = p->envio && codigo ? 0 : sumar_bajada(nombre, u, codigo ? 0 : url - *b);
    if (!q) copiar(aviso, sizeof aviso, "No pude bajar ese archivo.");
    else {
        q->casera = p->v[p->iv].casera;
        if (!codigo) { q->datos = *b; q->n = url - *b; *b = 0; }  // ya está entero
    }
    free(u);
    return true;
}

// ---- tutu://descargas

static void a_carpeta(int nada) {
    (void)nada;
    pid_t pid = fork();
    if (!pid) {
        if (fork()) _exit(0);  // para no dejarlo colgado de TutuFind
        close_range(3, ~0u, 0);
        execlp("xdg-open", "xdg-open", carpeta_descargas(), (char *)0);
        _exit(127);
    }
    if (pid > 0) waitpid(pid, 0, 0);
}
static void a_quitar_bajada(int id) {
    Bajada *q = bajada_por(id);
    if (!q || q->es <= VIENE) return;
    free(q->nombre); free(q->url); free(q->datos); free(q->sent);
    memmove(q, q + 1, (--nbajadas - (q - bajadas)) * sizeof *q);
}
// Una gota que se va llenando.
static void gota_llena(float cx, float cy, float lado, float f, Color c) {
    int i = textura("gota");
    int a = texturas[i].h * (1 - SDL_clamp(f, 0, 1));
    gota(cx, cy, lado, mezcla(t.fondo, c, .3f));
    if (a >= texturas[i].h) return;
    SDL_Rect s = {0, a, texturas[i].w, texturas[i].h - a};
    float k = lado / texturas[i].h;
    SDL_FRect d = {(cx - lado / 2) * E, (cy - lado / 2 + a * k) * E, lado * E, s.h * k * E};
    teñir(texturas[i].t, c);
    pegar(texturas[i].t, &s, &d);
}
static float parte_bajada(const Bajada *q) { return q->es == LISTO ? 1 : q->es != VIENE ? 0 : q->total > 0 ? SDL_min(1, (float)q->van / q->total) : .5f; }
static float descargas(void) {
    float w = SDL_min(W - 80, 860), x = SDL_floorf((W - w) / 2), y = 196 - desplaza;
    char s[400], a[40], b[40];
    titulo(x, y, "Descargas", 32, t.tinta);
    enlace(x + w - ancho("Abrir la carpeta", INTER, 14), y, "Abrir la carpeta", 14, a_carpeta, 0);
    if (!nbajadas) T(x, y + 48, "Acá va a aparecer lo que bajes. Antes de guardar algo, siempre te pregunto.", INTER, 17, t.gris);
    y += 64;
    for (int i = nbajadas - 1; i >= 0; i--, y += 64) {
        Bajada *q = &bajadas[i];
        const char *accion = q->es == VIENE ? "Frenar" : q->es > VIENE ? "Quitar de la lista" : "";
        float wa = ancho(accion, INTER, 13);
        gota_llena(x + 14, y - 2, 34, parte_bajada(q), q->es == FALLO ? t.gris : t.linea);
        cortar_texto(s, sizeof s, *q->ruta && q->es == LISTO ? strrchr(q->ruta, '/') + 1 : q->nombre, INTER, 16, w - 60 - wa);
        T(x + 44, y - 4, s, INTER, 16, q->es == FALLO ? t.gris : t.tinta);
        tamano(a, sizeof a, q->van); tamano(b, sizeof b, q->total);
        if (q->es == VIENE) snprintf(s, sizeof s, q->total > 0 ? "%s de %s" : "%s", a, b);
        else if (q->es == LISTO) snprintf(s, sizeof s, "%s · guardado", a);
        else snprintf(s, sizeof s, "%s", q->es == PIDE ? "esperando tu respuesta" : q->por);
        T(x + 44, y + 16, s, MONO, 13, t.gris);
        if (*accion) enlace(x + w - wa, y - 2, accion, 13, q->es == VIENE ? a_cancelar_bajada : a_quitar_bajada, q->id);
        R(x, y + 34, w, 1, t.regla);
    }
    return y + desplaza + 60;
}
