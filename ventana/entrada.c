static bool sobre_texto(void);
static void estirar_seleccion(void);
static int zona_en(float x, float y) {
    for (int i = nzonas - 1; i >= 0; i--) {
        SDL_FRect r = zonas[i].r;
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return i;
    }
    return -1;
}
static void mover_mouse(int x, int y) {
    static SDL_Cursor *mano, *flecha, *barra, *estira;
    static Pestana *en_web;
    if (!mano) {
        mano = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND); flecha = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_ARROW);
        barra = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_IBEAM); estira = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_SIZEWE);
    }
    bool se_movio = x != rmx || y != rmy;
    rmx = mx = x; rmy = my = y;
    mouse_movido = se_movio;
    if (arrastra) { if (se_movio) arrastrar(); return; }
    if (sel.arrastra) { if (se_movio) estirar_seleccion(); return; }
    Pestana *p = wk_mouse();
    bool sigue = false;  // la pestaña pudo cerrarse mientras tanto
    for (int i = 0; i < ntabs; i++) sigue |= tab[i] == en_web;
    if (en_web && en_web != p) { if (sigue) wk_raton(en_web, 'f', 0, 0, 0); SDL_ShowCursor(SDL_ENABLE); }
    if (p) {
        if (encima >= 0) { encima = -1; sucio = true; }
        if (se_movio || en_web != p) wk_raton(p, 'm', 0, 0, 0);
        wk_cursor();
        en_web = p;
        return;
    }
    en_web = 0;
    int z_ = zona_en(x, y);
    if (z_ != encima) sucio = true;
    encima = z_;
    Accion f = z_ < 0 ? 0 : zonas[z_].f;
    bool escribe = f == a_direccion || f == a_escribir_inicio || f == a_ruta || (f == a_campo && zonas[z_].arg < P()->ncampos && escribible(&P()->campos[zonas[z_].arg]));
    if (!f) escribe = sobre_texto();
    bool nada = !f || f == a_nada || f == a_fondo || f == a_fondo_nada || f == a_texto || f == ver || (f == a_menu && menu) || f == a_cerrar_paleta || f == a_cerrar_contexto;
    SDL_SetCursor(f == a_partir || f == a_estirar ? estira : escribe ? barra : nada ? flecha : mano);
}

// ---- elegir texto de una página del núcleo

static bool letra_bajo_mouse(int *cosa, int *byte, bool justo) {
    Pestana *p = P();
    if (V()->wk || p->error[0] || !p->nc || empieza(V()->url, "tutu://")) return false;
    Lugar_ l = entrar(panel_de(p), zoom_de(p), 104);
    float x = (rmx - ox) / z, y = (rmy - oy) / z - arriba(p);
    bool bien = (!justo || en_caja(caja, rmx, rmy)) && punto_en(p, x, y, cosa, byte);
    if (bien && justo) {
        const Cosa *c = &p->cosas[*cosa];
        bien = y > c->y - c->tam * 1.2f && y < c->y + c->tam * .5f && x > c->x - 6 && x < c->x + ancho_hasta(c, strlen(c->s)) + 6;
    }
    salir(l);
    return bien;
}
static bool sobre_texto(void) { int c, b; return !menu && ed.en != PALETA && letra_bajo_mouse(&c, &b, true); }
static void empezar_seleccion(void) {
    sel.p = 0;
    if (letra_bajo_mouse(&sel.c0, &sel.b0, false) && en_caja(panel_de(P()), rmx, rmy)) { sel.p = P(); sel.c1 = sel.c0; sel.b1 = sel.b0; sel.arrastra = true; }
    sucio = true;
}
static void estirar_seleccion(void) {
    int c, b;
    Caja q = panel_de(P());
    if (sel.p != P()) { sel.arrastra = false; return; }
    if (rmy > q.y + q.h - 20) correr_pagina(28); else if (rmy < q.y + 20) correr_pagina(-28);
    if (letra_bajo_mouse(&c, &b, false)) { sel.c1 = c; sel.b1 = b; sucio = true; }
}

