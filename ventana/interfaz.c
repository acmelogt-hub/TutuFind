// ---------------------------------------------------------------- la barra y lo que cuelga de ella

// Dibuja las gotas de una tira enteras: saltea las que tocarían el hueco de la pestaña activa.
static void goteo(const char *nombre, float x0, float x1, float y, float hueco0, float hueco1, float s, Color c) {
    static struct { char nombre[1024]; int n, a[256], b[256]; float px; } cache[8];
    static int turno;
    int k = 0, i = textura(nombre);
    float real = nombre[0] == '/' ? 1 : E > 1.01f ? 2 : 1;  // píxeles de la tira por píxel de diseño
    while (k < N(cache) && (strcmp(cache[k].nombre, nombre) || cache[k].px != real)) k++;
    if (k == N(cache)) {
        k = turno++ % N(cache);
        copiar(cache[k].nombre, sizeof cache[k].nombre, nombre);
        cache[k].px = real; cache[k].n = 0;
        char r[1100];
        snprintf(r, sizeof r, nombre[0] == '/' ? "%s" : "%s@%dx.png", nombre, (int)real);
        SDL_Surface *u = IMG_Load(nombre[0] == '/' ? r : recurso(r)), *v = u ? SDL_ConvertSurfaceFormat(u, SDL_PIXELFORMAT_ARGB8888, 0) : 0;
        for (int x = 0, en = 0; v && x <= v->w; x++) {
            bool hay = false;
            for (int f = 0; f < v->h && x < v->w; f++) hay |= ((Uint32 *)((char *)v->pixels + f * v->pitch))[x] >> 24 > 8;
            if (hay && !en && cache[k].n < 256) cache[k].a[cache[k].n] = x, en = 1;
            if (!hay && en) cache[k].b[cache[k].n++] = x, en = 0;
        }
        SDL_FreeSurface(u); SDL_FreeSurface(v);
    }
    teñir(texturas[i].t, nombre[0] == '/' ? BLANCO : c);
    for (int j = 0; j < cache[k].n; j++) {
        float a = x0 + cache[k].a[j] / real * s, b = x0 + cache[k].b[j] / real * s;
        if (b > x1 || (hueco1 > hueco0 && b > hueco0 - 2 && a < hueco1 + 2)) continue;
        SDL_Rect r = {cache[k].a[j], 0, cache[k].b[j] - cache[k].a[j], texturas[i].h};
        SDL_FRect d = {a * E, SDL_roundf(y * E), (b - a) * E, r.h / real * s * E};
        pegar(texturas[i].t, &r, &d);
    }
}

static void a_menu(int nada) { (void)nada; menu = !menu; sucio = true; }
static void a_moverse(int d) { moverse(d); }
static void a_correr(int d) { ver((act + d + ntabs) % ntabs); }
static void a_direccion(int nada) {
    (void)nada;
    if (ed.en == DIRECCION) { ed.todo = false; ed.cur = strlen(ed.s); sucio = true; return; }
    escribir_en(DIRECCION, 0, es("tutu://inicio") || es("tutu://blanco") ? "" : P()->pid ? P()->pide : V()->url);
}

