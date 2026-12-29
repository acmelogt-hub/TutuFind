// ---------------------------------------------------------------- buscar en la página, y elegir texto

// Los textos de la página, seguidos, en minúsculas y sin tildes. De cada letra se sabe de qué cosa salió.
typedef struct { int cosa, byte; } Punto;
static char *plano;
static Punto *origenes;
static int nplano, cabe_plano;
static struct { int a, b; } *halladas;
static int nhalladas;
#define MAX_HALLADAS 5000

static void sumar_plano(char c, int cosa, int byte) {
    if (nplano + 1 >= cabe_plano) {
        cabe_plano = cabe_plano * 2 + 4096;
        plano = pedir(plano, cabe_plano); origenes = pedir(origenes, cabe_plano * sizeof *origenes);
    }
    plano[nplano] = c; origenes[nplano++] = (Punto){cosa, byte};
    plano[nplano] = 0;
}
static float ancho_hasta(const Cosa *c, int byte) {  // del comienzo de un texto a una de sus letras
    if (en_terminal) return celdas_hasta(c->s, byte) * 8.f * c->tam / (c->letra == 1 ? 15 : 17);
    char *s = strndup(c->s, byte);
    float tam, w;
    int cara = letra_de(c, ascii_paginas(), &tam);
    if (c->letra == 2) {
        tam = tam_titulo(c->tam); cara = cara_titulo();
        w = medir_letras(s, cara, tam) / E;
        if (cara == MONOM) for (char *q = s; *q; q++) if (*q == ' ') w -= tam * .27f;
    } else w = medir_letras(s, cara, tam) / E;
    free(s);
    return w;
}
static bool sigue_a(const Cosa *a, const Cosa *b) {  // ¿están pegados, sin espacio en el medio?
    return a->y == b->y && b->x - (a->x + ancho_hasta(a, strlen(a->s))) < 1.5f;
}
static void aplanar(Pestana *p) {
    const Cosa *antes = 0;
    nplano = 0;
    for (int i = 0; i < p->nc; i++) {
        const Cosa *c = &p->cosas[i];
        if (c->que != 't') continue;
        if (antes && nplano && plano[nplano - 1] != ' ' && !sigue_a(antes, c)) sumar_plano(' ', i, 0);
        for (const char *s = c->s; *s;) {
            char uno[8] = "", l[8];
            int k = 1;
            while ((s[k] & 0xC0) == 0x80 && k < 4) k++;
            memcpy(uno, s, k);
            if (k == 2 && (unsigned char)uno[0] == 0xC3) llano(l, sizeof l, uno); else { copiar(l, sizeof l, uno); if (*l >= 'A' && *l <= 'Z') *l += 32; }
            for (char *q = l; *q; q++) sumar_plano(*q, i, s - c->s);
            s += k;
        }
        antes = c;
    }
}

static void mostrar_hallada(void) {  // la trae a la vista
    Pestana *p = buscado.p;
    if (!p || p != P() || buscado.cual >= nhalladas) return;
    Lugar_ l = entrar_en(p);
    float y = p->cosas[origenes[halladas[buscado.cual].a].cosa].y + 116, desde = V()->y;
    if (y < desde + 150 || y > desde + H - 60) correr_a(p, y - 104 - (H - 104) / 3.f);
    salir(l);
    sucio = true;
}
static void hallar(Pestana *p, bool ir) {
    char q[400];
    nhalladas = 0;
    llano(q, sizeof q, buscado.s);
    buscado.n = 0;
    if (!*q) return;
    aplanar(p);
    size_t n = strlen(q);
    for (char *s = plano; nplano && (s = strstr(s, q)) && nhalladas < MAX_HALLADAS; s += n) {
        if (!(nhalladas & 255)) halladas = pedir(halladas, (nhalladas + 256) * sizeof *halladas);
        halladas[nhalladas].a = s - plano; halladas[nhalladas++].b = s - plano + n;
    }
    buscado.n = nhalladas;
    if (ir) {  // la primera desde donde se está mirando
        buscado.cual = 0;
        while (buscado.cual < nhalladas - 1 && p->cosas[origenes[halladas[buscado.cual].a].cosa].y < p->v[p->iv].y) buscado.cual++;
        if (nhalladas) mostrar_hallada();
    }
    buscado.cual = nhalladas ? SDL_clamp(buscado.cual, 0, nhalladas - 1) : 0;
}
static void buscar_de_nuevo(void) { if (buscado.p && !buscado.p->v[buscado.p->iv].wk) hallar(buscado.p, false); }  // la página cambió

static void buscar_esto(const char *s) {
    Pestana *p = P();
    buscado.p = p;
    copiar(buscado.s, sizeof buscado.s, s);
    if (wk_se_ve(p)) { buscado.cual = buscado.n = 0; buscado.contando = *s; wk_decir('b', "%d 0 %s", p->num, s); }
    else hallar(p, true);
    sucio = true;
}
static void contaron(Pestana *p, int n) { if (p == buscado.p) { buscado.n = n; buscado.contando = false; if (buscado.cual >= n) buscado.cual = 0; } }
static void a_otra(int d) {  // la que sigue, o la de antes
    Pestana *p = buscado.p;
    if (!p || p != P() || !*buscado.s || !buscado.n) return;
    buscado.cual = (buscado.cual + d + buscado.n) % buscado.n;
    if (wk_se_ve(p)) wk_decir('b', "%d %d %s", p->num, d, buscado.s); else mostrar_hallada();
    sucio = true;
}
static void dejar_de_buscar(void) {
    if (buscado.p && buscado.p->v[buscado.p->iv].wk) wk_decir('b', "%d 0 ", buscado.p->num);
    buscado.p = 0; nhalladas = 0;
    sucio = true;
}
static void a_buscar_aca(int nada) {
    (void)nada;
    if (empieza(V()->url, "tutu://")) { copiar(aviso, sizeof aviso, "Buscar es para las páginas de internet y los archivos."); return; }
    char antes[400];
    copiar(antes, sizeof antes, buscado.s);
    escribir_en(BUSCAR, 0, antes);
    aviso[0] = 0;
    if (*antes) buscar_esto(antes);
}