static bool en_otra(void) { return otra && wk.completa < 0 && zona_en(rmx, rmy) < 0 && !menu && !hay_contexto() && en_caja(panel_de(otra), rmx, rmy); }
static void contexto_aca(void) {  // el botón derecho, fuera de WebKit
    int z_ = zona_en(rmx, rmy);
    Accion f = z_ < 0 ? 0 : zonas[z_].f;
    int arg = z_ < 0 ? 0 : zonas[z_].arg;
    Pestana *p = P();
    if (z_ >= 0 && (zonas[z_].boton == 2 || f == cerrar)) { contexto_de_pestana(arg); return; }
    if (f && f != a_enlace && f != a_texto) return;
    if (!en_caja(panel_de(p), rmx, rmy)) return;
    const char *enlace_ = 0, *imagen_ = 0;
    if (f == a_enlace && arg < p->nc && p->cosas[arg].enlace > 0 && p->cosas[arg].enlace <= p->ne) enlace_ = p->enlaces[p->cosas[arg].enlace - 1];
    Lugar_ l = entrar_en(p);
    float x = mx, y = my - arriba(p);
    for (int i = 0; i < p->nc && !empieza(V()->url, "tutu://"); i++) {
        const Cosa *c = &p->cosas[i];
        if (c->que == 'i' && c->k >= 0 && x >= c->x && x < c->x + c->w && y >= c->y && y < c->y + c->h) imagen_ = p->img[c->k].url;
    }
    salir(l);
    char *s = seleccion();
    abrir_contexto(rmx, rmy, false, enlace_, imagen_, s);
    free(s);
}
static void tocar(int boton) {
    if (wk_mouse() && !wk.botones && wk_mouse() == otra) a_otro_lado(0);  // tocar la otra mitad es pasar a usarla
    else if (!wk_mouse() && en_otra()) { a_otro_lado(0); dibujar(); mover_mouse(rmx, rmy); }
    Pestana *p = wk_mouse();
    if (p) {
        if (ed.en) soltar_ed();
        if (aviso[0]) { aviso[0] = 0; sucio = true; }
        if (boton > 3) return;
        wk.botones |= 1 << (boton - 1);
        wk.apretada = p;
        wk_raton(p, 'b', boton, 0, 0);
        return;
    }
    if (boton == SDL_BUTTON_RIGHT && !hay_contexto() && !menu && ed.en != PALETA) { contexto_aca(); return; }
    int z_ = zona_en(rmx, rmy);
    if (z_ < 0) { a_fondo(0); if (boton == SDL_BUTTON_LEFT) empezar_seleccion(); return; }
    Accion f = zonas[z_].f;
    int arg = zonas[z_].arg;
    if (boton == SDL_BUTTON_MIDDLE) {
        if (f == a_enlace) a_enlace_aparte(arg);
        else if (zonas[z_].boton == 2 || f == cerrar) cerrar(arg);
        return;
    }
    if (boton != SDL_BUTTON_LEFT) { if (f == a_cerrar_contexto) f(0); return; }
    if (aviso[0]) aviso[0] = 0;
    if (sel.p) sel.p = 0;
    sucio = true;
    f(arg);
}
static void rueda(float dx, float dy) {
    static float junta;  // un panel táctil manda muchos pedacitos: un paso por cada vuelta entera
    if (SDL_GetModState() & KMOD_CTRL && dy && !hay_contexto()) {
        if (junta * dy < 0) junta = 0;
        junta += dy;
        for (; junta >= 1; junta--) a_zoom(1);
        for (; junta <= -1; junta++) a_zoom(-1);
        return;
    }
    junta = 0;
    Pestana *p = wk_mouse();
    if (p) { wk_raton(p, 'r', 0, -dx, dy); return; }
    if (hay_contexto() || menu || ed.en == PALETA) return;
    if (abierto >= 0 || wk.menu.nop) { corrido -= dy; sucio = true; return; }
    if (al_costado() && en_caja(caja_lateral(), rmx, rmy)) { lat_corrido -= dy * 38; sucio = true; return; }
    correr(en_otra() ? otra : P(), -dy * 84);
}
static void soltaron(const char *ruta) {  // un archivo arrastrado a la ventana
    if (es("tutu://marcadores")) { if (ed.en == RUTA) soltar_ed(); importar_marcadores(ruta); }
    else if (*ruta == '/') { if (empieza(V()->url, "tutu://")) abrir(P(), ruta, IR, false); else nueva(ruta, true); }
    sucio = true;
}