static void pestanas(void) {
    R(0, 0, W, 44, t.barra);
    zona(0, 0, W, 44, a_fondo, 0);
    bool flechas = 160 + (ntabs - 1) * 112 > W - 64 - 16;
    int vis = flechas ? SDL_max(1, 1 + (W - 120 - 16 - 160) / 112) : ntabs, ini = flechas ? SDL_clamp(act - vis / 2, 0, ntabs - vis) : 0;
    float w = flechas ? 112 : SDL_clamp((W - 80.f) / ntabs, 112, 240), x = 16, ax0 = 0, ax1 = 0;
    char s[300];
    int globo = -1;
    float globo_x = 0;
    for (int i = ini; i < ini + vis; i++) {
        bool a = i == act, sobre = false;
        float ww = a ? SDL_max(160, w) : w, tx = x + 14;
        Pestana *p = tab[i];
        zona(x, 0, ww, 44, ver, i);
        zonas[nzonas - 1].boton = 2;
        if (a) { RR(x, 8, ww, 36, 10, t.fondo, true); ax0 = x; ax1 = x + ww; tx = x + 34; }
        else if ((sobre = dentro(x, 0, ww, 44))) { RR(x, 8, ww, 36, 8, t.sobre, false); globo = i; globo_x = x; }
        else if (i + 1 != act && i + 1 < ini + vis && !dentro(x + ww, 0, w, 44)) R(x + ww, 19, 1, 16, mezcla(t.barra, BLANCO, .25f));
        bool carga = p->pid || (p->v[p->iv].wk && p->wk_carga);
        if (carga) { gota(x + 14, 27, 18, a ? t.linea : mezcla(t.barra, BLANCO, .6f)); tx = x + (a ? 48 : 28); }
        if (a && cfg[ROJO] != 2) disco(x + (carga ? 34 : 20), 27, t.punto, t.rojo);
        if (p->fijada && !a) disco(tx - 6, 27, 2, BLANCO);
        if (p->suena || p->callada) { T(tx, 31, p->callada ? "×" : "♪", MONO, 13, a ? t.tinta : BLANCO); tx += 14; }
        cortar_texto(s, sizeof s, p->titulo, INTER, 13, ww - (tx - x) - 30);
        Color c = a ? t.tinta : (Color){255, 255, 255, sobre ? 217 : p->dormida ? 130 : 209};
        T(tx, 31, s, INTER, 13, c);
        if (a || sobre) { icono(CERRAR, x + ww - 18, 27, 24, a ? t.cruz : BLANCO); zona(x + ww - 30, 8, 26, 34, cerrar, i); }
        x += ww;
    }
    float mas = flechas ? W - 118 : x + 20;
    icono(MAS, mas, 27, 24, BLANCO);
    zona(mas - 16, 6, 32, 36, nueva_vacia, 0);
    if (flechas) {
        R(W - 98, 19, 1, 16, mezcla(t.barra, BLANCO, .25f));
        icono(ATRAS, W - 84, 27, 22, BLANCO); zona(W - 96, 6, 24, 36, a_correr, -1);
        icono(ADELANTE, W - 64, 27, 22, BLANCO); zona(W - 72, 6, 22, 36, a_correr, 1);
    }
    float menu_x = W - (flechas ? 30 : 46);
    icono(MENU, menu_x, 27, 24, BLANCO);
    zona(menu_x - 20, 4, 44, 38, a_menu, 0);
    static const char *tiras[] = {"goteo", "goteo-corto", 0};
    const char *tira = cfg[GOTEO] == 3 ? propio[GOTEO] : cfg[GOTEO] == 0 && cfg[BARRA] ? "goteo-caja" : tiras[cfg[GOTEO]];
    if (tira) goteo(tira, 0, W, 44, ax0, ax1, 1, t.barra);
    if (globo >= 0 && ancho(tab[globo]->titulo, INTER, 13) > w - 44) {  // el título entero
        cortar_texto(s, sizeof s, tab[globo]->titulo, INTER, 13, SDL_min(480, W - 40));
        float gw = ancho(s, INTER, 13) + 20, gx = SDL_clamp(globo_x, 4, W - gw - 4);
        RR(gx, 50, gw, 28, 4, t.borde, false); RR(gx + 1, 51, gw - 2, 26, 3, t.fondo, false);
        T(gx + 10, 69, s, INTER, 13, t.tinta);
    }
}

static void a_quiso(int nada) { (void)nada; char s[300]; copiar(s, sizeof s, quiso); abrir(P(), s, IR, false); }

static void a_responder(int nada) { (void)nada; void (*f)(void) = pregunta.f; pregunta.no = 0; if (f) { f(); if (pregunta.f == f) despreguntar(); } }

