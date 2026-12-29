// ---------------------------------------------------------------- lo que se recuerda: sitios, pestañas y marcadores

// ---- lo que el usuario eligió para cada sitio: datos/sitios, un renglón por sitio

static Sitio *lista_sitios;
static int nsitios;

static void leer_sitios(void) {
    char r[PATH_MAX + 32], *b, *resto, *linea, nombre[300], motor;
    snprintf(r, sizeof r, "%s/sitios", datos);
    b = resto = leer_archivo(r, 0, 1 << 20);
    while (b && (linea = strsep(&resto, "\n"))) {
        int zoom, anuncios;
        if (sscanf(linea, "%299s %d %c %d", nombre, &zoom, &motor, &anuncios) < 4 || zoom < 30 || zoom > 500) continue;
        lista_sitios = pedir(lista_sitios, (nsitios + 1) * sizeof *lista_sitios);
        lista_sitios[nsitios++] = (Sitio){strdup(nombre), zoom, strchr("nw", motor) ? motor : 0, anuncios};
    }
    free(b);
}
static void guardar_sitios(void) {
    char r[PATH_MAX + 32], *b = 0;
    size_t n = 0;
    FILE *f = open_memstream(&b, &n);
    if (!f) return;
    for (int i = 0; i < nsitios; i++) {
        Sitio *q = &lista_sitios[i];
        if (q->zoom != 100 || q->motor || q->con_anuncios) fprintf(f, "%s %d %c %d\n", q->nombre, q->zoom, q->motor ? q->motor : '-', q->con_anuncios);
    }
    fclose(f);
    snprintf(r, sizeof r, "%s/sitios", datos);
    escribir_archivo(r, b);
    free(b);
}
static Sitio *sitio_de(const char *url, bool crear) {
    char s[300];
    if (!url || !empieza(url, "http")) return 0;
    sitio(s, sizeof s, url);
    for (int i = 0; i < nsitios; i++) if (!strcasecmp(lista_sitios[i].nombre, s)) return &lista_sitios[i];
    if (!crear || !*s || strpbrk(s, " \t")) return 0;
    lista_sitios = pedir(lista_sitios, (nsitios + 1) * sizeof *lista_sitios);
    lista_sitios[nsitios] = (Sitio){strdup(s), 100, 0, false};
    return &lista_sitios[nsitios++];
}
static char *sitios_con_anuncios(void) {
    char *b = 0;
    size_t n = 0;
    FILE *f = open_memstream(&b, &n);
    if (!f) return strdup("");
    for (int i = 0, van = 0; i < nsitios; i++) if (lista_sitios[i].con_anuncios) fprintf(f, "%s%s", van++ ? " " : "", lista_sitios[i].nombre);
    fclose(f);
    return b;
}

static void a_zoom(int d) {  // 1 agranda, -1 achica, 0 vuelve al 100 %
    static const int PASOS[] = {30, 50, 67, 80, 90, 100, 110, 125, 150, 175, 200, 250, 300, 400, 500};
    Sitio *q = sitio_de(V()->url, true);
    if (!q) { copiar(aviso, sizeof aviso, "El zoom es para las páginas de internet."); return; }
    int i = 0;
    while (i < N(PASOS) - 1 && PASOS[i] < q->zoom) i++;
    q->zoom = d ? PASOS[SDL_clamp(i + d, 0, N(PASOS) - 1)] : 100;
    snprintf(aviso, sizeof aviso, "Zoom: %d %%", q->zoom);
    guardar_sitios();
    sucio = true;
}
static void a_anuncios(int nada) {
    (void)nada;
    Sitio *q = sitio_de(V()->url, true);
    if (!q) return;
    q->con_anuncios = !q->con_anuncios;
    guardar_sitios();
    snprintf(aviso, sizeof aviso, q->con_anuncios ? "Ya no bloqueo anuncios en %s. Recargá para verlo." : "Bloqueo los anuncios en %s. Recargá para verlo.", q->nombre);
}
static void a_motor_siempre(int nada) {
    (void)nada;
    Sitio *q = sitio_de(V()->url, true);
    if (!q) return;
    char este = V()->wk ? 'w' : 'n';
    q->motor = q->motor == este ? 0 : este;
    guardar_sitios();
    snprintf(aviso, sizeof aviso, !q->motor ? "%s se abre como siempre." : este == 'w' ? "%s se va a abrir siempre con WebKit." : "%s se va a abrir siempre con el núcleo.", q->nombre);
}
static void a_lectura(int nada) {  // la página con el diseño de TutuFind, sin el del sitio
    (void)nada;
    Pestana *p = P();
    if (!empieza(V()->url, "http") && !empieza(V()->url, "file")) return;
    p->lectura = !p->lectura;
    if (p->lectura && V()->wk) { char *u = strdup(V()->url); p->fija = true; abrir(p, u, REPETIR, false); free(u); }
    else acomodar(p, true);
    copiar(aviso, sizeof aviso, p->lectura ? "Modo lectura." : "Con el estilo del sitio.");
}

