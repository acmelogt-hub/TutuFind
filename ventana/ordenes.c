// ---------------------------------------------------------------- órdenes: teclas, paleta y botón derecho

static void a_agrandar(int d) { a_zoom(d); }
static void a_ir_pestana(int i) { if (i == 8) ver(ntabs - 1); else if (i < ntabs) ver(i); }
static void a_cerrar_esta(int nada) { (void)nada; cerrar(act); }
static void a_nueva_direccion(int nada) { ed.en = NADA; a_direccion(nada); }
static void a_compacto(int nada) { (void)nada; elegir(COMPACTO, !cfg[COMPACTO]); }
static void a_lugar(int nada) { (void)nada; elegir(PESTANAS, !cfg[PESTANAS]); }
static void a_tema(int i) { elegir(MODO, i); }
static void a_ascii(int nada) { (void)nada; elegir(ASCII, !cfg[ASCII]); }
static void a_ventana_completa(int nada) {
    (void)nada;
    SDL_SetWindowFullscreen(win, SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}
static void a_paleta(int nada);

// Todo lo que TutuFind sabe hacer. La clave es la de «tecla.CLAVE» en tutufind.conf.
static const struct { const char *clave, *titulo, *tecla; Accion f; int arg; } ORDENES[] = {
    {"nueva", "Nueva pestaña", "Ctrl+T", nueva_vacia, 0},
    {"cerrar", "Cerrar la pestaña", "Ctrl+W", a_cerrar_esta, 0},
    {"reabrir", "Reabrir la última cerrada", "Ctrl+Mayús+T", a_reabrir, 0},
    {"siguiente", "Pestaña siguiente", "Ctrl+Tab", a_correr, 1},
    {"anterior", "Pestaña anterior", "Ctrl+Mayús+Tab", a_correr, -1},
    {"pestana1", 0, "Ctrl+1", a_ir_pestana, 0}, {"pestana2", 0, "Ctrl+2", a_ir_pestana, 1}, {"pestana3", 0, "Ctrl+3", a_ir_pestana, 2},
    {"pestana4", 0, "Ctrl+4", a_ir_pestana, 3}, {"pestana5", 0, "Ctrl+5", a_ir_pestana, 4}, {"pestana6", 0, "Ctrl+6", a_ir_pestana, 5},
    {"pestana7", 0, "Ctrl+7", a_ir_pestana, 6}, {"pestana8", 0, "Ctrl+8", a_ir_pestana, 7}, {"ultima", 0, "Ctrl+9", a_ir_pestana, 8},
    {"fijar", "Fijar o soltar la pestaña", "Ctrl+Mayús+P", a_fijar, -1},
    {"silenciar", "Silenciar la pestaña", "Ctrl+M", a_callar, -1},
    {"direccion", "Escribir una dirección", "Ctrl+L", a_nueva_direccion, 0},
    {"recargar", "Recargar la página", "Ctrl+R", recargar, 0}, {"recargar2", 0, "F5", recargar, 0},
    {"atras", "Atrás", "Alt+Izquierda", a_moverse, -1},
    {"adelante", "Adelante", "Alt+Derecha", a_moverse, 1},
    {"buscar", "Buscar en la página", "Ctrl+F", a_buscar_aca, 0},
    {"otra", 0, "F3", a_otra, 1}, {"otra_antes", 0, "Mayús+F3", a_otra, -1},
    {"agrandar", "Agrandar la página", "Ctrl++", a_agrandar, 1},
    {"achicar", "Achicar la página", "Ctrl+-", a_agrandar, -1},
    {"tamano", "Tamaño normal", "Ctrl+0", a_agrandar, 0},
    {"dividir", "Dividir la vista, o juntarla", "Ctrl+Mayús+D", a_dividir, 0},
    {"otro_lado", "Pasar al otro lado", "F6", a_otro_lado, 0},
    {"compacto", "Modo compacto", "Ctrl+Mayús+S", a_compacto, 0},
    {"lectura", "Modo lectura", "F9", a_lectura, 0},
    {"motor", "Cambiar de motor: núcleo o WebKit", "Ctrl+E", cambiar_motor, 0},
    {"motor_siempre", "Usar siempre este motor en este sitio", "", a_motor_siempre, 0},
    {"anuncios", "Bloquear o permitir anuncios en este sitio", "", a_anuncios, 0},
    {"marcar", "Marcar esta página", "Ctrl+D", marcar, 0},
    {"historial", "Historial", "Ctrl+H", a_pagina, 0},
    {"marcadores", "Marcadores", "Ctrl+B", a_pagina, 1},
    {"descargas", "Descargas", "Ctrl+J", a_pagina, 3},
    {"ajustes", "Ajustes", "Ctrl+,", a_pagina, 2},
    {"paleta", 0, "Ctrl+K", a_paleta, 0},
    {"completa", "Pantalla completa", "F11", a_ventana_completa, 0},
    {"lugar", "Pestañas al costado o arriba", "", a_lugar, 0},
    {"ascii", "Prender o apagar el estilo ASCII", "", a_ascii, 0},
    {"tema1", "Tema Tinta", "", a_tema, 0}, {"tema2", "Tema Noche", "", a_tema, 1}, {"tema3", "Tema Papel cálido", "", a_tema, 2},
    {"tema4", "Tema Terminal", "", a_tema, 3}, {"tema5", "Tema Ámbar", "", a_tema, 4}, {"tema6", "Tema Alto contraste", "", a_tema, 5},
    {"tema7", "Tema según la hora", "", a_tema, 6},
    {"importar", "Traer marcadores de otro navegador", "", a_importar, 0},
    {"exportar", "Llevar los marcadores a un archivo", "", a_exportar, 0},
    {"borrar_historial", "Borrar el historial", "", a_borrar, 1},
    {"borrar_sitios", "Borrar cookies y datos de los sitios", "", a_borrar, 0},
    {"salir", "Salir", "Ctrl+Q", a_salir, 0},
};
static struct { int modos; SDL_Keycode k; char dice[40]; bool suya; } combos[N(ORDENES)];  // 1 Ctrl, 2 Mayús, 4 Alt

static const struct { const char *nombre; SDL_Keycode k; } NOMBRES[] = {
    {"Tab", SDLK_TAB}, {"Espacio", SDLK_SPACE}, {"Izquierda", SDLK_LEFT}, {"Derecha", SDLK_RIGHT}, {"Arriba", SDLK_UP}, {"Abajo", SDLK_DOWN},
    {"Inicio", SDLK_HOME}, {"Fin", SDLK_END}, {"RePág", SDLK_PAGEUP}, {"AvPág", SDLK_PAGEDOWN}, {"Supr", SDLK_DELETE}, {"Insertar", SDLK_INSERT}, {"Enter", SDLK_RETURN}};
static bool leer_combo(const char *s, int *modos, SDL_Keycode *k) {
    char b[80], *q = b, *mas;
    copiar(b, sizeof b, s);
    *modos = 0; *k = 0;
    while ((mas = strchr(q, '+')) && mas != q && mas[1]) {
        *mas = 0;
        char *m = recortar(q);
        if (igual(m, "Ctrl")) *modos |= 1; else if (igual(m, "Mayús") || igual(m, "Shift")) *modos |= 2; else if (igual(m, "Alt")) *modos |= 4; else return false;
        q = mas + 1;
    }
    q = recortar(q);
    int f;
    char resto;
    for (int i = 0; i < N(NOMBRES); i++) if (igual(q, NOMBRES[i].nombre)) *k = NOMBRES[i].k;
    if (!*k && (*q == 'F' || *q == 'f') && sscanf(q + 1, "%d%c", &f, &resto) == 1 && f >= 1 && f <= 12) *k = SDLK_F1 + f - 1;
    if (!*k && *q > 32 && *q < 127 && !q[1]) *k = *q >= 'A' && *q <= 'Z' ? *q + 32 : *q;
    // Una letra sola, o con Mayús, es para escribir.
    return *k && ((*modos & 5) || (*k >= SDLK_F1 && *k <= SDLK_F12));
}
static void leer_teclas(void) {
    for (int i = 0; i < N(ORDENES); i++) {
        combos[i].suya = false;
        copiar(combos[i].dice, sizeof combos[i].dice, ORDENES[i].tecla);
        leer_combo(ORDENES[i].tecla, &combos[i].modos, &combos[i].k);
    }
    for (int j = 0; j < nteclas; j++) {
        int i = 0, m;
        SDL_Keycode k;
        while (i < N(ORDENES) && strcmp(ORDENES[i].clave, teclas[j].clave)) i++;
        bool ninguna = igual(teclas[j].valor, "ninguna");
        if (i == N(ORDENES) || (!ninguna && !leer_combo(teclas[j].valor, &m, &k))) {
            snprintf(aviso, sizeof aviso, "tutufind.conf: «tecla.%s = %.60s» no vale; la salteo", teclas[j].clave, teclas[j].valor);
            fprintf(stderr, "tutufind: %s\n", aviso);
            continue;
        }
        combos[i].modos = ninguna ? 0 : m; combos[i].k = ninguna ? 0 : k; combos[i].suya = true;
        copiar(combos[i].dice, sizeof combos[i].dice, ninguna ? "" : teclas[j].valor);
    }
    for (int i = 0; i < N(ORDENES); i++)  // si dos chocan, gana la que eligió el usuario
        for (int j = 0; j < N(ORDENES); j++) {
            if (i == j || !combos[i].k || combos[i].k != combos[j].k || combos[i].modos != combos[j].modos || (combos[j].suya && !combos[i].suya) || (combos[i].suya == combos[j].suya && j < i)) continue;
            snprintf(aviso, sizeof aviso, "tutufind.conf: %s ya no es «%s», porque la usa «%s»", combos[i].dice, ORDENES[j].clave, ORDENES[i].clave);
            fprintf(stderr, "tutufind: %s\n", aviso);
            combos[j].k = 0; combos[j].dice[0] = 0;
        }
}
static int orden_de(SDL_Keysym q) {
    SDL_Keycode k = q.sym;
    int m = (q.mod & KMOD_CTRL ? 1 : 0) | (q.mod & KMOD_SHIFT ? 2 : 0) | (q.mod & KMOD_LALT ? 4 : 0);
    if (q.mod & (KMOD_RALT | KMOD_MODE | KMOD_GUI)) return -1;  // con AltGr se escriben signos
    if (k == SDLK_KP_PLUS || k == SDLK_EQUALS || k == SDLK_PLUS) k = SDLK_PLUS, m &= ~2;
    if (k == SDLK_KP_MINUS) k = SDLK_MINUS;
    if (k >= SDLK_KP_1 && k <= SDLK_KP_9) k = SDLK_1 + (k - SDLK_KP_1);
    if (k == SDLK_KP_0) k = SDLK_0;
    for (int i = 0; i < N(ORDENES); i++) if (combos[i].k && combos[i].k == k && combos[i].modos == m) return i;
    // En un teclado donde los números van con Mayús (como el francés), vale la tecla y no el signo.
    if (m == 1 && q.scancode >= SDL_SCANCODE_1 && q.scancode <= SDL_SCANCODE_9 && !(k >= 'a' && k <= 'z') && !(k >= '0' && k <= '9') && k != SDLK_MINUS && k != SDLK_PLUS) return orden_de((SDL_Keysym){.sym = SDLK_1 + (q.scancode - SDL_SCANCODE_1), .mod = KMOD_LCTRL});
    return -1;
}

// ---- la paleta: un renglón de máquina de escribir donde se pide cualquier cosa

typedef struct { char s[300]; const char *nota; Accion f; int arg; } Hoja_;
static Hoja_ renglones[9];
static int nrenglones;
static void a_un_ajuste(int a) {
    ir_a("tutu://ajustes");
    ir_a_ajuste = a;
}
static void a_paleta(int nada) { (void)nada; menu = false; if (ed.en == PALETA) soltar_ed(); else escribir_en(PALETA, 0, ""); }
static bool coincide(const char *donde, const char *que) {  // cada palabra tiene que estar
    char a[400], b[200], *resto = b, *uno;
    llano(a, sizeof a, donde); llano(b, sizeof b, que);
    while ((uno = strsep(&resto, " "))) if (*uno && !strstr(a, uno)) return false;
    return true;
}
static void sumar_renglon(const char *s, const char *nota, Accion f, int arg) {
    if (nrenglones == N(renglones)) return;
    Hoja_ *q = &renglones[nrenglones++];
    copiar(q->s, sizeof q->s, s);
    q->nota = nota; q->f = f; q->arg = arg;
}
static void llenar_paleta(void) {
    char s[320];
    nrenglones = 0;
    for (int i = 0; i < ntabs && *ed.s; i++) {
        snprintf(s, sizeof s, "%s %.300s", tab[i]->titulo, tab[i]->v[tab[i]->iv].url);
        if (i != act && coincide(s, ed.s) && nrenglones < 4) sumar_renglon(tab[i]->titulo, "pestaña abierta", ver, i);
    }
    for (int i = 0; i < N(ORDENES); i++) if (ORDENES[i].titulo && coincide(ORDENES[i].titulo, ed.s)) sumar_renglon(ORDENES[i].titulo, combos[i].dice, ORDENES[i].f, ORDENES[i].arg);
    for (int a = 0; a < AJUSTES && *ed.s; a++) if (coincide(AJ[a].titulo, ed.s)) sumar_renglon(AJ[a].titulo, "ajuste", a_un_ajuste, a);
}
static void a_renglon(int i) {
    if (i < 0 || i >= nrenglones) return;
    Hoja_ q = renglones[i];
    soltar_ed();
    q.f(q.arg);
    sucio = true;
}
static void a_cerrar_paleta(int nada) { (void)nada; soltar_ed(); }
static void a_nada(int nada) { (void)nada; }
static void dibujar_paleta(void) {
    if (ed.en != PALETA) return;
    llenar_paleta();
    Lugar_ l = entrar_ventana();
    float w = SDL_min(620, W - 40), x = SDL_floorf((W - w) / 2), y = SDL_floorf(SDL_min(120, H * .12f));
    float letra = ancho("0", MONO, 19), h = 62 + 36 * SDL_max(1, nrenglones) + 10;
    char s[400];
    fila = SDL_clamp(fila, 0, SDL_max(0, nrenglones - 1));
    zona(0, 0, W, H, a_cerrar_paleta, 0);
    zona(x, y, w, h, a_nada, 0);
    R(x + 5, y + 5, w, h, mezcla(t.fondo, t.linea, .35f));
    R(x, y, w, h, t.fondo);
    marco(x, y, w, h, 1.5f, t.linea);
    // Cada letra en su lugar, y las que faltan marcadas con un guion.
    int cols = (w - 40) / letra, van = 0;
    for (int i = 0; i < cols; i++) R(x + 20 + i * letra + 1, y + 44, letra - 3, 1, t.palido);
    copiar(s, sizeof s, *ed.s ? ed.s : "");
    T(x + 20, y + 38, s, MONO, 19, t.tinta);
    char antes[400];
    snprintf(antes, sizeof antes, "%.*s", ed.cur, ed.s);
    for (char *q = antes; *q; q++) van += (*q & 0xC0) != 0x80;
    R(x + 20 + van * letra, y + 42, letra - 1, 3, t.rojo);
    if (!*ed.s) T(x + 20 + 2 * letra, y + 38, "¿Qué hago?", MONO, 19, t.palido);
    y += 58;
    if (!nrenglones) T(x + 20, y + 24, "No sé hacer eso.", INTER, 15, t.gris);
    for (int i = 0; i < nrenglones; i++, y += 36) {
        if (dentro(x, y, w, 36) && mouse_movido) fila = i;
        if (i == fila) { R(x + 2, y, w - 4, 36, t.elegido); R(x + 2, y, 3, 36, t.linea); }
        float wn = ancho(renglones[i].nota, MONO, 13);
        cortar_texto(s, sizeof s, renglones[i].s, INTER, 15, w - 60 - wn);
        T(x + 20, y + 24, s, INTER, 15, t.tinta);
        T(x + w - 20 - wn, y + 24, renglones[i].nota, MONO, 13, t.gris);
        zona(x, y, w, 36, a_renglon, i);
    }
    salir(l);
}

// ---- el botón derecho

enum { C_APARTE, C_LADO, C_COPIAR_ENLACE, C_GUARDAR, C_VER_IMAGEN, C_COPIAR_IMAGEN, C_COPIAR, C_CORTAR, C_PEGAR, C_TODO, C_BUSCAR, C_ATRAS, C_ADELANTE, C_RECARGAR, C_MARCAR,
    C_LECTURA, C_ENCONTRAR, C_FIJAR, C_CALLAR, C_JUNTO, C_CERRAR, C_OTRAS };
static struct { bool abierto; float x, y; int n, que[14], pestana; char s[14][120], *enlace, *imagen, *sel; } ctx;
static bool hay_contexto(void) { return ctx.abierto; }
static void cerrar_contexto(void) {
    free(ctx.enlace); free(ctx.imagen); free(ctx.sel);
    memset(&ctx, 0, sizeof ctx);
    sucio = true;
}
static void c_sumar(int que, const char *s) { if (ctx.n < N(ctx.que)) { ctx.que[ctx.n] = que; copiar(ctx.s[ctx.n++], sizeof ctx.s[0], s); } }
static void a_contexto(int i) {
    if (i < 0 || i >= ctx.n) return;
    int que = ctx.que[i], quien = ctx.pestana;
    char *enlace_ = ctx.enlace, *imagen_ = ctx.imagen, *sel_ = ctx.sel;
    ctx.enlace = ctx.imagen = ctx.sel = 0;
    cerrar_contexto();
    Pestana *p = P();
    char nombre[256];
    switch (que) {
    case C_APARTE: { Pestana *esta = p; nueva(enlace_, true); for (int j = 0; j < ntabs; j++) if (tab[j] == esta) ver(j); break; }
    case C_LADO: al_lado(enlace_); break;
    case C_COPIAR_ENLACE: SDL_SetClipboardText(enlace_); break;
    case C_COPIAR_IMAGEN: SDL_SetClipboardText(imagen_); break;
    case C_VER_IMAGEN: nueva(imagen_, true); break;
    case C_GUARDAR:
        if (V()->wk) wk_decir('i', "%d %s", p->num, imagen_);
        else {
            snprintf(nombre, sizeof nombre, "%.*s", (int)strcspn(imagen_ + origen(imagen_), "?#"), imagen_ + origen(imagen_));
            Bajada *q = sumar_bajada(nombre, imagen_, 0);
            if (q) q->casera = V()->casera;
        }
        break;
    case C_COPIAR: a_copiar(0); break;
    case C_CORTAR: wk_decir('E', "%d Cut", p->num); break;
    case C_PEGAR: { p->escrito = true; char *c = SDL_GetClipboardText(); if (c) wk_decir('p', "%s", c); SDL_free(c); wk_decir('E', "%d Paste", p->num); break; }
    case C_TODO: wk_decir('E', "%d SelectAll", p->num); break;
    case C_BUSCAR:
        if (ntabs == N(tab)) { copiar(aviso, sizeof aviso, "Hay demasiadas pestañas abiertas."); break; }
        nueva(0, true); for (char *q = sel_; *q; q++) if ((unsigned char)*q < 32) *q = ' '; abrir(P(), sel_, IR, true); break;
    case C_ATRAS: moverse(-1); break;
    case C_ADELANTE: moverse(1); break;
    case C_RECARGAR: recargar(0); break;
    case C_MARCAR: marcar(0); break;
    case C_LECTURA: a_lectura(0); break;
    case C_ENCONTRAR: a_buscar_aca(0); break;
    case C_FIJAR: a_fijar(quien); break;
    case C_CALLAR: a_callar(quien); break;
    case C_JUNTO: a_pestana_al_lado(quien); break;
    case C_CERRAR: cerrar(quien); break;
    case C_OTRAS: {
        Pestana *esta = tab[quien];
        for (int j = ntabs - 1; j >= 0; j--) if (tab[j] != esta && !tab[j]->fijada) cerrar(j);
        break;
    }
    }
    free(enlace_); free(imagen_); free(sel_);
    sucio = true;
}
static bool es_web(const char *s) { return s && (empieza(s, "http://") || empieza(s, "https://")) && strlen(s) < LARGO; }
static void abrir_contexto(float x, float y, bool editable, const char *enlace_, const char *imagen_, const char *sel_) {
    char s[120], corta[80];
    cerrar_contexto();
    ctx.abierto = true; ctx.x = x; ctx.y = y;
    if (es_web(enlace_)) {
        ctx.enlace = strdup(enlace_);
        c_sumar(C_APARTE, "Abrir en otra pestaña"); c_sumar(C_LADO, "Abrir al lado"); c_sumar(C_COPIAR_ENLACE, "Copiar el enlace");
    }
    if (es_web(imagen_)) {
        ctx.imagen = strdup(imagen_);
        c_sumar(C_VER_IMAGEN, "Ver la imagen aparte"); c_sumar(C_GUARDAR, "Guardar la imagen…"); c_sumar(C_COPIAR_IMAGEN, "Copiar la dirección de la imagen");
    }
    if (editable && *sel_) c_sumar(C_CORTAR, "Cortar");
    if (*sel_) {
        ctx.sel = strdup(sel_);
        c_sumar(C_COPIAR, "Copiar");
        copiar(corta, sizeof corta, sel_);
        for (char *q = corta; *q; q++) if ((unsigned char)*q < 32) *q = ' ';
        char mas[100];
        cortar_texto(mas, sizeof mas, corta, INTER, 14, 130);
        snprintf(s, sizeof s, "Buscar «%s»", mas);
        c_sumar(C_BUSCAR, s);
    }
    if (editable) { c_sumar(C_PEGAR, "Pegar"); c_sumar(C_TODO, "Elegir todo"); }
    if (ctx.n) return;
    if (P()->iv > 0 || P()->wk_atras) c_sumar(C_ATRAS, "Atrás");
    if (P()->iv + 1 < P()->nv || P()->wk_adelante) c_sumar(C_ADELANTE, "Adelante");
    c_sumar(C_RECARGAR, "Recargar");
    if (empieza(V()->url, "tutu://")) return;
    c_sumar(C_ENCONTRAR, "Buscar en la página");
    c_sumar(C_LECTURA, P()->lectura ? "Salir del modo lectura" : "Modo lectura");
    c_sumar(C_MARCAR, buscar_lugar(&marcadores, V()->url) >= 0 ? "Sacar de Marcadores" : "Marcar esta página");
}
static void contexto_de_wk(Pestana *p, float x, float y, bool editable, char *enlace_, char *imagen_, char *sel_) {
    Caja c = panel_de(p);
    if (p == P()) abrir_contexto(c.x + x, c.y + y, editable, enlace_, imagen_, sel_);
}
static void contexto_de_pestana(int i) {
    cerrar_contexto();
    ctx.abierto = true; ctx.x = rmx; ctx.y = rmy; ctx.pestana = i;
    c_sumar(C_FIJAR, tab[i]->fijada ? "Soltar" : "Fijar");
    if (tab[i]->v[tab[i]->iv].wk) c_sumar(C_CALLAR, tab[i]->callada ? "Que suene" : "Silenciar");
    if (tab[i] != P() && tab[i] != otra) c_sumar(C_JUNTO, "Ver al lado de esta");
    c_sumar(C_CERRAR, "Cerrar");
    if (ntabs > 1) c_sumar(C_OTRAS, "Cerrar las demás");
}
static void a_cerrar_contexto(int nada) { (void)nada; cerrar_contexto(); }
static void dibujar_contexto(void) {
    if (!ctx.abierto) return;
    Lugar_ l = entrar_ventana();
    float w = 150, h = 34 * ctx.n + 8;
    for (int i = 0; i < ctx.n; i++) w = SDL_max(w, ancho(ctx.s[i], INTER, 14) + 36);
    float x = SDL_clamp(ctx.x, 2, SDL_max(2, W - w - 2)), y = ctx.y + h > H ? SDL_max(2, ctx.y - h) : ctx.y;
    zona(0, 0, W, H, a_cerrar_contexto, 0);
    R(x + 3, y + 3, w, h, mezcla(t.fondo, t.linea, .35f));
    R(x, y, w, h, t.fondo);
    marco(x, y, w, h, 1, t.borde);
    y += 4;
    for (int i = 0; i < ctx.n; i++, y += 34) {
        if (dentro(x, y, w, 34)) { R(x + 1, y, w - 2, 34, t.elegido); R(x + 1, y, 3, 34, t.linea); }
        T(x + 18, y + 22, ctx.s[i], INTER, 14, t.tinta);
        zona(x, y, w, 34, a_contexto, i);
    }
    salir(l);
}