static void a_fondo_nada(int nada) { (void)nada; }
static void barra_direccion(void) {
    Pestana *p = P();
    bool vacia = es("tutu://inicio") || es("tutu://blanco"), ascii = !cfg[ASCII], web = V()->wk;
    float x0 = 128, x1 = W - 104, x = cfg[BARRA] == 1 ? 140 : cfg[BARRA] == 2 ? 146 : 130;
    zona(0, 44, W, 60, a_fondo, 0);
    icono(ATRAS, 28, 84, 24, p->iv > 0 || (V()->wk && p->wk_atras) ? t.linea : t.apagado); zona(12, 66, 32, 36, a_moverse, -1);
    icono(ADELANTE, 60, 84, 24, p->iv + 1 < p->nv || (V()->wk && p->wk_adelante) ? t.linea : t.apagado); zona(44, 66, 30, 36, a_moverse, 1);
    bool carga = p->pid || (web && p->wk_carga);
    icono(carga ? CERRAR : RECARGAR, 91, 83, carga ? 30 : 24, t.linea); zona(76, 66, 32, 36, recargar, 0);
    if (cfg[BARRA] == 1) { RR(x0, 68, x1 - x0, 33, 4, t.linea, false); RR(x0 + 1, 69, x1 - x0 - 2, 31, 3, t.fondo, false); }
    if (cfg[BARRA] == 2) RR(x0, 68, x1 - x0, 33, 16, t.pildora, false);
    if (ed.en == DIRECCION) campo_texto(x, 90, x1 - x - 12, INTER, 15, "");
    else if (!vacia || p->pid) {
        char u[LARGO];
        const char *url = p->pid ? p->pide : V()->url, *tinta = sin_esquema(url);
        if (empieza(url, "file://")) tinta = strrchr(url, '/') + 1;
        cortar_texto(u, sizeof u, url, INTER, 15, x1 - x - 12);
        size_t k = SDL_min((size_t)(tinta - url), strlen(u));
        char c = u[k];
        u[k] = 0;
        float w = T(x, 90, u, INTER, 15, t.gris);
        u[k] = c;
        T(x + w, 90, u + k, INTER, 15, t.tinta);
    }
    zona(x0, 64, x1 - x0, 38, a_direccion, 0);
    // A la derecha: marcar la página y las descargas.
    if (!empieza(V()->url, "tutu://")) {
        bool si = buscar_lugar(&marcadores, V()->url) >= 0;
        icono(ESTRELLA, W - 78, 84, 24, si ? t.linea : t.apagado); zona(W - 94, 66, 32, 36, marcar, 0);
    }
    if (nbajadas) {
        int cual = nbajadas - 1;
        for (int i = 0; i < nbajadas; i++) if (bajadas[i].es == VIENE) cual = i;
        gota_llena(W - 40, 84, 26, parte_bajada(&bajadas[cual]), t.linea); zona(W - 56, 66, 34, 36, a_pagina, 3);
    }
    if (web && ed.en != DIRECCION) {  // no pasó por el núcleo demostrado: que se note
        float w = ancho("WebKit", MONOM, 13);
        R(x1 - w - 24, 70, w + 24, 28, t.fondo);
        T(x1 - w - 8, 90, "WebKit", MONOM, 13, t.linea);
        zona(x1 - w - 16, 66, w + 16, 34, cambiar_motor, 0);
    }
    if (quiso[0]) {
        Color c = cfg[ERRORES] ? t.rojo : t.gris;
        rayas(x0, 101, x1 - x0, 2, 4, 4, c);
        char s[400];
        R(0, 104, W, 28, t.fondo);
        snprintf(s, sizeof s, "No encontramos %s. ¿Quisiste decir ", no_esta);
        float k = 130 + T(130, 122, s, INTER, 13, c);
        float w = ancho(quiso, INTER, 13);
        T(k, 122, quiso, INTER, 13, t.enlace); R(k, 125, w, 1, t.enlace); zona(k, 108, w, 20, a_quiso, 0);
        T(k + w, 122, "? · Enter para ir · Esc para volver", INTER, 13, c);
        return;
    }
    if (ed.en == BUSCAR) {
        char s[80] = "";
        R(0, 104, W, 28, t.fondo);
        zona(0, 104, W, 28, a_fondo_nada, 0);
        float k = T(24, 122, "Buscar", INTER, 13, t.gris) + 38, w = SDL_min(300, W - k - 300);
        campo_texto(k, 122, SDL_max(80, w), INTER, 14, "");
        R(k - 2, 127, SDL_max(80, w) + 4, 1, t.linea);
        k += SDL_max(80, w) + 16;
        if (*ed.s) snprintf(s, sizeof s, buscado.contando ? "…" : buscado.n ? "%d de %d" : "no está", buscado.cual + 1, buscado.n);
        T(k, 122, s, INTER, 13, buscado.n || !*ed.s ? t.tinta : t.rojo);
        k += 90;
        enlace(k, 122, "Antes", 13, a_otra, -1); enlace(k + 48, 122, "Después", 13, a_otra, 1);
        if (W > 860) T(k + 116, 122, "· Enter sigue, Esc cierra", INTER, 13, t.gris);
        return;
    }
    if (pregunta.f) {
        R(0, 104, W, 28, t.fondo);
        float k = 130 + T(130, 122, pregunta.s, INTER, 13, cfg[ERRORES] ? t.rojo : t.gris) + 12, w = ancho(pregunta.si, INTERB, 13);
        T(k, 122, pregunta.si, INTERB, 13, t.enlace); R(k, 125, w, 1, t.enlace); zona(k - 4, 106, w + 8, 24, a_responder, 0);
        T(k + w + 12, 122, "· Esc para cancelar", INTER, 13, t.gris);
        zona(0, 104, k - 4, 28, a_fondo_nada, 0);
    }
    // Con el estilo ASCII la línea es roja; en una pestaña vacía sin él, fina y pálida.
    if (web) rayas(x0, 101, x1 - x0, 2, 8, 5, ascii && cfg[ROJO] != 2 ? t.rojo : t.linea);
    else if (ascii) R(x0, 101, x1 - x0, 2, cfg[ROJO] == 2 ? t.linea : t.rojo);
    else if (!cfg[BARRA]) R(x0, 101, x1 - x0, vacia && ed.en != DIRECCION ? 1 : 2, vacia && ed.en != DIRECCION ? t.palido : t.linea);
    if (p->pid && cfg[ROJO] == 1) {
        float f = (SDL_GetTicks() - p->desde) / 1000.f;
        R(x0, 101, (x1 - x0) * f / (f + 1.5f), 3, ascii ? t.linea : t.rojo);
    }
    if (aviso[0] && !pregunta.f) { R(0, 104, W, 28, t.fondo); T(130, 122, aviso, INTER, 13, cfg[ERRORES] ? t.rojo : t.gris); }
}

