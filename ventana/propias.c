static void a_historial(int i) { abrir(P(), historial.l[i].url, IR, false); }
static void a_marcador(int i) { abrir(P(), marcadores.l[i].url, IR, false); }

// Recorta por el medio: conserva el nombre del archivo.
static void cortar_url(char *d, size_t n, const char *url, float tam, float w) {
    char m[LARGO];
    const char *u = empieza(url, "https://") ? url + 8 : url, *fin = strrchr(u, '/'), *raiz = strstr(u, "://");
    raiz = strchr(raiz ? raiz + 3 : u, '/');
    if (ancho(u, MONO, tam) > w && fin && raiz && fin > raiz) {
        snprintf(m, sizeof m, "%.*s/…%s", (int)(raiz - u), u, fin);
        u = m;
    }
    cortar_texto(d, n, u, MONO, tam, w);
}
static void lugares(Lista *l, int cuantos, float x, float y, float w, Accion f, bool raya) {
    char s[512];
    int n = SDL_min(cuantos, l->n);
    float medio = SDL_min(230, w * .49f);
    if (n && raya) R(x, y - 14, 2, 36 * n - 16, t.rojo);
    for (int i = 0; i < n; i++, y += 36) {
        Lugar *q = &l->l[l->n - 1 - i];
        if (y < 60 || y > H + 40) continue;
        cortar_texto(s, sizeof s, q->titulo, INTER, 15, medio - 34);
        T(x + 22, y, s, INTER, 15, t.tinta);
        cortar_url(s, sizeof s, q->url, 13, w - medio);
        T(x + medio, y, s, MONO, 13, t.gris);
        zona(x, y - 22, w, 34, f, l->n - 1 - i);
    }
}
static void a_ruta(int nada) { (void)nada; if (ed.en != RUTA) escribir_en(RUTA, 0, ""); }
static float lista(Lista *l, const char *nombre, const char *nada, Accion f) {
    float w = SDL_min(W - 80, 860), x = SDL_floorf((W - w) / 2), y = 196 - desplaza;
    titulo(x, y, nombre, 32, t.tinta);
    if (l == &marcadores) {
        float a = ancho("Llevar a un archivo", INTER, 14), b = ancho("Traer de otro navegador", INTER, 14);
        enlace(x + w - a, y, "Llevar a un archivo", 14, a_exportar, 0);
        enlace(x + w - a - b - 24, y, "Traer de otro navegador", 14, a_importar, 0);
        if (ed.en == RUTA) {
            y += 40;
            campo_texto(x + 2, y + 6, w - 4, MONO, 15, "La ruta del HTML que exportaste, o soltá el archivo acá");
            R(x, y + 14, w, 2, t.linea);
            zona(x, y - 14, w, 32, a_ruta, 0);
        }
    } else if (l->n) enlace(x + w - ancho("Borrar todo", INTER, 14), y, "Borrar todo", 14, a_borrar, 1);
    if (l->n) lugares(l, l->n, x, y + 56, w, f, false); else T(x, y + 48, nada, INTER, 17, t.gris);
    return 260 + 36 * l->n;
}

static void campo_texto(float x, float y, float w, int cara, float tam, const char *vacio) {
    float cur;
    char antes[LARGO], puntos_[LARGO];
    const char *dice = ed.s;
    int donde = ed.cur;
    if (ed.en == CAMPO && P()->campos[ed.arg].tipo == 'p') {  // una contraseña no se ve: un punto por letra
        size_t n = 0;
        donde = 0;
        for (const char *q = ed.s; *q && n + 4 < sizeof puntos_; q++) if ((*q & 0xC0) != 0x80) { if (q - ed.s < ed.cur) donde += 3; memcpy(puntos_ + n, "•", 3); n += 3; }
        puntos_[n] = 0;
        dice = puntos_;
    }
    copiar(antes, SDL_min((size_t)donde + 1, sizeof antes), dice);
    cur = ancho(antes, cara, tam);
    float corre = SDL_max(0, cur - w + 8);  // lo escrito se corre si no entra
    const char *s = dice;
    while (corre > 0 && *s && ancho(antes, cara, tam) > w - 8) {
        int k = 1;
        while ((s[k] & 0xC0) == 0x80) k++;
        s += k;
        memmove(antes, antes + k, strlen(antes + k) + 1);
    }
    char visible[LARGO];
    cortar_texto(visible, sizeof visible, s, cara, tam, w);
    if (ed.todo && *ed.s) R(x - 1, y - tam, ancho(visible, cara, tam) + 2, tam * 1.35f, t.elegido);
    if (!*ed.s) T(x + 6, y, vacio, cara, tam, t.gris);
    T(x, y, visible, cara, tam, t.tinta);
    if (!ed.todo) cursor(x + ancho(antes, cara, tam), y, tam);
}

