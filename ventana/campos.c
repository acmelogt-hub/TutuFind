// ---------------------------------------------------------------- páginas

static float desplaza;         // de la página que se está dibujando

// Con el JavaScript corriendo, él decide primero qué pasa con un toque; si no lo impide, contesta con lo de siempre.
static bool tocar_guion(int elem) {
    struct Guion *g = P()->js;
    if (!g || !g->pid || !elem) return false;
    g->toque = SDL_GetTicks() | 1;
    decir_de(P(), 'k', elem, "");
    return true;
}
static void a_enlace(int i) {
    Pestana *p = P();
    int e = p->cosas[i].enlace - 1;
    if (!tocar_guion(p->cosas[i].elem) && e >= 0 && e < p->ne) abrir(p, p->enlaces[e], IR, false);
}
static void a_texto(int i) { if (ed.en) soltar_ed(); tocar_guion(P()->cosas[i].elem); }
static void a_enlace_aparte(int i) {
    int antes = act, e = P()->cosas[i].enlace - 1;
    if (e >= 0 && e < P()->ne) { nueva(P()->enlaces[e], true); act = antes; ver(antes); }
}

// ---- los campos de los formularios

static bool escribible(const Campo *k) { return strchr("tpa", k->tipo) && !k->apagado; }
static void enfocar(int i) {
    Campo *k = &P()->campos[i];
    if (strlen(k->valor) >= LARGO) { copiar(aviso, sizeof aviso, "Ese texto es demasiado largo para editarlo acá."); return; }
    escribir_en(CAMPO, i, k->valor);
    ed.todo = false;
}
static void a_campo(int i) {
    Pestana *p = P();
    Campo *k = &p->campos[i];
    if (k->apagado) return;
    if (escribible(k)) {
        if (ed.en != CAMPO || ed.arg != i) enfocar(i);
        tocar_guion(k->elem);
        return;
    }
    if (ed.en) soltar_ed();
    if (k->tipo == 'o') { abierto = i; corrido = SDL_max(0, k->opcion - 4); return; }
    if (k->tipo == 'c') k->marcado = !k->marcado;
    if (k->tipo == 'r') {
        for (int j = 0; j < p->ncampos; j++)
            if (p->campos[j].tipo == 'r' && p->campos[j].form == k->form && !strcmp(p->campos[j].nombre, k->nombre)) p->campos[j].marcado = false;
        k->marcado = true;
    }
    if (!tocar_guion(k->elem) && k->tipo == 's') mandar_formulario(p, k->form, k);
}
static void a_opcion_de(int o) {
    Campo *k = &P()->campos[abierto];
    abierto = -1;
    if (o < 0 || o >= k->nop) return;
    k->opcion = o;
    if (P()->js) P()->js->toque = SDL_GetTicks() | 1;
    decir_de(P(), 'v', k->elem, k->op[o].valor);
}
static void tras_editar(void) {  // lo escrito pasa al campo, y su página se entera
    if (ed.en != CAMPO) return;
    Campo *k = &P()->campos[ed.arg];
    poner_valor(k, ed.s);
    P()->escrito = true;
    decir_de(P(), 'v', k->elem, ed.s);
}

static void campo_texto(float x, float y, float w, int cara, float tam, const char *vacio);
static void cursor(float x, float y, float tam) {
    if (en_ascii) T(x - tam * .3f, y, "|", MONOM, tam, t.linea); else R(x, y - tam * .95f, 1.5f, tam * 1.3f, t.tinta);
}

// Texto de varios renglones, en letra pareja. Si se está escribiendo, muestra la parte del cursor.
static void area_texto(float x, float y, float w, float h, const char *s, int cur) {
    float letra = ancho("0", MONO, 14);
    int cols = SDL_max(1, (int)(w / letra)), filas = SDL_max(1, (int)(h / 22)), f = 0, c = 0, fc = 0, cc = 0;
    for (int vez = 0; vez < 2; vez++) {  // primero dónde está el cursor, después dibuja
        int desde = vez ? SDL_max(0, fc - filas + 1) : 0;
        const char *q = s, *ini = s;
        for (f = c = 0;; q++) {
            if (!vez && q - s == cur) fc = f, cc = c;
            bool letra_ = *q && *q != '\n' && (*q & 0xC0) != 0x80;
            if (!*q || *q == '\n' || (letra_ && c == cols)) {
                char *renglon = strndup(ini, q - ini);
                if (vez && f >= desde && f < desde + filas) T(x, y + (f - desde) * 22, renglon, MONO, 14, t.tinta);
                free(renglon);
                if (!*q) break;
                ini = *q == '\n' ? q + 1 : q;
                f++; c = 0;
            }
            c += letra_;
        }
        if (vez && cur >= 0) cursor(x + cc * letra, y + (fc - desde) * 22, 14);
    }
}