static void insertar(const char *s) {
    if (!ed.en) return;
    if (ed.todo) { ed.s[0] = 0; ed.cur = 0; ed.todo = false; }
    size_t n = strlen(ed.s);
    for (; *s && n + 1 < sizeof ed.s; s++) {
        if (((unsigned char)*s < 32 && !(*s == '\n' && ed.en == CAMPO && P()->campos[ed.arg].tipo == 'a')) || *s == 127) continue;
        memmove(ed.s + ed.cur + 1, ed.s + ed.cur, n++ - ed.cur + 1);
        ed.s[ed.cur++] = *s;
    }
    ed.tocado = true; fila = 0; quiso[0] = no_esta[0] = 0; sucio = true;
    tras_editar();
    if (ed.en == BUSCAR) buscar_esto(ed.s);
}
static void paso(int d) {
    int n = strlen(ed.s);
    do ed.cur += d; while (ed.cur > 0 && ed.cur < n && (ed.s[ed.cur] & 0xC0) == 0x80);
    ed.cur = SDL_clamp(ed.cur, 0, n);
}
static void borrar(int d) {
    if (ed.todo) { ed.s[0] = 0; ed.cur = 0; ed.todo = false; }
    else {
        int a = ed.cur;
        paso(d);
        int desde_ = SDL_min(a, ed.cur), hasta = SDL_max(a, ed.cur);
        memmove(ed.s + desde_, ed.s + hasta, strlen(ed.s + hasta) + 1);
        ed.cur = desde_;
    }
    ed.tocado = true; fila = 0; quiso[0] = no_esta[0] = 0;
    tras_editar();
    if (ed.en == BUSCAR) buscar_esto(ed.s);
}
static void aceptar(void) {
    Sugerencia s[8];
    aviso[0] = 0;
    if (ed.en == BUSCAR) { a_otra(SDL_GetModState() & KMOD_SHIFT ? -1 : 1); return; }
    if (ed.en == PALETA) { llenar_paleta(); a_renglon(SDL_clamp(fila, 0, SDL_max(0, nrenglones - 1))); return; }
    if (ed.en == RUTA) {
        char r_[LARGO], v[LARGO];
        copiar(v, sizeof v, ed.s);
        char *limpio = recortar(v);
        if (empieza(limpio, "file://")) limpio += 7;
        if (empieza(limpio, "~/")) snprintf(r_, sizeof r_, "%s%s", getenv("HOME") ? getenv("HOME") : "", limpio + 1); else copiar(r_, sizeof r_, limpio);
        soltar_ed();
        if (*r_) importar_marcadores(r_);
        return;
    }
    if (ed.en == CAMPO) {  // Enter: un renglón más, o mandar el formulario con su primer botón
        Pestana *p = P();
        Campo *k = &p->campos[ed.arg], *boton = 0;
        if (k->tipo == 'a') { insertar("\n"); return; }
        if (p->js && p->js->pid && k->elem) { p->js->toque = SDL_GetTicks() | 1; decir_de(p, 'n', k->elem, ""); return; }
        for (int i = 0; i < p->ncampos && !boton; i++) if (p->campos[i].form == k->form && p->campos[i].tipo == 's' && !p->campos[i].apagado) boton = &p->campos[i];
        if (k->form) mandar_formulario(p, k->form, boton);
        return;
    }
    if (quiso[0]) { a_quiso(0); return; }
    if (ed.en == DIRECCION && sugerencias(s)) { a_sugerencia(fila); return; }
    if (ed.en == AJUSTE) {
        int a = ed.arg;
        char v[1024];
        copiar(v, sizeof v, ed.s);
        char *limpio = recortar(v);
        if (vale_propio(a, limpio)) { soltar_ed(); guardar_ajuste(AJ[a].clave, limpio); }
        else copiar(aviso, sizeof aviso, a == ROJO ? "Va un color como #C0143C." : a == NUEVA ? "Va una dirección como ejemplo.com." : a == FRASE ? "Va una frase de hasta 80 letras." : a == SIGNOS ? "Van de 3 a 11 signos, sin espacios, del más vacío al más lleno." :
            a == MODO ? "No pude leer ese tema: van fondo, tinta, gris y acento, como #C0143C. Está explicado en README.md." : "No encuentro ese archivo: va la ruta entera, como /home/…");
        return;
    }
    ir_o_buscar(ed.s);
}