static void a_buscar(int nada) { (void)nada; if (ed.en == INICIO) ir_o_buscar(ed.s); }
static void a_escribir_inicio(int nada) { (void)nada; if (ed.en != INICIO) escribir_en(INICIO, 0, ""); }

static void es_dibujo(float x, float y, float w, float h) { if (en_ascii && narte < N(arte)) arte[narte++] = (SDL_FRect){x, y, w, h}; }
// En ASCII, el inicio se corre de a celdas enteras (8×14): así los caracteres salen iguales en cualquier tamaño de ventana.
static float a_celdas(float d, int celda) { return en_ascii ? SDL_roundf(d / celda) * celda : SDL_floorf(d); }

static void logo(float x, float y, float alto, bool cae) {  // el dibujo mide 952×917 y su punta está en (620, 915)
    char n[32];
    bool noche = oscuro, papel = noche && cfg[PAPEL];
    snprintf(n, sizeof n, "logo-%s%s", papel ? "papel" : noche ? "noche" : "tinta", !papel && alto < 300 ? "-220" : "");
    float k = alto / 917;
    if (cfg[DIBUJO] && cae) {  // la ilustración del usuario, entera y centrada en el mismo lugar
        int j = textura(propio[DIBUJO]);
        float f = SDL_min(952 * k / texturas[j].w, alto / texturas[j].h), dw = texturas[j].w * f, dh = texturas[j].h * f;
        SDL_FRect d = px(x + (952 * k - dw) / 2, y + (alto - dh) / 2, dw, dh);
        es_dibujo(x + (952 * k - dw) / 2, y + (alto - dh) / 2, dw, dh);
        teñir(texturas[j].t, BLANCO);
        pegar(texturas[j].t, 0, &d);
        return;
    }
    int i = textura(n);
    SDL_FRect d = px(x - 24 * k, y - 24 * k, 1000 * k, 1141 * k);
    es_dibujo(x - 24 * k, y - 24 * k, 1000 * k, 1141 * k);
    pegar(texturas[i].t, 0, &d);
    if (cfg[DIBUJO]) return;
    int cuadro = SDL_GetTicks() % 5000 / 120;  // cada 5 s cae una gota, en 5 cuadros
    if (!cae || cfg[CAE] || cuadro > 4) return;
    i = textura(noche ? "gota-cuadros-noche" : "gota-cuadros-tinta");
    int w = texturas[i].w / 5;
    SDL_Rect s = {cuadro * w, 0, w, texturas[i].h};
    d = px(x + 620 * k - 15 * alto / 440, y + 855 * k, 30 * alto / 440, 70 * alto / 440);
    pegar(texturas[i].t, &s, &d);
}