// ---- pestañas cerradas, fijadas y dormidas

typedef struct { char *url, titulo[256]; bool fijada; } Cerrada;
static Cerrada cerradas[25];
static int ncerradas;

static void olvidar_pestana(Pestana *p) {
    const char *url = p->volver ? p->volver : p->iv >= 0 ? p->v[p->iv].url : 0;
    if (!url || !strcmp(url, "tutu://inicio") || !strcmp(url, "tutu://blanco") || p->v[p->iv].envio) return;
    if (ncerradas == N(cerradas)) { free(cerradas[0].url); memmove(cerradas, cerradas + 1, --ncerradas * sizeof *cerradas); }
    Cerrada *q = &cerradas[ncerradas++];
    q->url = strdup(url); q->fijada = p->fijada;
    copiar(q->titulo, sizeof q->titulo, p->titulo);
}
static void ordenar_fijadas(void) {  // las fijadas van primero, sin cambiar el orden
    Pestana *esta = P(), *orden[N(tab)];
    int n = 0;
    for (int vuelta = 1; vuelta >= 0; vuelta--) for (int i = 0; i < ntabs; i++) if (tab[i]->fijada == vuelta) orden[n++] = tab[i];
    memcpy(tab, orden, n * sizeof *tab);
    for (int i = 0; i < ntabs; i++) if (tab[i] == esta) act = i;
}
static void a_reabrir(int nada) {
    (void)nada;
    if (!ncerradas) { copiar(aviso, sizeof aviso, "No hay pestañas cerradas para reabrir."); return; }
    if (ntabs == N(tab)) return;
    Cerrada q = cerradas[--ncerradas];
    nueva(q.url, true);
    P()->fijada = q.fijada;
    if (q.fijada) ordenar_fijadas();
    free(q.url);
}
static void a_fijar(int i) {
    Pestana *p = i < 0 ? P() : tab[i];
    p->fijada = !p->fijada;
    ordenar_fijadas();
    sucio = true;
}
static void a_callar(int i) {
    Pestana *p = i < 0 ? P() : tab[i];
    if (!p->v[p->iv].wk) return;
    p->callada = !p->callada;
    wk_decir('q', "%d %d", p->num, p->callada);
    sucio = true;
}

static void despertar(Pestana *p) {
    Visita *v = &p->v[p->iv];
    if (!p->dormida) return;
    p->dormida = false;
    p->vista = SDL_GetTicks();
    if (v->wk && wk_prendido()) { char *u = strdup(v->url); wk_abrir(p, u, REPETIR); free(u); }
    else if (v->datos || empieza(v->url, "tutu://")) { arrancar_guion(p); acomodar(p, false); }
    else {
        char *u = v->url;
        free(p->volver);
        p->volver = strdup(u);
        v->url = strdup("tutu://blanco");  // hasta que llegue
        v->wk = false;
        abrir(p, u, REPETIR, false);
        free(u);
    }
}
static void dormir(void) {  // cada tanto: las que nadie mira sueltan su memoria
    static Uint32 mirado;
    static const Uint32 MINUTOS[] = {30, 10, 120, 0};
    Uint32 ya = SDL_GetTicks(), tope_ = MINUTOS[cfg[DORMIR]] * 60000;
#ifdef PRUEBA
    if (getenv("TUTUFIND_DORMIR")) tope_ = atoi(getenv("TUTUFIND_DORMIR"));
#endif
    if (ya - mirado < 1000) return;
    mirado = ya;
    for (int i = 0; i < ntabs; i++) {
        Pestana *p = tab[i];
        if (en_pantalla(p)) p->vista = ya;
        if (!tope_ || en_pantalla(p) || p->dormida || p->fijada || p->suena || p->wk_carga || p->escrito || p->pid || ya - p->vista < tope_) continue;
        if (p->v[p->iv].wk) { wk_decir('x', "%d", p->num); p->wk_atras = p->wk_adelante = false; p->agrandada = 0; }
        else if (p->puntos > 4u << 20 || (p->js && p->js->pid)) { soltar_pagina(p); soltar_cosas(p); }
        else continue;
        p->dormida = true;
        sucio = true;
    }
}

