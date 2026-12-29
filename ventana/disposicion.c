// ---------------------------------------------------------------- dónde va cada cosa

// La ventana tiene hasta tres partes: la barra lateral con las pestañas, la barra de dirección y la página, o dos páginas
// una al lado de la otra. Con el modo compacto las barras flotan sobre la página, y asoman al acercar el mouse al borde.
static float asoma_lat, asoma_bar;  // de 0, escondida, a 1
static int arrastra;           // 1: el borde de la barra lateral; 2: la línea que parte la ventana
static float lat_corrido;      // cuánto está corrida la lista de pestañas
static bool lenta;             // esta PC no llega a animar

static bool al_costado(void) { return !cfg[PESTANAS]; }
static bool compacto(void) { return cfg[COMPACTO]; }
static float densidad(void) { return cfg[TAMANO] ? .86f : 1; }
static bool solo_iconos(void) { return cfg[FORMA] || VW < 720; }
static float lat_ancho(void) { return !al_costado() ? 0 : solo_iconos() ? SDL_floorf(54 * densidad()) : SDL_min(lateral_ancho, SDL_floorf(VW * .45f)); }
static float bar_alto(void) { return SDL_floorf((al_costado() ? 60 : 104) * densidad()); }

static Caja caja_lateral(void) {
    float w = lat_ancho(), fuera_ = compacto() ? SDL_floorf(w * (1 - asoma_lat)) : 0;
    return (Caja){cfg[LADO] ? VW - w + fuera_ : -fuera_, 0, w, VH};
}
static Caja caja_barra(void) {
    float w = compacto() ? 0 : lat_ancho(), h = bar_alto();
    return (Caja){cfg[LADO] ? 0 : w, compacto() ? -SDL_floorf(h * (1 - asoma_bar)) : 0, VW - w, h};
}
static Caja contenido(void) {
    if (wk.completa >= 0) return (Caja){0, 0, VW, VH};
    if (compacto()) return (Caja){0, 0, VW, VH};
    float w = lat_ancho(), h = bar_alto();
    return (Caja){cfg[LADO] ? 0 : w, h, VW - w, SDL_max(1, VH - h)};
}
static Caja panel_de(Pestana *p) {
    if (en_terminal) return (Caja){0, 0, VW, VH};
    Caja c = contenido();
    if (!otra || wk.completa >= 0) return c;
    bool der = p == otra ? !act_der : act_der;
    float medio = SDL_floorf(c.w * corte);
    return der ? (Caja){c.x + medio + 2, c.y, c.w - medio - 2, c.h} : (Caja){c.x, c.y, medio - 1, c.h};
}
static Pestana *en_lado(int lado) { return !otra ? lado ? 0 : P() : lado == act_der ? P() : otra; }
static float zoom_de(Pestana *p) {  // WebKit agranda por su cuenta
    if (en_terminal || !p || p->iv < 0 || p->v[p->iv].wk || p->error[0]) return 1;
    return zoom_del_sitio(p);
}
// La interfaz se dibuja como si ocupara toda la ventana, desde el comienzo de la barra de dirección.
static Lugar_ entrar_barra(bool entera) {
    Caja c = caja_barra();
    if (entera) c.h = VH - c.y; else c.h += 28 * densidad();  // debajo cuelgan los avisos
    Lugar_ l = entrar(c, densidad(), al_costado() ? 44 : 0);
    techo = al_costado() ? 44 : 0;
    return l;
}
static Lugar_ entrar_ventana(void) { return entrar((Caja){0, 0, VW, VH}, 1, 0); }

static bool acercar(float *v, float a, Uint32 pasaron) {  // en unos 120 ms; dice si todavía no llegó
    if (*v == a) return false;
    float paso_ = cfg[ANIMA] || lenta ? 1 : pasaron / 120.f;
    *v = *v < a ? SDL_min(a, *v + paso_) : SDL_max(a, *v - paso_);
    sucio = true;
    return *v != a;
}
static bool asomar(void) {  // en cada vuelta, con el modo compacto
    static Uint32 antes, desde_lat, desde_bar;
    Uint32 ya = SDL_GetTicks(), pasaron = SDL_min(ya - antes, 40);
    antes = ya;
    if (!compacto()) { asoma_lat = asoma_bar = 0; return false; }
    Caja l = caja_lateral(), b = caja_barra();
    bool adentro = SDL_GetMouseFocus() == win && !wk.botones;
    bool lat = al_costado() && ((adentro && (cfg[LADO] ? rmx >= VW - 6 : rmx < 6)) || (adentro && asoma_lat > 0 && rmx >= l.x - 16 && rmx < l.x + l.w + 16) || arrastra == 1);
    bool bar = (adentro && rmy < 6) || (adentro && asoma_bar > 0 && rmy < b.y + b.h + 16) || menu || ed.en == DIRECCION || ed.en == BUSCAR || pregunta.f || aviso[0] || quiso[0];
    if (lat) desde_lat = ya;
    if (bar) desde_bar = ya;
    bool sigue = acercar(&asoma_lat, lat || (asoma_lat > 0 && ya - desde_lat < 250), pasaron);  // no se va por un descuido del mouse
    sigue |= acercar(&asoma_bar, bar || (asoma_bar > 0 && ya - desde_bar < 250), pasaron);
    return sigue || (asoma_lat > 0 && !lat) || (asoma_bar > 0 && !bar);
}