static void a_acceso(int i) { ir_o_buscar(accesos[i].url); }
static float inicio(void) {
    bool una = W < 1000, dibujo = cfg[NUEVA] != 1;  // en ventanas angostas, una columna
    float w = SDL_min(469, W - 48), x, y;
    if (una || !dibujo) {
        x = SDL_floorf((W - w) / 2);
        y = 140 - desplaza + (dibujo ? 0 : 60);
        if (dibujo) { logo(SDL_floorf(W / 2.f - 114), y, 220, true); y += 340; } else y += 100;
    } else {
        x = 745 + a_celdas((W - 1440) / 2.f, 8);
        y = 380 + SDL_max(en_ascii ? -84 : -90, a_celdas((H - 900) / 2.f, 14)) - desplaza;
        logo(x - 520, y - 178, 440, true);
        Tmed(x - 109, y + 323, "En Rattle", MONO, 14, t.gris);
    }
    char frase[200];
    cortar_texto(frase, sizeof frase, cfg[FRASE] ? propio[FRASE] : "¿A quién buscas?", MONO, 22, w - 52);
    int i = textura(oscuro ? "logotipo-noche" : "logotipo-tinta");
    float k = w / 469;
    SDL_FRect d = px(x - 12 * k, y - 100 * k, 490 * k, 130 * k);
    es_dibujo(x - 12 * k, y - 100 * k, 490 * k, 130 * k);
    pegar(texturas[i].t, 0, &d);
    if (ed.en == INICIO) campo_texto(x + 2, y + 104, w - 46, MONO, 22, frase);
    else T(x + 8, y + 104, frase, MONO, 22, t.gris);
    R(x, y + 117, w, 2, t.linea);
    icono(FLECHA, x + w - 18, y + 98, 24, t.linea);
    zona(x, y + 76, w - 40, 44, a_escribir_inicio, 0);
    zona(x + w - 40, y + 76, 40, 44, a_buscar, 0);
    if (naccesos) {  // en ASCII también son texto, así que se leen igual
        float ax = x, ay = y + 156;
        for (int i = 0; i < naccesos; i++) {
            float wa = ancho(accesos[i].nombre, MONO, 14);
            if (ax + wa > x + w && ax > x) ax = x, ay += 28;
            T(ax, ay, accesos[i].nombre, MONO, 14, t.enlace);
            subrayar(ax, ay, wa, t.enlace);
            zona(ax - 4, ay - 18, wa + 8, 28, a_acceso, i);
            ax += wa + 22;
        }
        y += ay - (y + 156) + 20;
    }
    if (historial.n) T(x, y + 204, "RECIENTES", MONO, 12, t.gris);
    lugares(&historial, 4, x, y + 240, w, a_historial, true);
    return y + desplaza + 240 + 36 * 4 + 40;
}

static void a_detalles(int nada);
static bool detalles;
static float error(void) {
    Pestana *p = P();
    bool sin_red = (p->codigo == 6 || p->codigo == 7) && !hay_red();
    const char *nombre = sin_red ? "Sin conexión" : p->codigo == 6 ? "No encontramos el sitio" : p->codigo == 7 ? "No se pudo conectar" :
        p->codigo == 28 ? "El sitio tardó demasiado" : p->codigo == 37 ? "No se pudo leer el archivo" : "No se pudo abrir";
    bool una = W < 1000;
    float w = una ? SDL_min(480, W - 48) : 480, x = una ? (W - w) / 2 : W / 2.f - 40, y = una ? 420 : SDL_max(230, H / 2.f - 100);
    x = SDL_floorf(x); y = SDL_floorf(y) - desplaza;
    char s[600], u[LARGO];
    if (una) logo(SDL_floorf(W / 2.f - 114), y - 290, 220, false); else logo(x - 320, y - 72, 220, false);
    titulo(x, y, nombre, 32, t.tinta);
    snprintf(s, sizeof s, "%s", sin_red ? "Esta computadora no tiene red; no pudimos abrir" : p->codigo == 37 ? "No existe, no se puede leer o es demasiado grande:" : p->error);
    if (!sin_red && p->codigo != 37 && *s >= 'a' && *s <= 'z') *s -= 32;
    y += 44;
    for (char *resto = s, linea[600] = "", *pal; (pal = strsep(&resto, " ")) || *linea;) {  // en renglones
        char mas[600];
        snprintf(mas, sizeof mas, "%s%s%s", linea, *linea ? " " : "", pal ? pal : "");
        if (!pal || ancho(mas, INTER, 17) > w) { T(x, y, linea, INTER, 17, t.cuerpo); y += 28; copiar(linea, sizeof linea, pal ? pal : ""); if (!pal) break; }
        else copiar(linea, sizeof linea, mas);
    }
    cortar_texto(u, sizeof u, sin_esquema(V()->url), MONO, 15, w);
    T(x, y, u, MONO, 15, t.tinta);
    y += 52;
    enlace(x, y, "Reintentar", 15, recargar, 0);
    enlace(x + ancho("Reintentar", INTER, 15) + 32, y, detalles ? "Ocultar detalles" : "Ver detalles", 15, a_detalles, 0);
    if (detalles) {
        snprintf(s, sizeof s, p->estado ? "HTTP %d" : "curl %d%s", p->estado ? p->estado : p->codigo, sin_red ? " · sin interfaz de red activa" : "");
        T(x, y + 53, s, MONO, 13, t.gris);
    }
    return y + desplaza + 100;
}
static void a_detalles(int nada) { (void)nada; detalles = !detalles; sucio = true; }