// ---- la sesión: datos/sesion, solo si el usuario lo eligió

static char *sesion_escrita;
static void guardar_sesion(bool ya) {
    static Uint32 mirado;
    char r[PATH_MAX + 32], *b = 0;
    size_t n = 0;
    if (!ya && SDL_GetTicks() - mirado < 3000) return;
    mirado = SDL_GetTicks();
    snprintf(r, sizeof r, "%s/sesion", datos);
    if (!cfg[ABRIR]) { if (!sesion_escrita || *sesion_escrita) unlink(r); free(sesion_escrita); sesion_escrita = strdup(""); return; }
    FILE *f = open_memstream(&b, &n);
    if (!f) return;
    for (int i = 0; i < ntabs; i++) {
        Pestana *p = tab[i];
        Visita *v = &p->v[p->iv];
        const char *url = p->volver ? p->volver : v->url;
        if ((cfg[ABRIR] == 2 && !p->fijada) || v->envio || !strcmp(url, "tutu://blanco") || (!strcmp(url, "tutu://inicio") && !p->fijada)) continue;
        fprintf(f, "%c%c\t%s\t%s\n", p->fijada ? 'F' : '-', i == act ? '*' : '-', url, p->titulo);
    }
    fclose(f);
    if (sesion_escrita && !strcmp(sesion_escrita, b)) { free(b); return; }
    escribir_archivo(r, b);
    free(sesion_escrita);
    sesion_escrita = b;
}
static bool recuperar_sesion(void) {  // vuelven dormidas: cada una se carga cuando se la mira
    char r[PATH_MAX + 32], *b, *resto, *linea;
    int cual = -1;
    if (!cfg[ABRIR]) return false;
    snprintf(r, sizeof r, "%s/sesion", datos);
    b = resto = leer_archivo(r, 0, 4 << 20);
    while (b && (linea = strsep(&resto, "\n")) && ntabs < N(tab) - 1) {
        char *url = strchr(linea, '\t'), *titulo_ = url ? strchr(url + 1, '\t') : 0;
        if (!titulo_ || url - linea != 2) continue;
        *url++ = 0; *titulo_++ = 0;
        if (!empieza(url, "http") && !empieza(url, "file://") && !empieza(url, "tutu://")) continue;
        if (linea[1] == '*') cual = ntabs;
        Pestana *p = tab[ntabs] = pedir(0, sizeof *p);
        *p = (Pestana){.nv = 1, .num = ntabs, .fijada = linea[0] == 'F', .dormida = true};
        p->v[0].url = strdup(url);
        copiar(p->titulo, sizeof p->titulo, titulo_);
        memset(p->orden, -1, sizeof p->orden); memset(p->orden_hojas, -1, sizeof p->orden_hojas);
        ntabs++;
    }
    free(b);
    if (ntabs && cual < 0) cual = 0;
    if (ntabs) { act = cual; ver(cual); }
    return ntabs;
}

// ---- marcadores: traer y llevar, en el HTML que usan todos los navegadores