// ---- lo elegido con el mouse

static bool antes_de(int c0, int b0, int c1, int b1) { return c0 < c1 || (c0 == c1 && b0 < b1); }
static bool punto_en(Pestana *p, float x, float y, int *cosa, int *byte) {  // la letra más cercana, en medidas de la página
    float mejor = 1e9f;
    *cosa = -1;
    for (int i = 0; i < p->nc; i++) {
        const Cosa *c = &p->cosas[i];
        if (c->que != 't') continue;
        float dy = y < c->y - c->tam ? c->y - c->tam - y : y > c->y + c->tam * .4f ? y - c->y - c->tam * .4f : 0;
        if (dy > 400 || dy * 8 > mejor) continue;
        float w = ancho_hasta(c, strlen(c->s)), dx = x < c->x ? c->x - x : x > c->x + w ? x - c->x - w : 0;
        if (dy * 8 + dx < mejor) mejor = dy * 8 + dx, *cosa = i;
    }
    if (*cosa < 0) return false;
    const Cosa *c = &p->cosas[*cosa];
    int k = 0, n = strlen(c->s);
    float antes = 0;
    while (k < n) {
        int s = k + 1;
        while (s < n && (c->s[s] & 0xC0) == 0x80) s++;
        float w = ancho_hasta(c, s);
        if (c->x + (antes + w) / 2 > x) break;
        antes = w; k = s;
    }
    *byte = k;
    return true;
}
static bool hay_seleccion(void) { return sel.p && sel.p == P() && (sel.c0 != sel.c1 || sel.b0 != sel.b1); }
static void ordenar_sel(int *c0, int *b0, int *c1, int *b1) {
    bool bien = antes_de(sel.c0, sel.b0, sel.c1, sel.b1);
    *c0 = bien ? sel.c0 : sel.c1; *b0 = bien ? sel.b0 : sel.b1; *c1 = bien ? sel.c1 : sel.c0; *b1 = bien ? sel.b1 : sel.b0;
}
static char *seleccion(void) {
    char *b = 0;
    size_t n = 0;
    int c0, b0, c1, b1;
    const Cosa *antes = 0;
    FILE *f = hay_seleccion() ? open_memstream(&b, &n) : 0;
    if (!f) return strdup("");
    ordenar_sel(&c0, &b0, &c1, &b1);
    for (int i = c0; i <= c1 && i < sel.p->nc; i++) {
        const Cosa *c = &sel.p->cosas[i];
        if (c->que != 't') continue;
        int a = i == c0 ? b0 : 0, z_ = i == c1 ? b1 : (int)strlen(c->s);
        if (antes) { if (c->y != antes->y) fputc('\n', f); else if (!sigue_a(antes, c)) fputc(' ', f); }
        if (z_ > a) fwrite(c->s + a, 1, z_ - a, f);
        antes = c;
    }
    fclose(f);
    return b;
}
static void a_copiar(int nada) {
    (void)nada;
    if (wk_se_ve(P())) { wk_decir('E', "%d Copy", P()->num); return; }
    if (!hay_seleccion()) return;
    char *s = seleccion();
    SDL_SetClipboardText(s);
    free(s);
}

// ---- se pintan al final, encima de todo: así valen también en ASCII

static void mancha(Pestana *p, int c0, int b0, int c1, int b1, Color q, bool gotea) {
    float y0 = arriba(p);
    for (int i = c0; i <= c1 && i < p->nc; i++) {
        const Cosa *c = &p->cosas[i];
        if (c->que != 't' || y0 + c->y < 90 || y0 + c->y - c->tam > H) continue;
        float a = i == c0 ? ancho_hasta(c, b0) : 0, w = ancho_hasta(c, i == c1 ? b1 : (int)strlen(c->s)) - a, y = y0 + c->y - c->tam * .92f;
        if (w <= 0) continue;
        R(c->x + a - 1, y, w + 2, c->tam * 1.25f, q);
        if (gotea && i == c0) {  // tinta fresca: se le escapa una gota
            R(c->x + a + 3, y + c->tam * 1.25f, 2, 5, q);
            disco(c->x + a + 4, y + c->tam * 1.25f + 6, 2.2f, q);
        }
    }
}
static void manchas(Pestana *p) {
    int c0, b0, c1, b1;
    if (p == buscado.p && !wk_se_ve(p)) for (int i = 0; i < nhalladas; i++) {
        Punto a = origenes[halladas[i].a], b = origenes[halladas[i].b - 1];
        Color q = i == buscado.cual ? t.rojo : t.linea;
        q.a = i == buscado.cual ? 120 : 70;
        int largo = 1;
        const char *s = p->cosas[b.cosa].s;
        while ((s[b.byte + largo] & 0xC0) == 0x80) largo++;
        mancha(p, a.cosa, a.byte, b.cosa, s[b.byte] ? b.byte + largo : b.byte, q, i == buscado.cual);
    }
    if (!hay_seleccion() || p != sel.p) return;
    ordenar_sel(&c0, &b0, &c1, &b1);
    Color q = t.linea;
    q.a = 80;
    mancha(p, c0, b0, c1, b1, q, false);
}