static void pintar_campo(Pestana *p, const Cosa *c, float x, float y) {
    Campo *k = &p->campos[c->k];
    bool foco = ed.en == CAMPO && ed.arg == c->k, boton = strchr("sb", k->tipo);
    float w = c->w, h = c->h;
    char s[LARGO];
    zona(x, y, w, h, a_campo, c->k);
    if (strchr("cr", k->tipo)) {
        Color q = k->marcado ? t.linea : t.gris;
        if (en_ascii) { T(x, y + 14, k->tipo == 'c' ? k->marcado ? "[x]" : "[ ]" : k->marcado ? "(•)" : "( )", MONOM, 13, q); return; }
        if (k->tipo == 'r') { disco(x + 8, y + 9, 8, q); disco(x + 8, y + 9, 6.6f, t.fondo); if (k->marcado) disco(x + 8, y + 9, 4, q); return; }
        RR(x, y + 1, 16, 16, 3, q, false);
        if (!k->marcado) RR(x + 1.4f, y + 2.4f, 13.2f, 13.2f, 2, t.fondo, false);
        else icono(CERRAR, x + 8, y + 9, 18, t.fondo);
        return;
    }
    if (boton) {
        Color q = k->apagado ? t.gris : k->tipo == 's' ? t.barra : t.fondo, letra = k->tipo == 's' || k->apagado ? BLANCO : t.enlace;
        cortar_texto(s, sizeof s, k->rotulo, INTER, 15, w - 12);
        if (en_ascii) {
            char con[LARGO + 8];
            snprintf(con, sizeof con, "[ %s ]", s);
            T(x, y + 22, con, MONOB, SDL_min(14, w / ancho(con, MONOB, 100) * 100), k->apagado ? t.gris : t.enlace);
            return;
        }
        RR(x, y, w, h, 6, k->tipo == 's' ? q : t.borde, false);
        if (k->tipo != 's') RR(x + 1, y + 1, w - 2, h - 2, 5, q, false);
        Tmed(x + w / 2, y + 22, s, INTER, 15, letra);
        return;
    }
    if (en_ascii) {
        if (k->tipo == 'a') subrayar(x, y - 6, w, foco ? t.linea : t.borde);
        subrayar(x, y + h - 10, w, foco ? t.linea : t.borde);
    } else {
        R(x, y, w, h, t.campo);
        R(x, y + h - (foco ? 2 : 1), w, foco ? 2 : 1, foco ? t.linea : t.borde);
    }
    if (k->tipo == 'a') {
        if (*k->valor || foco) area_texto(x + 8, y + 22, w - 16, h - 8, k->valor, foco ? ed.cur : -1);
        else { cortar_texto(s, sizeof s, k->rotulo, INTER, 15, w - 16); T(x + 8, y + 22, s, INTER, 15, t.gris); }
        return;
    }
    if (foco) { campo_texto(x + 8, y + 22, w - 16, INTER, 15, k->rotulo); return; }
    const char *dice = k->tipo == 'f' ? "Archivos: todavía no" : k->tipo == 'o' ? k->nop ? k->op[k->opcion].rotulo : "" : k->valor;
    char tapado[600] = "";
    if (k->tipo == 'p') { for (const char *q = dice; *q && strlen(tapado) < 590; q++) if ((*q & 0xC0) != 0x80) strcat(tapado, "•"); dice = tapado; }
    cortar_texto(s, sizeof s, *dice ? dice : k->rotulo, INTER, 15, w - (k->tipo == 'o' ? 40 : 16));
    T(x + 8, y + 22, s, INTER, 15, !*dice || k->tipo == 'f' ? t.gris : t.tinta);
    if (k->tipo == 'o') T(x + w - 20, y + 22, "↓", MONOM, 14, t.linea);
}