// ---- dos páginas a la vez

static void a_dividir(int nada) {
    (void)nada;
    menu = false;
    if (otra) { otra = 0; act_der = false; sucio = true; return; }
    if (VW - lat_ancho() < 640) { copiar(aviso, sizeof aviso, "La ventana es angosta para dos páginas."); return; }
    if (ntabs == N(tab)) return;
    Pestana *esta = P();
    nueva(0, true);
    otra = esta; act_der = true; corte = .5f;
    copiar(aviso, sizeof aviso, "Elegí una pestaña, o escribí una dirección, para este lado.");
}
static void a_otro_lado(int nada) {
    (void)nada;
    for (int i = 0; otra && i < ntabs; i++) if (tab[i] == otra) { ver(i); return; }
}
static void al_lado(const char *url) {  // abre una dirección en la otra mitad
    if (ntabs == N(tab)) return;
    Pestana *esta = P();
    bool der = !act_der;
    if (!otra) der = true;
    if (!otra && VW - lat_ancho() < 640) { nueva(url, true); return; }
    nueva(url, true);
    otra = esta; act_der = der;
}
static void a_pestana_al_lado(int i) {
    if (tab[i] == P() || tab[i] == otra || VW - lat_ancho() < 640) return;
    Pestana *esta = P();
    bool der = otra ? !act_der : true;
    ver(i);
    otra = esta; act_der = der;
}
static void a_partir(int nada) { (void)nada; arrastra = 2; }
static void a_estirar(int nada) { (void)nada; arrastra = 1; }
static void arrastrar(void) {
    if (arrastra == 1) lateral_ancho = SDL_clamp(cfg[LADO] ? VW - rmx : rmx, 140, SDL_min(480, SDL_max(140, (int)(VW * .45f))));
    if (arrastra == 2) { Caja c = contenido(); corte = SDL_clamp((rmx - c.x) / c.w, .2f, .8f); }
    sucio = true;
}
static void soltar_arrastre(void) {
    char s[16];
    int cual = arrastra;
    arrastra = 0;
    if (cual == 1) { snprintf(s, sizeof s, "%d", lateral_ancho); guardar_ajuste("lateral.ancho", s); }
}
static void linea_del_medio(void) {  // gotea un poco, a dos alturas
    Caja c = contenido();
    Lugar_ l = entrar_ventana();
    float x = c.x + SDL_floorf(c.w * corte) - 1;
    R(x, c.y, 3, c.h, t.linea);
    disco(x + 1.5f, c.y + c.h * .38f, 3.6f, t.linea);
    disco(x + 1.5f, c.y + c.h * .38f + 7, 2.6f, t.linea);
    disco(x + 1.5f, c.y + c.h * .71f, 3, t.linea);
    zona(x - 4, c.y, 11, c.h, a_partir, 0);
    Caja q = panel_de(P());
    R(q.x, q.y, q.w, 2, t.linea);  // la que se está usando
    salir(l);
}

// ---- la barra lateral

static void a_mas_pestana(int nada) { nueva_vacia(nada); }
static void a_fondo(int nada) { (void)nada; menu = false; abierto = -1; if (ed.en && !quiso[0]) soltar_ed(); }
static void a_menu(int nada);

static void inicial(char *d, const Pestana *p) {  // la primera letra del sitio, que hace de ícono
    char s[300];
    const char *url = p->iv >= 0 ? p->v[p->iv].url : "", *q = s;
    sitio(s, sizeof s, url);
    if (empieza(url, "tutu://") || empieza(url, "file:")) { strcpy(d, empieza(url, "file:") ? "/" : "•"); return; }
    if (!strncasecmp(q, "www.", 4)) q += 4; else if (!strncasecmp(q, "m.", 2)) q += 2;
    d[0] = *q ? SDL_toupper((unsigned char)*q) : '?'; d[1] = 0;
}
static bool cargando(const Pestana *p) { return p->pid || (p->v[p->iv].wk && p->wk_carga); }

