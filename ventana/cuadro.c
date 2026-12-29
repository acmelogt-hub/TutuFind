// ---------------------------------------------------------------- cada cuadro

static const struct { const char *s, *orden; Accion f; int arg; } DEL_MENU[] = {
    {"Nueva pestaña", "nueva", nueva_vacia, 0}, {"Reabrir la última cerrada", "reabrir", a_reabrir, 0}, {"Buscar en la página", "buscar", a_buscar_aca, 0},
    {"Dividir la vista", "dividir", a_dividir, 0}, {"Modo compacto", "compacto", a_compacto, 0}, {"Modo lectura", "lectura", a_lectura, 0},
    {"Abrir con WebKit", "motor", cambiar_motor, 0}, {"Permitir anuncios acá", "anuncios", a_anuncios, 0}, {"Marcar esta página", "marcar", marcar, 0},
    {"Historial", "historial", a_pagina, 0}, {"Marcadores", "marcadores", a_pagina, 1}, {"Descargas", "descargas", a_pagina, 3},
    {"Ajustes", "ajustes", a_pagina, 2}, {"Todo lo demás", "paleta", a_paleta, 0}, {"Modo Noche", 0, cambiar_modo, 0}, {"Salir", "salir", a_salir, 0}};
static void a_del_menu(int i) { menu = false; sucio = true; DEL_MENU[i].f(DEL_MENU[i].arg); }
static void dibujar_menu(void) {
    Lugar_ l = entrar_ventana();
    float alto = SDL_min(36, (H - 60.f) / N(DEL_MENU)), w = 336, x = al_costado() ? cfg[LADO] ? W - w - 12 : 12 : W - w - 22, y = 50 * densidad();
    if (al_costado() && solo_iconos()) x = cfg[LADO] ? caja_lateral().x - w - 4 : caja_lateral().x + lat_ancho() + 4, y = 8;
    Sitio *q = sitio_de(V()->url, false);
    zona(0, 0, W, H, a_menu, 0);
    zona(x, y, w, alto * N(DEL_MENU), a_nada, 0);
    R(x, y, w, alto * N(DEL_MENU) + 1, t.fondo);
    marco(x, y, w, alto * N(DEL_MENU) + 1, 1, t.borde);
    for (int i = 0; i < N(DEL_MENU); i++, y += alto) {
        const char *s = DEL_MENU[i].f == cambiar_motor && V()->wk ? "Abrir con el núcleo" : DEL_MENU[i].f == a_dividir && otra ? "Juntar la vista" : DEL_MENU[i].f == a_lectura && P()->lectura ? "Salir del modo lectura" :
            DEL_MENU[i].f == a_anuncios && q && q->con_anuncios ? "Bloquear anuncios acá" : DEL_MENU[i].f == marcar && buscar_lugar(&marcadores, V()->url) >= 0 ? "Sacar de Marcadores" : DEL_MENU[i].s;
        if (dentro(x, y, w, alto)) { R(x + 1, y + 1, w - 2, alto - 1, t.elegido); R(x + 1, y + 1, 3, alto - 1, t.linea); }
        if (i == 9 || i == 12 || i == N(DEL_MENU) - 1) R(x + 16, y, w - 32, 1, t.regla);
        T(x + 16, y + alto / 2 + 5, s, INTER, 15, t.tinta);
        if (DEL_MENU[i].orden) {
            int o = 0;
            while (o < N(ORDENES) && strcmp(ORDENES[o].clave, DEL_MENU[i].orden)) o++;
            Tder(x + w - 16, y + alto / 2 + 5, combos[o].dice, MONO, 13, t.gris);
        } else {
            float cy = y + alto / 2;
            RR(x + w - 52, cy - 9, 36, 18, 9, oscuro ? t.linea : C(0xC5CBD8), false);
            if (!oscuro) disco(x + w - 43, cy, 7.5f, C(0x8A93A8));
            disco(x + w - (oscuro ? 25 : 43), cy, oscuro ? 7 : 6.5f, BLANCO);
        }
        zona(x, y, w, alto, a_del_menu, i);
    }
    salir(l);
}