static const Cosa *cosa_de(Pestana *p, int campo) {
    for (int i = 0; i < p->nc; i++) if (p->cosas[i].que == 'f' && p->cosas[i].k == campo) return &p->cosas[i];
    return 0;
}
// Dónde empieza una página: la que elige su ancho o su color llega hasta la barra.
static float arriba(Pestana *p) { return (p->ancha || p->lienzo ? 104 : 116) - V()->y; }
static void a_cerrar_opciones(int nada) { (void)nada; abierto = -1; }
static void dibujar_opciones(Campo *k, float x, float y, float w, float h, Accion elige, Accion nada) {  // cuelga de un campo
    int n = SDL_min(10, k->nop);
    corrido = SDL_clamp(corrido, 0, k->nop - n);
    y += h; w = SDL_max(w, 160);
    if (y + 34 * n > H) y = SDL_max(108, y - h - 34 * n);
    zona(0, 0, W, H, nada, 0);
    R(x, y, w, 34 * n + 1, t.fondo);
    marco(x, y, w, 34 * n + 1, 1, t.borde);
    for (int i = corrido; i < corrido + n; i++, y += 34) {
        char s[400];
        if (dentro(x, y, w, 34)) { R(x + 1, y + 1, w - 2, 33, t.elegido); R(x + 1, y + 1, 3, 33, t.linea); }
        cortar_texto(s, sizeof s, *k->op[i].rotulo ? k->op[i].rotulo : k->op[i].valor, INTER, 15, w - 28);
        T(x + 14, y + 23, s, i == k->opcion ? INTERB : INTER, 15, t.tinta);
        zona(x, y, w, 34, elige, i);
    }
}

// Las fotos no pasan a caracteres, salvo que se pida: se ponen después de todo lo demás.
static void foto(Pestana *p, const Cosa *c, float x, float y) {
    Imagen *m = c->k < 0 ? 0 : &p->img[c->k];
    if (m && m->t) { SDL_FRect d = px(x, y, c->w, c->h); pegar(m->t, 0, &d); }
    else marco(x, y, c->w, c->h, 1, t.regla);
}
static void fotos(void) {
    Pestana *p = P();
    for (int i = 0; i < p->nc && !p->error[0]; i++) {
        Cosa *c = &p->cosas[i];
        float y = arriba(p) + c->y;
        if (c->que == 'i' && y < H && y + c->h > 100) foto(p, c, c->x, y);
    }
}

// Los colores de una página. 0 es el que elegiría TutuFind y 1 su tinta; los demás, dos más que 0xRRGGBB.
static int claridad(int c) { c -= 2; return ((c >> 16 & 255) * 299 + (c >> 8 & 255) * 587 + (c & 255) * 114) / 1000; }
static Color color_de(int c) {
    Color q = C(c - 2);
    if (!al_reves) return q;
    // Lo claro pasa a oscuro y al revés, sin cambiar el tono: el blanco queda como el fondo de Noche y el negro como su tinta.
    int mas = 255 - SDL_max(q.r, SDL_max(q.g, q.b)) - SDL_min(q.r, SDL_min(q.g, q.b));
    return (Color){t.fondo.r + (q.r + mas) * (t.tinta.r - t.fondo.r) / 255, t.fondo.g + (q.g + mas) * (t.tinta.g - t.fondo.g) / 255,
        t.fondo.b + (q.b + mas) * (t.tinta.b - t.fondo.b) / 255, 255};
}
static const Paleta *paleta_sobre(bool noche) { return noche != al_reves ? oscuro ? &t : &NOCHE : oscuro ? &TINTA : &t; }

static void pintar_bloque(const Bloque *q, float x, float y) {
    const Paleta *m = paleta_sobre(al_reves ? false : oscuro);
    float r = q->radio;
    int g = q->borde[0][0];
    bool parejo = true;
    for (int i = 1; i < 4; i++) parejo &= q->borde[i][0] == g && q->borde[i][1] == q->borde[0][1];
    Color fondo = q->fondo > 1 ? color_de(q->fondo) : q->fondo ? paleta_sobre(false)->codigo : t.fondo;
#define BORDE(i) (q->borde[i][1] > 1 ? color_de(q->borde[i][1]) : m->tinta)
    if (r > 0 && parejo && g && q->fondo) {
        RR(x, y, q->w, q->h, r, BORDE(0), false);
        RR(x + g, y + g, q->w - 2 * g, q->h - 2 * g, SDL_max(0, r - g), fondo, false);
        return;
    }
    if (q->fondo && r > 0) RR(x, y, q->w, q->h, r, fondo, false);
    else if (q->fondo) R(x, y, q->w, q->h, fondo);
    if (q->borde[0][0]) R(x, y, q->w, q->borde[0][0], BORDE(0));
    if (q->borde[2][0]) R(x, y + q->h - q->borde[2][0], q->w, q->borde[2][0], BORDE(2));
    if (q->borde[3][0]) R(x, y, q->borde[3][0], q->h, BORDE(3));
    if (q->borde[1][0]) R(x + q->w - q->borde[1][0], y, q->borde[1][0], q->h, BORDE(1));
#undef BORDE
}