static int globo_de;           // la pestaña cuyo título entero se muestra
static float globo_y;
static void lateral(void) {
    Lugar_ l = entrar(caja_lateral(), densidad(), 0);
    bool chica = solo_iconos();
    Color clara = mezcla(t.barra, BLANCO, .82f), suave = mezcla(t.barra, BLANCO, .28f);
    char s[300], c1[4];
    float y = 8, x = 10, w = W - 20;
    int fijadas = 0;
    globo_de = -1;
    R(0, 0, W, H, t.barra);
    zona(0, 0, W, H, a_fondo, 0);
    // Arriba: el menú y una pestaña nueva.
    if (chica) {
        icono(MENU, W / 2.f, 24, 24, BLANCO); zona(4, 4, W - 8, 38, a_menu, 0);
        icono(MAS, W / 2.f, 60, 24, BLANCO); zona(4, 42, W - 8, 36, a_mas_pestana, 0);
        y = 86;
    } else {
        icono(MENU, 26, 28, 24, BLANCO); zona(8, 8, 36, 40, a_menu, 0);
        icono(MAS, W - 26, 28, 24, BLANCO); zona(W - 44, 8, 36, 40, a_mas_pestana, 0);
        y = 56;
    }
    // Las fijadas, en cuadraditos.
    while (fijadas < ntabs && tab[fijadas]->fijada) fijadas++;
    int por = chica ? 1 : SDL_max(1, (int)((w + 6) / 48));
    float lado = chica ? W - 14 : (w + 6) / por - 6;
    for (int i = 0; i < fijadas; i++) {
        Pestana *p = tab[i];
        float cx = (chica ? 7 : x) + i % por * (lado + 6), cy = y + i / por * 46;
        bool a = i == act, sobre = dentro(cx, cy, lado, 40);
        RR(cx, cy, lado, 40, 10, a ? t.fondo : sobre ? mezcla(t.sobre, BLANCO, .1f) : t.sobre, false);
        if (p == otra) marco(cx + 2, cy + 2, lado - 4, 36, 1, clara);
        inicial(c1, p);
        if (cargando(p)) gota(cx + lado / 2, cy + 20, 20, a ? t.linea : clara);
        else Tmed(cx + lado / 2, cy + 26, c1, MONOB, 17, a ? t.linea : p->dormida ? suave : clara);
        if (p->suena || p->callada) Tder(cx + lado - 4, cy + 13, p->callada ? "×" : "♪", MONO, 11, a ? t.gris : clara);
        zona(cx, cy, lado, 40, ver, i);
        if (nzonas && zonas[nzonas - 1].f == ver) zonas[nzonas - 1].boton = 2;
        if (sobre) globo_de = i, globo_y = oy + (cy + 26) * z;
    }
    if (fijadas) { y += (fijadas + por - 1) / por * 46 + 4; R(x, y - 1, w, 1, suave); y += 8; }
    // Las demás, una abajo de la otra.
    float alto = 38, piso = H - 8 - (nbajadas && !chica ? 44 : 0), total = (ntabs - fijadas) * alto + 14, desde = y;
    lat_corrido = SDL_clamp(lat_corrido, 0, SDL_max(0, total - (piso - desde)));
    static int act_antes = -1, cuantas;
    if (act != act_antes || cuantas != ntabs) {  // la elegida siempre se ve
        float suya = (act - fijadas) * alto;
        if (act >= fijadas) lat_corrido = SDL_clamp(lat_corrido, suya + alto + 14 - (piso - desde), suya);
        lat_corrido = SDL_max(0, lat_corrido);
        act_antes = act; cuantas = ntabs;
    }
    y -= lat_corrido;
    Caja lista_ = {caja.x, SDL_max(caja.y, oy + desde * z), caja.w, (piso - desde) * z};
    float ox_ = ox, oy_ = oy;
    Caja entera = caja;
    caja = lista_;
    SDL_Rect corta = {0, desde * E, W * E, SDL_max(1, (piso - desde) * E)}, entero_;
    SDL_RenderGetClipRect(ren, &entero_);
    SDL_RenderSetClipRect(ren, &corta);
    for (int i = fijadas; i < ntabs; i++) {
        Pestana *p = tab[i];
        bool a = i == act, sobre = dentro(x, y, w, 34) && my >= desde && my < piso;
        if (y > piso) break;
        if (y + alto > desde) {
            float rx = chica ? 7 : x, rw = chica ? W - 14 : w, tx = rx + (chica ? rw / 2 : 16);
            if (a) {  // la activa gotea sobre las de abajo
                RR(rx, y, rw, 34, 9, t.fondo, false);
                if (cfg[GOTEO] != 2) goteo(cfg[GOTEO] == 3 ? propio[GOTEO] : cfg[GOTEO] ? "goteo-mini-corto" : "goteo-mini", rx + 8, rx + rw - 8, y + 34, 0, 0, .62f, t.fondo);
            } else if (sobre) RR(rx, y, rw, 34, 9, t.sobre, false);
            if (p == otra) { R(rx, y + 7, 3, 20, clara); }
            Color ct = a ? t.tinta : p->dormida ? mezcla(t.barra, BLANCO, .5f) : clara;  // dormida: tinta seca
            inicial(c1, p);
            if (cargando(p)) gota(tx, y + 17, 18, a ? t.linea : clara);
            else if (chica) Tmed(tx, y + 23, c1, MONOB, 16, a ? t.linea : ct);
            else if (a && cfg[ROJO] != 2) disco(tx, y + 17, t.punto, t.rojo);
            else Tmed(tx, y + 22, c1, MONOB, 14, ct);
            zona(rx, y, rw, 34, ver, i);
            if (nzonas && zonas[nzonas - 1].f == ver) zonas[nzonas - 1].boton = 2;
            if (!chica) {
                float fin = rx + rw - ((a || sobre) ? 30 : 10);
                if (p->suena || p->callada) { fin -= 18; T(fin + 2, y + 22, p->callada ? "×" : "♪", MONO, 14, ct); zona(fin - 4, y, 20, 34, a_callar, i); }
                cortar_texto(s, sizeof s, p->titulo, INTER, 13, fin - tx - 16);
                T(tx + 16, y + 22, s, INTER, 13, ct);
                if (a || sobre) { icono(CERRAR, rx + rw - 16, y + 17, 22, a ? t.cruz : clara); zona(rx + rw - 29, y + 2, 27, 30, cerrar, i); }
            } else if (p->suena || p->callada) T(rx + rw - 10, y + 12, p->callada ? "×" : "♪", MONO, 11, ct);
            if (sobre) globo_de = i, globo_y = oy + (y + 22) * z;
        }
        y += a ? alto + 9 : alto;
    }
    caja = entera; ox = ox_; oy = oy_;
    SDL_RenderSetClipRect(ren, &entero_);
    if (nbajadas && !chica) {  // la última descarga
        Bajada *q = &bajadas[nbajadas - 1];
        for (int i = 0; i < nbajadas; i++) if (bajadas[i].es == VIENE) q = &bajadas[i];
        bool sobre = dentro(x, H - 44, w, 36);
        if (sobre) RR(x, H - 44, w, 36, 9, t.sobre, false);
        gota_llena(x + 16, H - 26, 24, parte_bajada(q), clara);
        cortar_texto(s, sizeof s, q->nombre, INTER, 13, w - 44);
        T(x + 34, H - 21, s, INTER, 13, clara);
        zona(x, H - 44, w, 36, a_pagina, 3);
    }
    if (!chica || !cfg[FORMA]) zona(cfg[LADO] ? 0 : W - 5, 0, 5, H, a_estirar, 0);
    salir(l);
}
static void globo_lateral(void) {  // el título entero, al lado de la barra
    if (globo_de < 0 || globo_de >= ntabs || arrastra) return;
    char s[400];
    const char *que = tab[globo_de]->titulo;
    if (!solo_iconos() && !tab[globo_de]->fijada && ancho(que, INTER, 13) < lat_ancho() - 84) return;
    Lugar_ l = entrar_ventana();
    cortar_texto(s, sizeof s, que, INTER, 13, SDL_min(420, W - 120));
    float w = ancho(s, INTER, 13) + 20, x = cfg[LADO] ? caja_lateral().x - w - 6 : caja_lateral().x + lat_ancho() + 6, y = SDL_clamp(globo_y - 19, 4, H - 32);
    RR(x, y, w, 28, 4, t.borde, false); RR(x + 1, y + 1, w - 2, 26, 3, t.fondo, false);
    T(x + 10, y + 19, s, INTER, 13, t.tinta);
    salir(l);
}