static float tope(Pestana *p) {
    Lugar_ l = entrar_en(p);
    float a = SDL_max(0, p->largo - H);
    salir(l);
    return a;
}
static void correr_a(Pestana *p, float y) {
    if (en_terminal) return;  // allá se cuenta en renglones
    int celda = celda_h();
    y = SDL_clamp(y, 0, tope(p));
    if (!cfg[ASCII]) y = SDL_roundf(y / celda) * celda;  // de a un renglón de caracteres, para que las formas no cambien
    if (y != p->v[p->iv].y) { p->v[p->iv].y = y; sucio = true; }
}
static void correr(Pestana *p, float d) { correr_a(p, p->v[p->iv].y + d); }
static void correr_pagina(float d) { correr(P(), d); }

static void dibujar_destino(const char *url) {
    char s[LARGO];
    cortar_texto(s, sizeof s, url, INTER, 13, W - 60);
    float w = ancho(s, INTER, 13) + 20;
    R(0, H - 28, w, 28, t.borde); R(0, H - 27, w - 1, 27, t.fondo);
    T(10, H - 9, s, INTER, 13, t.gris);
}
static float pagina_wk(void) {  // lo que dibujó WebKit, si ya es de esta pestaña
    Vidrio *v = wk_vidrio(P());
    if (v) pegar(v->t, 0, &(SDL_FRect){0, SDL_roundf(techo * E), v->tw, v->th});
    return H;
}
static bool en_ascii_va(void) {
    if (cfg[ASCII] || wk_se_ve(P())) return false;
    return cfg[DONDE] == 0 || (cfg[DONDE] == 1) == (empieza(V()->url, "tutu://") || P()->error[0]);
}

static void dibujar_pagina(int lado) {  // la de P(), en su lugar
    Pestana *p = P();
    bool web = wk_se_ve(p);
    Lugar_ l = entrar_en(p);
    recortar_a();
    en_ascii = en_ascii_va();
    al_reves = oscuro; con_fondos = false;
    float real = E;
    if (en_ascii) E = SDL_max(2, E);  // de 2x salen mejores caracteres, también en una pantalla de 1x
    else if (cfg[ASCII] && tramas[lado].t) { soltar_textura(tramas[lado].t); tramas[lado].t = 0; tramas[lado].w = 0; }
    R(0, 0, W, H, t.fondo);
    desplaza = V()->y;
    p->largo = web ? pagina_wk() : p->error[0] ? error() : es("tutu://inicio") ? inicio() : es("tutu://ajustes") ? ajustes() : es("tutu://blanco") ? 0 :
        es("tutu://historial") ? lista(&historial, "Historial", "Todavía no abriste ninguna página.", a_historial) : es("tutu://descargas") ? descargas() :
        es("tutu://marcadores") ? lista(&marcadores, "Marcadores", "Todavía no guardaste ninguna página. Ctrl+D guarda la que estés viendo.", a_marcador) : pagina();
    if (en_ascii) {
        en_ascii = false;
        pasar_a_ascii(techo, real, lado);
        recortar_a();
        if (!cfg[IMAGENES]) fotos();
    }
    if (!web && !p->error[0] && !empieza(V()->url, "tutu://")) manchas(p);
    float ve = H - techo, todo = p->largo - techo;
    if (!web && todo > ve + 1) {  // cuánto falta
        float a = SDL_max(24, ve * ve / todo);
        Color q = t.linea;
        q.a = 110;
        R(W - 5, techo + (ve - a) * SDL_clamp(desplaza / (todo - ve), 0, 1), 3, a, q);
    }
    salir(l);
}

static void borrar_aviso_viejo(void) {  // un aviso se lee y se va
    static char antes[sizeof aviso];
    static Uint32 desde;
    if (strcmp(antes, aviso)) { copiar(antes, sizeof antes, aviso); desde = SDL_GetTicks(); }
    else if (aviso[0] && SDL_GetTicks() - desde > 12000) { aviso[0] = antes[0] = 0; sucio = true; }
}