// ---------------------------------------------------------------- panel de ajustes

static void a_opcion(int i) {
    int a = i / 8, o = i % 8;
    if (AJ[a].propia && o == opciones(a) - 1) escribir_en(AJUSTE, a, propio[a]);
    else { if (ed.en == AJUSTE) soltar_ed(); elegir(a, o); }
    free(antes_de_restablecer); antes_de_restablecer = 0;
}
static void a_fabrica(int a) { if (a == SUGIERE) guardar_ajuste(AJ[a].clave, "Historial, Marcadores, Buscador"); else elegir(a, 0); }
static void a_restablecer(int nada) {
    (void)nada;
    char *antes = leer_archivo(config, 0, 1 << 20);
    for (int a = 0; a < AJUSTES; a++) if (cambiado(a)) a_fabrica(a);
    free(antes_de_restablecer);
    antes_de_restablecer = antes;
}
static void a_deshacer(int nada) {
    (void)nada;
    if (antes_de_restablecer) escribir_archivo(config, antes_de_restablecer);
    free(antes_de_restablecer); antes_de_restablecer = 0;
    leer_config();
}

static void goteo(const char *nombre, float x0, float x1, float y, float hueco0, float hueco1, float s, Color c);

static void mini_pestanas(float x, float y, Color barra, Color fondo, const char *tira, float punto) {
    RR(x + 10, y + 12, 108, 14, 3, barra, false);
    if (tira) goteo(tira, x + 10, x + 118, y + 26, punto >= 0 ? x + 18 : 0, punto >= 0 ? x + 62 : 0, .5f, barra);
    if (punto < 0) return;
    RR(x + 18, y + 16, 44, 10, 3, fondo, true);
    if (punto > 0) disco(x + 25, y + 21, punto, t.rojo);
}
static void mini_modo(float x, float y, const Paleta *m) {
    RR(x + 10, y + 10, 108, 44, 4, m->fondo, false);
    RR(x + 10, y + 10, 108, 10, 3, m->barra, true);
    goteo("goteo-mini", x + 10, x + 118, y + 20, 0, 0, .45f, m->barra);
    RR(x + 22, y + 34, 70, 3, 1.5f, luz(m->fondo) < 128 ? m->palido : m->regla, false);
    RR(x + 22, y + 42, 48, 3, 1.5f, luz(m->fondo) < 128 ? m->palido : m->regla, false);
}
static void muestra(int a, int o, float x, float y) {  // el dibujo de cada tarjeta
    if (AJ[a].propia && o == opciones(a) - 1) {
        char s[200];
        if (ed.en == AJUSTE && ed.arg == a) return;
        cortar_texto(s, sizeof s, *propio[a] ? sin_esquema(strrchr(propio[a], '/') && a != NUEVA && a != FRASE && a != SIGNOS ? strrchr(propio[a], '/') + 1 : propio[a]) : AJ[a].propia, INTER, 13, 112);
        Tmed(x + 64, y + 38, s, INTER, 13, t.gris);
        return;
    }
    switch (a) {
    case GOTEO: mini_pestanas(x, y, t.barra, t.fondo, o == 2 ? 0 : o ? "goteo-mini-corto" : "goteo-mini", o ? -1 : 2.2f); break;
    case BARRA:
        if (o == 0) R(x + 14, y + 40, 100, 2, t.linea);
        if (o == 1) { RR(x + 14, y + 20, 100, 24, 3, t.gris, false); RR(x + 15, y + 21, 98, 22, 2, t.fondo, false); }
        if (o == 2) RR(x + 14, y + 20, 100, 24, 12, t.pildora, false);
        RR(x + (int[]){16, 22, 26}[o], y + (o ? 31 : 28), 52, 3, 1.5f, t.palido, false);
        break;
    case TITULOS: Tmed(x + 64, y + (o == 1 ? 46 : 44), "Aa", (int[]){MONOM, SERIF, INTER}[o], o == 1 ? 36 : 30, t.tinta); break;
    case ROJO:
        mini_pestanas(x, y, t.barra, t.fondo, "goteo-mini", o == 2 ? 0 : 4);
        if (o == 1) R(x + 10, y + 46, 64, 2, t.rojo);
        break;
    case NUEVA:
        if (o == 0) {
            int i = textura("icono-40");
            SDL_FRect d = px(x + 12, y + 12, 41.5f, 40);
            pegar(texturas[i].t, 0, &d);
            R(x + 64, y + 40, 50, 1.5f, t.linea);
        }
        if (o == 1) { R(x + 24, y + 40, 80, 1.5f, t.linea); RR(x + 24, y + 30, 40, 3, 1.5f, t.palido, false); }
        break;
    case MODO: {
        Paleta uno = paleta_de(o < 6 ? o : 0), dos = NOCHE;
        mini_modo(x, y, &uno);
        if (o == 6) {  // mitad de día, mitad de noche
            RR(x + 64, y + 10, 54, 44, 4, dos.fondo, false); R(x + 64, y + 10, 50, 10, dos.barra);
            RR(x + 72, y + 34, 30, 3, 1.5f, dos.palido, false); RR(x + 72, y + 42, 22, 3, 1.5f, dos.palido, false);
        }
        break;
    }
    case SIGNOS: Tmed(x + 64, y + 38, (const char *[]){".:-=+*#%@", "░▒▓█", ".:•●"}[o], MONOM, 14, t.tinta); break;
    case PESTANAS:
        RR(x + 14, y + 12, 100, 42, 4, t.regla, false);
        if (o) RR(x + 14, y + 12, 100, 9, 3, t.barra, true); else RR(x + 14, y + 12, 26, 42, 3, t.barra, false);
        break;
    case LADO: RR(x + 14, y + 12, 100, 42, 4, t.regla, false); RR(x + (o ? 88 : 14), y + 12, 26, 42, 3, t.barra, false); break;
    case FORMA: RR(x + 14, y + 12, 100, 42, 4, t.regla, false); RR(x + 14, y + 12, o ? 11 : 32, 42, 3, t.barra, false); break;
    case CELDA: Tmed(x + 64, y + 40, "@%#*", MONOM, (int[]){18, 13, 26}[o], t.tinta); break;
    default: Tmed(x + 64, y + 38, AJ[a].op[o], INTER, 13, t.gris);
    }
}