typedef struct { int icono; const char *a, *b; } Sugerencia;  // icono -1: la gota del historial
static int sugerencias(Sugerencia *s) {
    int n = 0;
    if (ed.en != DIRECCION || !ed.tocado || !*ed.s || quiso[0]) return 0;
    if (parece_direccion(ed.s)) s[n++] = (Sugerencia){FLECHA, ed.s, 0};
    if (cfg[SUGIERE] & 4 || !n) s[n++] = (Sugerencia){LUPA, ed.s, 0};
    for (int k = 0; k < 2; k++) {
        Lista *l = k ? &marcadores : &historial;
        if (!(cfg[SUGIERE] & (k ? 2 : 1))) continue;
        for (int i = l->n - 1, hay = 0; i >= 0 && hay < 3; i--)
            if (strcasestr(l->l[i].url, ed.s) || strcasestr(l->l[i].titulo, ed.s)) s[n++] = (Sugerencia){k ? ESTRELLA : -1, l->l[i].titulo, l->l[i].url}, hay++;
    }
    return n;
}
static void a_sugerencia(int i) {
    Sugerencia s[8];
    char e[LARGO];
    if (i >= sugerencias(s)) return;
    copiar(e, sizeof e, s[i].b ? s[i].b : s[i].a);
    int que = s[i].icono;
    soltar_ed();
    if (que == LUPA && busqueda_corta(e)) return;
    abrir(P(), e, IR, que == LUPA);
}
static void desplegable(void) {
    Sugerencia s[8];
    char b[LARGO + 32], c[LARGO + 40];
    int n = sugerencias(s);
    if (!n) return;
    float w = SDL_min(640, W - 144), x = 128, y = 112;
    R(x, y, w, 40 * n + 1, t.fondo);
    marco(x, y, w, 40 * n + 1, 1, t.borde);
    fila = SDL_clamp(fila, 0, n - 1);
    for (int i = 0; i < n; i++, y += 40) {
        if (i == fila) { R(x + 1, y + 1, w - 2, 39, t.elegido); R(x + 1, y + 1, 3, 39, t.linea); }
        if (s[i].icono < 0) gota(x + 24, y + 20, 24, t.linea); else icono(s[i].icono, x + 24, y + 20, 24, t.linea);
        snprintf(b, sizeof b, s[i].icono == FLECHA ? "Ir a %s" : s[i].icono == LUPA ? "Buscar «%s»" : "%s", s[i].a);
        const char *lo;
        int corta = s[i].icono == LUPA ? atajo_de(s[i].a, &lo) : -1;
        if (corta >= 0) snprintf(b, sizeof b, "Buscar «%s» en %.60s", lo, sin_esquema(atajos[corta].valor));
        cortar_texto(c, sizeof c, b, INTER, 15, s[i].b ? 270 : w - 60);
        T(x + 48, y + 26, c, INTER, 15, t.tinta);
        if (s[i].b && w > 400) { cortar_url(c, sizeof c, s[i].b, 13, w - 344); T(x + 332, y + 26, c, MONO, 13, t.gris); }
        zona(x, y, w, 40, a_sugerencia, i);
    }
}

static void a_pagina(int i) { ir_a((const char *[]){"tutu://historial", "tutu://marcadores", "tutu://ajustes", "tutu://descargas"}[i]); }
static void a_salir(int nada) { (void)nada; fuera = true; }