static void dibujar(void) {
    Uint32 empezo = SDL_GetTicks();
    vez++;
    aliviar_letras();
    for (int k = 0; k < 2; k++) {
        Pestana *p = en_lado(k);
        if (p && !p->dormida && !p->v[p->iv].wk && !empieza(p->v[p->iv].url, "tutu://") && p->firma != firma(p)) acomodar(p, true);
    }
    nzonas = 0;
    recortar_a();
    color(wk.completa >= 0 ? (Color){0, 0, 0, 255} : t.fondo);
    SDL_RenderClear(ren);
    if (wk.completa >= 0) {
        int era = act;
        for (int i = 0; i < ntabs; i++) if (tab[i]->num == wk.completa) act = i;
        Lugar_ l = entrar_en(P());
        recortar_a();
        pagina_wk();
        salir(l);
        act = era;
        SDL_RenderPresent(ren);
        return;
    }
    if (otra) {  // la otra mitad: se ve, pero recién se toca cuando pasa a usarse
        int era = act, en = ed.en, ab = abierto;
        for (int i = 0; i < ntabs; i++) if (tab[i] == otra) act = i;
        ed.en = NADA; abierto = -1;
        dibujar_pagina(!act_der);
        act = era; ed.en = en; abierto = ab;
        nzonas = 0;
    }
    dibujar_pagina(otra && act_der);
    Pestana *p = P();
    static char nombre[300];
    char ahora[300];
    snprintf(ahora, sizeof ahora, "%s · TutuFind", p->titulo);
    if (strcmp(nombre, ahora)) { copiar(nombre, sizeof nombre, ahora); SDL_SetWindowTitle(win, ahora); }

    // Lo que cuelga de la página: listas de opciones, y a dónde lleva un enlace.
    Lugar_ l = entrar_en(p);
    recortar_a();
    if (abierto >= 0 && abierto < p->ncampos) {
        const Cosa *c = cosa_de(p, abierto);
        if (c) dibujar_opciones(&p->campos[abierto], c->x, arriba(p) + c->y, c->w, c->h, a_opcion_de, a_cerrar_opciones); else abierto = -1;
    }
    else if (wk_se_ve(p) && !wk.menu.nop && *wk.enlace) dibujar_destino(wk.enlace);
    else if (encima >= 0 && encima < nzonas && zonas[encima].f == a_enlace && zonas[encima].arg < p->nc && p->cosas[zonas[encima].arg].enlace) {
        dibujar_destino(p->enlaces[p->cosas[zonas[encima].arg].enlace - 1]);
    }
    salir(l);
    if (wk.menu.nop && en_pantalla(wk_de(wk.menu_de))) {
        l = entrar(panel_de(wk_de(wk.menu_de)), 1, 104);
        recortar_a();
        dibujar_opciones(&wk.menu, wk.ox, wk.oy + 104, wk.ow, wk.oh, a_opcion_wk, a_cerrar_opcion_wk);
        salir(l);
    }
    recortar_a();
    if (otra) linea_del_medio();

    // Las barras. En el modo compacto pueden estar escondidas.
    if (!compacto() || asoma_bar > 0) {
        l = entrar_barra(false);
        recortar_a();
        R(0, techo, W, 104 - techo, t.fondo);
        barra_direccion();
        if (!al_costado()) pestanas();
        if (compacto()) R(0, 103, W, 1, t.regla);
        salir(l);
    }
    globo_de = -1;
    if (al_costado() && (!compacto() || asoma_lat > 0)) {
        l = entrar(caja_lateral(), densidad(), 0);
        recortar_a();
        salir(l);
        lateral();
    }
    recortar_a();
    l = entrar_barra(true);
    recortar_a();
    desplegable();
    salir(l);
    recortar_a();
    globo_lateral();
    if (menu) dibujar_menu();
    dibujar_paleta();
    dibujar_contexto();
    SDL_RenderPresent(ren);
    if (V()->y > 0 && V()->y > tope(P())) correr_pagina(0);
    static int lentos;  // si casi todos los cuadros tardan, mejor sin animar
    lentos = SDL_clamp(lentos + (SDL_GetTicks() - empezo > 24 ? 1 : -1), 0, 20);
    lenta = lentos > 10;
}