static float ajustes(void) {
    bool una = W < 1130;  // dos columnas, tan juntas como haga falta
    float paso_x = una ? 0 : SDL_min(640, SDL_floorf((W - 40) / 2)), cada = SDL_min(144, SDL_floorf((una ? SDL_min(610, W - 32) - 30 : paso_x - 30) / 4)), ancho_total = una ? 610 : paso_x * 2 - 50, x0 = SDL_floorf(SDL_max(16, (W - ancho_total) / 2)), y0 = -desplaza;
    titulo(x0 + 30, y0 + 168, "Ajustes", 34, t.tinta);
    T(x0 + 30, y0 + 198, una ? "Los cambios se aplican al instante." : "Cada ajuste es tuyo. Lo marcado es el valor con que llega TutuFind. Los cambios se aplican al instante.", INTER, 14, t.gris);
    const char *s = antes_de_restablecer ? "Deshacer" : "Restablecer todo";
    float xr = x0 + SDL_min(ancho_total, W - 32), w = ancho(s, INTER, 14);
    enlace(xr - w, y0 + 168, s, 14, antes_de_restablecer ? a_deshacer : a_restablecer, 0);
    if (antes_de_restablecer) Tder(xr - w - 8, y0 + 168, "Restablecido ·", INTER, 14, t.gris);
    float y = 0, sigue = y0 + 262;
    for (int a = 0; a < AJUSTES; a++) {
        float x = x0 + (una ? 0 : a % 2 * paso_x);
        if (una || a % 2 == 0) y = sigue;
        if (una || a % 2 == 0) sigue += opciones(a) > 4 || (!una && a + 1 < AJUSTES && opciones(a + 1) > 4) ? 330 : 206;
        if (ir_a_ajuste == a) { V()->y = SDL_max(0, y - y0 - 150); ir_a_ajuste = -1; sucio = true; }
        if (una || a % 2 == 0) R(x0, y - 34, xr - x0, 1, t.regla);
        if (y > H + 60 || y < -160) continue;
        char num[8];
        snprintf(num, sizeof num, "%02d", a + 1);
        T(x, y, num, MONO, 13, t.gris);
        titulo(x + 30, y, AJ[a].titulo, 17, t.tinta);
        T(x + 30, y + 24, AJ[a].nota, INTER, 13, t.gris);
        if (cambiado(a) && a != SUGIERE) enlace(x + 14 + 4 * cada - ancho("Volver al de fábrica", INTER, 13), y, "Volver al de fábrica", 13, a_fabrica, a);
        for (int o = 0; o < opciones(a); o++) {
            float cx = x + 30 + o % 4 * cada, cy = y + 44 + o / 4 * 124, ly = cy + 88;
            bool si = a == SUGIERE ? cfg[a] >> o & 1 : cfg[a] == o, suya = AJ[a].propia && o == opciones(a) - 1;
            RR(cx - si, cy - si, 128 + 2 * si, 64 + 2 * si, 8 + si, si ? t.linea : suya ? t.campo : t.regla, false);
            RR(cx + 1, cy + 1, 126, 62, 7, t.campo, false);
            if (suya && !si) { rayas(cx + 6, cy, 116, 1, 3, 3, t.palido); rayas(cx + 6, cy + 63, 116, 1, 3, 3, t.palido); rayas(cx, cy + 6, 1, 52, 3, 3, t.palido); rayas(cx + 127, cy + 6, 1, 52, 3, 3, t.palido); }
            muestra(a, o, cx, cy);
            if (ed.en == AJUSTE && ed.arg == a && suya) campo_texto(cx + 8, cy + 38, 112, INTER, 13, a == ROJO ? "#C0143C" : a == NUEVA ? "ejemplo.com" : a == FRASE ? "frase" : a == SIGNOS ? ".:+#" : a == MODO ? "nombre" : "/ruta");
            disco(cx + 6, ly - 4.5f, 6.2f, si ? t.linea : t.gris);
            disco(cx + 6, ly - 4.5f, 4.8f, t.fondo);
            if (si) disco(cx + 6, ly - 4.5f, 2.6f, t.linea);
            T(cx + 18, ly, AJ[a].op[o], INTER, 13, t.tinta);
            if (o == 0) T(cx + 18, ly + 18, "por defecto", MONO, 11, t.gris);
            zona(cx, cy, 128, 96, a_opcion, a * 8 + o);
        }
    }
    char ruta[PATH_MAX + 32];
    snprintf(ruta, sizeof ruta, "Todo esto vive en %s", config);
    T(x0 + 30, sigue, ruta, MONO, 13, t.gris);
    T(x0 + 30, sigue + 22, "Ahí también se cambian las teclas, las búsquedas cortas y los accesos del inicio.", INTER, 13, t.gris);
    enlace(x0 + 30, sigue + 56, "Borrar cookies y datos de los sitios", 14, a_borrar, 0);
    enlace(x0 + 330, sigue + 56, "Borrar el historial", 14, a_borrar, 1);
    return sigue + desplaza + 100;
}