static bool editar(SDL_Keycode k, bool ctrl) {
    if (!ed.en) return false;
    switch (k) {
    case SDLK_TAB:
        if (ctrl || ed.en != CAMPO) return false;
        for (int n = P()->ncampos, paso_ = SDL_GetModState() & KMOD_SHIFT ? n - 1 : 1, i = (ed.arg + paso_) % n; i != ed.arg; i = (i + paso_) % n)
            if (escribible(&P()->campos[i])) { enfocar(i); break; }
        return true;
    case SDLK_BACKSPACE: borrar(-1); return true;
    case SDLK_DELETE: borrar(1); return true;
    case SDLK_RETURN: case SDLK_KP_ENTER: aceptar(); return true;
    case SDLK_LEFT: case SDLK_RIGHT:
        if (ed.todo) ed.cur = k == SDLK_LEFT ? 0 : strlen(ed.s); else paso(k == SDLK_LEFT ? -1 : 1);
        ed.todo = false;
        return true;
    case SDLK_HOME: if (!*ed.s) return false; ed.cur = 0; ed.todo = false; return true;
    case SDLK_END: if (!*ed.s) return false; ed.cur = strlen(ed.s); ed.todo = false; return true;
    case SDLK_UP: case SDLK_DOWN: if (ed.en != DIRECCION && ed.en != PALETA) return false; fila = SDL_max(0, fila + (k == SDLK_UP ? -1 : 1)); return true;
    case SDLK_a: if (!ctrl) return true; ed.todo = *ed.s; return true;
    case SDLK_c: case SDLK_x: if (!ctrl) return true; if (ed.todo && !(ed.en == CAMPO && P()->campos[ed.arg].tipo == 'p')) { SDL_SetClipboardText(ed.s); if (k == SDLK_x) borrar(1); } return true;
    case SDLK_v: if (ctrl) { char *s = SDL_GetClipboardText(); if (s) insertar(s); SDL_free(s); } return true;
    }
    return false;
}

static void tecla(SDL_Keysym q) {
    SDL_Keycode k = q.sym;
    bool ctrl = q.mod & KMOD_CTRL, alt = q.mod & KMOD_ALT, may = q.mod & KMOD_SHIFT;
    sucio = true;
    if (k == SDLK_ESCAPE) {
        if (hay_contexto()) cerrar_contexto();
        else if (menu) menu = false;
        else if (abierto >= 0) abierto = -1;
        else if (wk.menu.nop) a_opcion_wk(-1);
        else if (ed.en == BUSCAR) { dejar_de_buscar(); soltar_ed(); }
        else if (ed.en == PALETA) soltar_ed();
        else if (pregunta.f) despreguntar();
        else if (P()->pid) {
            Pestana *p = P();
            frenar(p);
            if (p->volver) {  // se estaba despertando: queda su dirección, para reintentar
                free(V()->url);
                V()->url = p->volver; p->volver = 0;
                copiar(p->error, sizeof p->error, "Frenaste la carga");
            }
        }
        else { quiso[0] = no_esta[0] = aviso[0] = 0; sel.p = 0; soltar_ed(); }
        return;
    }
    if (hay_contexto()) cerrar_contexto();
    if (!alt && editar(k, ctrl)) return;
    int o = orden_de(q);
    if (o >= 0) { ORDENES[o].f(ORDENES[o].arg); return; }
    if (ctrl && k == SDLK_c) { a_copiar(0); return; }
    if (ctrl || alt) return;
    Lugar_ l = entrar_en(P());
    float pantalla = H - 160;
    salir(l);
    switch (k) {
    case SDLK_DOWN: correr_pagina(56); break;
    case SDLK_UP: correr_pagina(-56); break;
    case SDLK_PAGEDOWN: correr_pagina(pantalla); break;
    case SDLK_PAGEUP: correr_pagina(-pantalla); break;
    case SDLK_SPACE: if (!ed.en) correr_pagina(may ? -pantalla : pantalla); break;
    case SDLK_HOME: correr_pagina(-1e9f); break;
    case SDLK_END: correr_pagina(1e9f); break;
    }
}