static void sin_entidades(char *s) {  // solo las que aparecen en estos archivos
    static const struct { const char *de; char a; } E_[] = {{"&amp;", '&'}, {"&lt;", '<'}, {"&gt;", '>'}, {"&quot;", '"'}, {"&#39;", '\''}};
    char *d = s;
    while (*s) {
        int i = 0;
        while (i < N(E_) && !empieza(s, E_[i].de)) i++;
        if (i < N(E_)) { *d++ = E_[i].a; s += strlen(E_[i].de); } else { *d++ = (unsigned char)*s < 32 ? ' ' : *s; s++; }
    }
    *d = 0;
}
static void importar_marcadores(const char *ruta) {
    char *b = leer_archivo(ruta, 0, 32 << 20), *s = b;
    int nuevos = 0, repetidos = 0;
    if (!b) { snprintf(aviso, sizeof aviso, "No pude leer %.300s", ruta); return; }
    while ((s = strcasestr(s, "<a "))) {
        char *cierra = strchr(s, '>'), *href = strcasestr(s, "href=\""), *fin = cierra ? strcasestr(cierra, "</a>") : 0;
        if (!cierra || !fin) break;
        s = fin + 4;
        if (!href || href > cierra) continue;
        href += 6;
        size_t n = strcspn(href, "\"");
        char *url = strndup(href, n), *titulo_ = strndup(cierra + 1, fin - cierra - 1);
        sin_entidades(url); sin_entidades(titulo_);
        if ((empieza(url, "http://") || empieza(url, "https://")) && strlen(url) < LARGO && !strpbrk(url, " \"")) {
            if (buscar_lugar(&marcadores, url) >= 0) repetidos++;
            else {
                marcadores.l = pedir(marcadores.l, (marcadores.n + 1) * sizeof *marcadores.l);
                marcadores.l[marcadores.n++] = (Lugar){strdup(url), strdup(*titulo_ ? titulo_ : sin_esquema(url))};
                nuevos++;
            }
        }
        free(url); free(titulo_);
    }
    free(b);
    if (nuevos) guardar_lista(&marcadores);
    snprintf(aviso, sizeof aviso, nuevos || repetidos ? "Marcadores nuevos: %d. Ya estaban: %d." : "En ese archivo no hay marcadores.", nuevos, repetidos);
    sucio = true;
}
static void en_html(FILE *f, const char *s) {
    for (; *s; s++) *s == '&' ? fputs("&amp;", f) : *s == '<' ? fputs("&lt;", f) : *s == '>' ? fputs("&gt;", f) : *s == '"' ? fputs("&quot;", f) : fputc(*s, f);
}
static FILE *crear_en_descargas(const char *nombre, char *ruta, size_t n);
static void a_exportar(int nada) {
    (void)nada;
    char ruta[PATH_MAX];
    if (!marcadores.n) { copiar(aviso, sizeof aviso, "Todavía no hay marcadores para llevar."); return; }
    FILE *f = crear_en_descargas("marcadores-tutufind.html", ruta, sizeof ruta);
    if (!f) { copiar(aviso, sizeof aviso, "No pude crear el archivo en Descargas."); return; }
    fputs("<!DOCTYPE NETSCAPE-Bookmark-file-1>\n<META HTTP-EQUIV=\"Content-Type\" CONTENT=\"text/html; charset=UTF-8\">\n<TITLE>Marcadores</TITLE>\n<H1>Marcadores</H1>\n<DL><p>\n", f);
    for (int i = 0; i < marcadores.n; i++) {
        fputs("    <DT><A HREF=\"", f); en_html(f, marcadores.l[i].url); fputs("\">", f); en_html(f, marcadores.l[i].titulo); fputs("</A>\n", f);
    }
    fputs("</DL><p>\n", f);
    if (fclose(f)) copiar(aviso, sizeof aviso, "No pude terminar de escribir el archivo.");
    else snprintf(aviso, sizeof aviso, "Guardé %d marcadores en %.400s", marcadores.n, ruta);
}
static void a_importar(int nada) {
    (void)nada;
    ir_a("tutu://marcadores");
    escribir_en(RUTA, 0, "");
}

// ---- borrar

static void borrar_carpeta(const char *ruta, int hondo) {  // solo se llama con datos/webkit; no sigue enlaces
    DIR *d = hondo < 24 ? opendir(ruta) : 0;
    struct dirent *e;
    struct stat s;
    char r[PATH_MAX];
    while (d && (e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || snprintf(r, sizeof r, "%s/%s", ruta, e->d_name) >= N(r)) continue;
        if (!lstat(r, &s) && S_ISDIR(s.st_mode)) borrar_carpeta(r, hondo + 1); else unlink(r);
    }
    if (d) closedir(d);
    rmdir(ruta);
}
static void borrar_sitios(void) {
    char r[PATH_MAX + 16];
    for (int i = 0; i < ntabs; i++) if (tab[i]->v[tab[i]->iv].wk) tab[i]->dormida = true;
    wk_terminar("");
    wk.falta = false;
    snprintf(r, sizeof r, "%s/webkit", datos);
    borrar_carpeta(r, 0);
    free(cookies); cookies = 0;
    for (int i = 0; i < ntabs; i++) if (en_pantalla(tab[i])) despertar(tab[i]);
    copiar(aviso, sizeof aviso, "Borré las cookies y lo que guardaron los sitios.");
}
static void borrar_historial(void) {
    while (historial.n) sacar_lugar(&historial, historial.n - 1);
    guardar_lista(&historial);
    while (ncerradas) free(cerradas[--ncerradas].url);
    copiar(aviso, sizeof aviso, "Borré el historial.");
}
static void a_borrar(int que) {
    if (pregunta.f && pregunta.firme) return;
    copiar(pregunta.s, sizeof pregunta.s, que ? "¿Borro el historial? No se puede deshacer." : "¿Borro las sesiones iniciadas, las cookies y los datos de los sitios?");
    preguntar("Borrar", que ? borrar_historial : borrar_sitios, 0, false);
}