static int letra_de(const Cosa *c, bool ascii, float *tam) {  // con qué letra va un texto de la página
    bool negra = c->estilo & 2;
    *tam = ascii && c->letra % 3 == 0 ? c->tam * 14 / 17.f : c->tam;
    return (c->letra % 3 == 0 && !ascii ? negra ? INTERB : INTER : negra ? MONOB : ascii || c->letra % 3 == 0 ? MONOM : MONO) | (c->estilo & 4 ? CURSIVA : 0);
}
static float pagina(void) {
    Pestana *p = P();
    if (p->espera && faltan_hojas(p)) return H;  // un momento, para no mostrarla primero sin su estilo
    float y0 = arriba(p);
    bool ascii = en_ascii, viva = p->js && p->js->pid;
    al_reves = oscuro && (!p->lienzo || claridad(p->lienzo) >= 128);
    con_fondos = p->lienzo || p->nb;
    if (p->lienzo) R(0, 0, W, H, color_de(p->lienzo));
    for (int i = 0; i < p->nb; i++) {
        Bloque *q = &p->bloques[i];
        if (y0 + q->y < H + 60 && y0 + q->y + q->h > 60) pintar_bloque(q, q->x, y0 + q->y);
    }
    for (int i = 0; i < p->nc; i++) {
        Cosa *c = &p->cosas[i];
        float x = c->x, y = y0 + c->y;
        if (y > H + 60 || y + c->h < 60) continue;
        if (c->que == 'r') R(x, y, c->w, c->k ? 2 : 1, c->k ? t.linea : t.regla);
        else if (c->que == 'g' && ascii) T(x, y, "::", MONOM, 13, paleta_sobre(c->k)->linea);
        else if (c->que == 'g') gota(x + 4, y - 6, 24, paleta_sobre(c->k)->linea);
        else if (c->que == 'f') {  // en caracteres no lleva fondo propio: toma la paleta que se lee sobre lo que tiene detrás
            int f = p->lienzo;
            for (int j = 0; j < p->nb; j++) {
                Bloque *q = &p->bloques[j];
                if (q->fondo > 1 && q->x <= c->x && q->y <= c->y && q->x + q->w >= c->x + c->w && q->y + q->h >= c->y + c->h) f = q->fondo;
            }
            Paleta antes = t;
            if (ascii && f) t = *paleta_sobre(claridad(f) < 128);
            pintar_campo(p, c, x, y);
            t = antes;
        }
        else if (c->que == 'i') {
            if (!ascii || cfg[IMAGENES]) foto(p, c, x, y);
            if (c->enlace || (viva && c->elem)) zona(x, y, c->w, c->h, c->enlace ? a_enlace : a_texto, i);
        } else {
            const Paleta *m = paleta_sobre(c->estilo & 8);
            Color q = c->color > 1 ? color_de(c->color) : c->color ? m->tinta : c->enlace ? m->enlace : c->estilo & 1 ? m->gris : m->tinta;
            float tam, w;
            int cara = letra_de(c, ascii, &tam);
            if (c->letra == 2) {
                titulo(x, y, c->s, c->tam, q);
                float k = tam_titulo(c->tam);  // el ancho de un título, con sus espacios
                w = ancho(c->s, cara_titulo(), k);
                if (cara_titulo() == MONOM) for (const char *s = c->s; *s; s++) if (*s == ' ') w -= k * .27f;
            } else w = T(x, y, c->s, cara, tam, q);
            if ((c->enlace && !(c->estilo & 16)) || c->estilo & 32) subrayar(x, y, w, q);
            if (c->estilo & 64) R(x, y - tam * .3f, w, 1, q);
            if (c->enlace || (viva && c->elem)) zona(x, y - c->tam, w, c->tam + 8, c->enlace ? a_enlace : a_texto, i);
        }
    }
    return p->alto + 116 + 60;
}
