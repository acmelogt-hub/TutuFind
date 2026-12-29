// ---------------------------------------------------------------- dibujo

enum { INTER, MONO, MONOM, SERIF, INTERB, MONOB, PROPIA, CURSIVA = 16 };  // CURSIVA se suma a otra
static const char *ARCHIVO[] = {"Inter-Regular.otf", "IBMPlexMono-Regular.ttf", "IBMPlexMono-Medium.ttf", "InstrumentSerif-Regular.ttf", "Inter-SemiBold.otf", "IBMPlexMono-Bold.ttf"};
static struct { int cara, px; TTF_Font *f; } fuentes[96];
static int nfuentes;
static struct { char nombre[1130]; SDL_Texture *t; int w, h; } texturas[64];
static int ntexturas;
static SDL_Texture *circulo;

static char *recurso(const char *nombre) {
    static char r[PATH_MAX + 128];
    snprintf(r, sizeof r, "%s/../recursos/%s", aqui, nombre);
    return r;
}

static TTF_Font *fuente(int cara, float tam) {
    int px = SDL_max(1, (int)(tam * E + .5f));
    for (int i = 0; i < nfuentes; i++)
        if (fuentes[i].cara == cara && fuentes[i].px == px) return fuentes[i].f;
    int base = cara & ~CURSIVA;
    TTF_Font *f = TTF_OpenFont(base == PROPIA ? propio[TITULOS] : recurso(ARCHIVO[base]), px);
    if (!f && base == PROPIA) return fuente(MONOM, tam);
    if (!f) { fprintf(stderr, "tutufind: falta %s\n", recurso(ARCHIVO[base])); exit(1); }
    if (cara & CURSIVA) TTF_SetFontStyle(f, TTF_STYLE_ITALIC);
    TTF_SetFontHinting(f, TTF_HINTING_LIGHT_SUBPIXEL);
    TTF_SetFontKerning(f, 0);  // así un texto mide la suma de sus letras, que es lo que calcula el núcleo
    if (nfuentes == N(fuentes)) { TTF_CloseFont(fuentes[0].f); fuentes[0] = fuentes[--nfuentes]; }
    fuentes[nfuentes].cara = cara; fuentes[nfuentes].px = px; fuentes[nfuentes++].f = f;
    return f;
}

// ---- Con el estilo ASCII las formas no se dibujan: se anotan, y de esa lista salen los caracteres (ver pasar_a_ascii).
static bool en_ascii, con_fondos;  // `con_fondos`: la página trae colores de fondo
static Color pincel;
typedef struct { SDL_FRect d; SDL_Rect s; Color c; SDL_Surface *u; Uint32 num; } Forma;  // `u`: el dibujo que se pega, o nada
static Forma *formas;
static int nformas, cabe_formas;

typedef struct { SDL_Surface *u; Uint32 num; int paso; } Copia;  // los puntos de una textura, para leerlos sin ir a la placa
static void soltar_textura(SDL_Texture *x) {
    Copia *q = x ? SDL_GetTextureUserData(x) : 0;
    if (q) { SDL_FreeSurface(q->u); free(q); }
    if (x) SDL_DestroyTexture(x);
}
static Copia *copia_de(SDL_Texture *x) {
    static Uint32 num;
    Copia *q = SDL_GetTextureUserData(x);
    if (q) return q;
    int w = 0, h = 0, paso = 1;
    SDL_QueryTexture(x, 0, 0, &w, &h);
    while (w / paso > 2048 || h / paso > 2048) paso++;  // en caracteres no se nota
    SDL_Rect r = {0, 0, SDL_max(1, w / paso), SDL_max(1, h / paso)};
    SDL_Texture *b = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, r.w, r.h);
    SDL_Surface *u = SDL_CreateRGBSurfaceWithFormat(0, r.w, r.h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!b || !u) { if (b) SDL_DestroyTexture(b); SDL_FreeSurface(u); return 0; }
    SDL_BlendMode modo; Uint8 c[4];
    SDL_Texture *antes = SDL_GetRenderTarget(ren);
    SDL_GetTextureBlendMode(x, &modo); SDL_GetTextureColorMod(x, c, c + 1, c + 2); SDL_GetTextureAlphaMod(x, c + 3);
    SDL_SetTextureBlendMode(x, SDL_BLENDMODE_NONE); SDL_SetTextureColorMod(x, 255, 255, 255); SDL_SetTextureAlphaMod(x, 255);
    SDL_SetRenderTarget(ren, b);
    SDL_RenderCopy(ren, x, 0, 0);
    SDL_RenderReadPixels(ren, 0, SDL_PIXELFORMAT_ARGB8888, u->pixels, u->pitch);
    SDL_SetRenderTarget(ren, antes);
    SDL_DestroyTexture(b);
    SDL_SetTextureBlendMode(x, modo); SDL_SetTextureColorMod(x, c[0], c[1], c[2]); SDL_SetTextureAlphaMod(x, c[3]);
    q = pedir(0, sizeof *q);
    *q = (Copia){u, ++num, paso};
    SDL_SetTextureUserData(x, q);
    return q;
}
static void anotar_forma(Forma f) {
    if (f.d.w <= 0 || f.d.h <= 0 || !f.c.a || f.d.y >= H * E || f.d.y + f.d.h <= 0) return;
    if (nformas == cabe_formas) formas = pedir(formas, (cabe_formas = cabe_formas * 2 + 256) * sizeof *formas);
    formas[nformas++] = f;
}
static void llenar(const SDL_FRect *d) {
    if (en_ascii) anotar_forma((Forma){.d = *d, .c = pincel}); else SDL_RenderFillRectF(ren, d);
}
static void pegar(SDL_Texture *x, const SDL_Rect *s, const SDL_FRect *d) {
    if (!en_ascii) { SDL_RenderCopyF(ren, x, s, d); return; }
    Copia *q = x ? copia_de(x) : 0;
    if (!q) return;
    Forma f = {.d = d ? *d : (SDL_FRect){0, 0, W * E, H * E}, .u = q->u, .num = q->num, .s = {0, 0, q->u->w, q->u->h}};
    if (s) f.s = (SDL_Rect){s->x / q->paso, s->y / q->paso, SDL_max(1, s->w / q->paso), SDL_max(1, s->h / q->paso)};
    SDL_GetTextureColorMod(x, &f.c.r, &f.c.g, &f.c.b); SDL_GetTextureAlphaMod(x, &f.c.a);
    anotar_forma(f);
}

static void soltar_letras(void);
static void soltar_dibujo(void) {  // al cambiar la escala o los ajustes
    soltar_letras();
    while (nfuentes) TTF_CloseFont(fuentes[--nfuentes].f);
    while (ntexturas) soltar_textura(texturas[--ntexturas].t);
}

static bool tema_original(void) {
    return !memcmp(&t.linea, &TINTA.linea, sizeof(Color) - 1) && !memcmp(&t.fondo, &TINTA.fondo, sizeof(Color) - 1) ? true : !memcmp(&t.linea, &NOCHE.linea, sizeof(Color) - 1) && !memcmp(&t.fondo, &NOCHE.fondo, sizeof(Color) - 1);
}
static SDL_Texture *recolorear(SDL_Surface *u) {  // lo azul pasa al acento, lo rojo al rojo, y lo demás a la tinta o al fondo
    SDL_Surface *v = SDL_ConvertSurfaceFormat(u, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(u);
    if (!v) return 0;
    for (int y = 0; y < v->h; y++)
        for (int x = 0; x < v->w; x++) {
            Uint32 *p = (Uint32 *)((char *)v->pixels + y * v->pitch) + x;
            Color q = C(*p);
            int mas = SDL_max(q.r, SDL_max(q.g, q.b)), menos = SDL_min(q.r, SDL_min(q.g, q.b));
            if (!(*p >> 24)) continue;
            Color n = mas - menos < 50 ? (oscuro ? mas > 128 : mas < 128) ? t.tinta : t.fondo : q.r > q.b ? t.rojo : t.linea;
            *p = (*p & 0xFF000000u) | (Uint32)n.r << 16 | (Uint32)n.g << 8 | n.b;
        }
    SDL_Texture *x = SDL_CreateTextureFromSurface(ren, v);
    SDL_FreeSurface(v);
    return x;
}

// Una textura de recursos/, a 1x o 2x según la pantalla, o de una ruta entera.
static int textura(const char *nombre) {
    char r[1100];
    char como[1130];
    snprintf(r, sizeof r, nombre[0] == '/' ? "%s" : "%s@%dx.png", nombre, E > 1.01f ? 2 : 1);
    // Los dibujos de TutuFind son azules: con otro tema toman sus colores.
    bool otros = (empieza(nombre, "logo") || empieza(nombre, "gota-cuadros") || empieza(nombre, "icono-")) && !tema_original();
    snprintf(como, sizeof como, otros ? "%s#%02x%02x%02x%02x%02x%02x" : "%s", r, t.linea.r, t.linea.g, t.linea.b, t.tinta.r, t.tinta.g, t.tinta.b);
    for (int i = 0; i < ntexturas; i++)
        if (!strcmp(texturas[i].nombre, como)) return i;
    SDL_Surface *u = otros ? IMG_Load(recurso(r)) : 0;
    SDL_Texture *x = u ? recolorear(u) : IMG_LoadTexture(ren, nombre[0] == '/' ? nombre : recurso(r));
    if (!x && nombre[0] == '/') return textura("goteo");
    if (!x) { fprintf(stderr, "tutufind: falta %s\n", recurso(r)); exit(1); }
    if (ntexturas == N(texturas)) soltar_textura(texturas[--ntexturas].t);
    copiar(texturas[ntexturas].nombre, sizeof texturas[0].nombre, como);
    texturas[ntexturas].t = x;
    SDL_QueryTexture(x, 0, 0, &texturas[ntexturas].w, &texturas[ntexturas].h);
    return ntexturas++;
}

// Todo se dibuja en un lugar de la ventana: las barras, o una página. `entrar` cambia de lugar, y desde ahí W, H y el
// mouse se miden adentro, a escala `z`. `sobre` son los píxeles de más arriba que no se ven: las páginas empiezan en
// y = 104, estén donde estén, y así no les importa dónde quedó la barra.
typedef struct { float x, y, w, h; } Caja;
typedef struct { int W, H, mx, my; float E, ox, oy, z, techo; Caja caja; } Lugar_;
static float ox, oy, z = 1, techo;  // `techo`: nada de la página se toca por encima de la línea de dirección
static Caja caja;              // lo que se ve de este lugar, medido en la ventana
static bool en_caja(Caja c, float x, float y) { return x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h; }

static void recortar_a(void) {
    if (!ren) return;
    int x = SDL_roundf(ox * EV), y = SDL_roundf(oy * EV), x0 = SDL_roundf(caja.x * EV), y0 = SDL_roundf(caja.y * EV);
    SDL_Rect todo = {x, y, SDL_max(1, SDL_roundf((caja.x + caja.w) * EV) - x), SDL_max(1, SDL_roundf((caja.y + caja.h) * EV) - y)};
    SDL_Rect ve = {x0 - x, y0 - y, SDL_max(1, SDL_roundf((caja.x + caja.w) * EV) - x0), SDL_max(1, SDL_roundf((caja.y + caja.h) * EV) - y0)};
    SDL_RenderSetViewport(ren, &todo);
    SDL_RenderSetClipRect(ren, &ve);
}
static Lugar_ entrar(Caja c, float z_, float sobre) {
    Lugar_ antes = {W, H, mx, my, E, ox, oy, z, techo, caja};
    bool sobre_el = en_caja(c, rmx, rmy);
    caja = c; z = z_; ox = c.x; oy = c.y - sobre * z;
    E = EV * z; W = SDL_max(1, (int)(c.w / z)); H = SDL_max(1, (int)(c.h / z)) + (int)sobre; techo = sobre;
    mx = sobre_el ? (int)((rmx - ox) / z) : -10000; my = sobre_el ? (int)((rmy - oy) / z) : -10000;
    return antes;
}
static void salir(Lugar_ l) { W = l.W; H = l.H; mx = l.mx; my = l.my; E = l.E; ox = l.ox; oy = l.oy; z = l.z; techo = l.techo; caja = l.caja; }

static void color(Color c) { pincel = c; SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a); }
static SDL_FRect px(float x, float y, float w, float h) {
    float a = SDL_roundf(x * E), b = SDL_roundf(y * E);
    return (SDL_FRect){a, b, SDL_max(1, SDL_roundf((x + w) * E) - a), SDL_max(1, SDL_roundf((y + h) * E) - b)};
}
static void R(float x, float y, float w, float h, Color c) {
    SDL_FRect r = px(x, y, w, h);
    color(c);
    llenar(&r);
}
static void teñir(SDL_Texture *x, Color c) { SDL_SetTextureColorMod(x, c.r, c.g, c.b); SDL_SetTextureAlphaMod(x, c.a); }

static void marco(float x, float y, float w, float h, float g, Color c) {
    R(x, y, w, g, c); R(x, y + h - g, w, g, c); R(x, y, g, h, c); R(x + w - g, y, g, h, c);
}
static void rayas(float x, float y, float w, float h, float si, float no, Color c) {
    bool acostada = w > h;
    for (float k = 0; k < (acostada ? w : h); k += si + no)
        acostada ? R(x + k, y, SDL_min(si, w - k), h, c) : R(x, y + k, w, SDL_min(si, h - k), c);
}

// Rectángulo de esquinas redondas; con `arriba`, solo las de arriba.
static void RR(float x, float y, float w, float h, float r, Color c, bool arriba) {
    SDL_FRect q = px(x, y, w, h);
    float e = SDL_min(SDL_min(r * E, q.w / 2), q.h / 2);
    teñir(circulo, c);
    for (int i = 0; i < 4; i++) {
        bool der = i & 1, aba = i & 2;
        SDL_FRect d = {der ? q.x + q.w - e : q.x, aba ? q.y + q.h - e : q.y, e, e};
        SDL_Rect s = {der ? 64 : 0, aba ? 64 : 0, 64, 64};
        if (aba && arriba) { color(c); llenar(&d); }
        else pegar(circulo, &s, &d);
    }
    color(c);
    SDL_FRect medio = {q.x + e, q.y, q.w - 2 * e, q.h}, izq = {q.x, q.y + e, e, q.h - 2 * e}, der = {q.x + q.w - e, q.y + e, e, q.h - 2 * e};
    llenar(&medio); llenar(&izq); llenar(&der);
}
static void disco(float cx, float cy, float r, Color c) {
    SDL_FRect d = {(cx - r) * E, (cy - r) * E, 2 * r * E, 2 * r * E};
    teñir(circulo, c);
    pegar(circulo, 0, &d);
}

enum { ATRAS, ADELANTE, RECARGAR, CERRAR, MAS, MENU, ESTRELLA, LUPA, FLECHA, PUNTO, ARO };
static void icono(int i, float cx, float cy, float lado, Color c) {
    int k = textura("iconos"), a = texturas[k].h;
    SDL_Rect s = {i * a, 0, a, a};
    SDL_FRect d = {SDL_roundf((cx - lado / 2) * E), SDL_roundf((cy - lado / 2) * E), lado * E, lado * E};
    teñir(texturas[k].t, c);
    pegar(texturas[k].t, &s, &d);
}

static void gota(float cx, float cy, float lado, Color c) {
    SDL_Texture *x = texturas[textura("gota")].t;
    SDL_FRect d = {(cx - lado / 2) * E, (cy - lado / 2) * E, lado * E, lado * E};
    teñir(x, c);
    pegar(x, 0, &d);
}

// Con el estilo ASCII, lo de abajo de la línea se dibuja aparte: las formas se pasan a caracteres y los textos esperan.
typedef struct { char *s; float x, y, tam; int cara; Color c; } Texto;
static Texto *espera;
static int nespera, cabe_espera;
static SDL_FRect arte[4];     // dónde hay dibujos: ahí lo macizo es tinta y no fondo
static int narte;

// ---- Cada texto se dibuja una sola vez, en blanco, y queda guardado para teñirlo del color que haga falta. Son grupos
// de cuatro: cuando un grupo se llena, sale el que hace más que no se usa.
typedef struct { char *s; Uint32 firma, uso; int cara, px, w, tw, th; SDL_Texture *t; } Escrito;
static Escrito escritos[1024][4];
static size_t puntos_escritos;     // lo que ocupan, en bytes
static Uint32 vez;                 // va contando los cuadros
#define TOPE_ESCRITOS (24u << 20)

static void soltar_escrito(Escrito *q) {
    if (q->t) { soltar_textura(q->t); puntos_escritos -= (size_t)q->tw * q->th * 4; }
    free(q->s);
    *q = (Escrito){0};
}
static void soltar_letras(void) { for (int i = 0; i < N(escritos); i++) for (int k = 0; k < 4; k++) soltar_escrito(&escritos[i][k]); }
static void aliviar_letras(void) {  // si ocupan demasiado, se van las que no están en pantalla
    for (int i = 0; puntos_escritos > TOPE_ESCRITOS && i < N(escritos); i++)
        for (int k = 0; k < 4; k++) if (escritos[i][k].uso + 1 < vez) soltar_escrito(&escritos[i][k]);
}
static int medir_letras(const char *s, int cara, float tam) {
    int w = 0;
    TTF_SizeUTF8(fuente(cara, tam), s, &w, 0);
    return w;
}
static Escrito *escrito(const char *s, int cara, float tam) {
    int px_ = SDL_max(1, (int)(tam * E + .5f));
    Uint32 h = 2166136261u ^ (Uint32)(cara * 131 + px_);
    for (const char *q = s; *q; q++) h = (h ^ (unsigned char)*q) * 16777619u;
    Escrito *grupo = escritos[(h ^ h >> 15) % N(escritos)], *sale = grupo;
    for (int k = 0; k < 4; k++) {
        Escrito *q = &grupo[k];
        if (q->s && q->firma == h && q->cara == cara && q->px == px_ && !strcmp(q->s, s)) { q->uso = vez; return q; }
        if (!q->s || (sale->s && q->uso < sale->uso)) sale = q;
    }
    soltar_escrito(sale);
    *sale = (Escrito){.s = strdup(s), .firma = h, .uso = vez, .cara = cara, .px = px_, .w = medir_letras(s, cara, tam)};
    return sale;
}
static float ancho(const char *s, int cara, float tam) { return *s ? escrito(s, cara, tam)->w / E : 0; }
static void letras(float x, float y, const char *s, int cara, float tam, Color c) {
    if (!*s) return;
    Escrito *q = escrito(s, cara, tam);
    TTF_Font *f = fuente(cara, tam);
    if (!q->t) {
        SDL_Surface *u = TTF_RenderUTF8_Blended(f, s, BLANCO);
        if (!u) return;
        q->t = SDL_CreateTextureFromSurface(ren, u);
        q->tw = u->w; q->th = u->h;
        SDL_FreeSurface(u);
        if (!q->t) return;
        puntos_escritos += (size_t)q->tw * q->th * 4;
    }
    SDL_FRect d = {SDL_roundf(x * E), SDL_roundf(y * E) - TTF_FontAscent(f), q->tw, q->th};
    teñir(q->t, c);
    pegar(q->t, 0, &d);
}
// Texto con la línea de base en `y`. Devuelve su ancho.
static float T(float x, float y, const char *s, int cara, float tam, Color c) {
    float w = ancho(s, cara, tam);
    if (!en_ascii) { letras(x, y, s, cara, tam, c); return w; }
    if (y < -40 || y > H + 40 || !*s) return w;
    if (nespera == cabe_espera) espera = pedir(espera, (cabe_espera = cabe_espera * 2 + 64) * sizeof *espera);
    espera[nespera++] = (Texto){strdup(s), x, y, tam, cara, c};
    return w;
}
static float Tder(float x, float y, const char *s, int cara, float tam, Color c) { return T(x - ancho(s, cara, tam), y, s, cara, tam, c); }
static float Tmed(float x, float y, const char *s, int cara, float tam, Color c) { return T(x - ancho(s, cara, tam) / 2, y, s, cara, tam, c); }

static int cara_titulo(void) { return (int[]){MONOM, SERIF, INTER, PROPIA}[cfg[TITULOS]]; }
static float tam_titulo(float tam) { return cfg[TITULOS] == 1 ? tam * 1.2f : tam; }
// Los títulos en Plex Mono van palabra por palabra, con un espacio de 0,55 celda.
static void titulo(float x, float y, const char *s, float tam, Color c) {
    int cara = cara_titulo();
    tam = tam_titulo(tam);
    if (cara != MONOM) { T(x, y, s, cara, tam, c); return; }
    char b[LARGO], *resto = b, *p;
    copiar(b, sizeof b, s);
    while ((p = strsep(&resto, " "))) x += T(x, y, p, cara, tam, c) + tam * .33f;
}

static void cortar_texto(char *d, size_t n, const char *s, int cara, float tam, float w) {  // con «…» si no entra
    copiar(d, n - 4, s);
    if (ancho(d, cara, tam) <= w) return;
    size_t entra = 0, no = strlen(d);  // parte al medio hasta dar con lo más largo que entra
    static char prueba[LARGO + 8];
    while (no - entra > 1) {
        size_t k = (entra + no) / 2;
        while (k > entra && (d[k] & 0xC0) == 0x80) k--;
        if (k == entra) { k = (entra + no) / 2; while (k < no && (d[k] & 0xC0) == 0x80) k++; if (k == no) break; }
        snprintf(prueba, sizeof prueba, "%.*s…", (int)k, d);
        if (medir_letras(prueba, cara, tam) / E <= w) entra = k; else no = k;
    }
    strcpy(d + entra, "…");
}

// Pasa a caracteres las formas anotadas, y después pone los textos. Cada renglón de celdas se arma aparte, y solo si las
// formas que lo tocan no son las de algún renglón del cuadro anterior: al desplazar la página, casi todos ya están hechos.
typedef struct { Uint32 fondo, tinta; Uint8 signo; bool con_fondo; } Celda;  // `signo`: 0, nada; si no, su lugar más 1
static struct Trama { Celda *c, *c_antes; Uint64 *firma, *antes; int filas, cols, w, h; SDL_Texture *t; bool vale; } tramas[2];
static const int CELDAS[][2] = {{8, 14}, {6, 10}, {12, 21}};
static int celda_w(void) { return CELDAS[cfg[CELDA]][0]; }
static int celda_h(void) { return CELDAS[cfg[CELDA]][1]; }

static struct { SDL_Surface *t; int n, x[12], w[12], h, px, cual; char de[1024]; } signos = {.cual = -1};  // la rampa, en un solo dibujo
static void preparar_signos(void) {
    static const char *RAMPAS[] = {".:-=+*#%@@|", "░░▒▒▒▓▓▓██│", "...:::•••●|"};
    const char *s = cfg[SIGNOS] == 3 ? propio[SIGNOS] : RAMPAS[cfg[SIGNOS]];
    float tam = celda_h() * 13 / 14.f;
    int px_ = tam * E + .5f, largo = 0, x = 0;
    if (signos.t && signos.px == px_ && !strcmp(signos.de, s)) return;
    SDL_FreeSurface(signos.t);
    SDL_Surface *u[12];
    TTF_Font *f = fuente(MONOM, tam);
    signos.n = 0; signos.h = 1;
    copiar(signos.de, sizeof signos.de, s); signos.px = px_;
    for (const char *q = s; *q && signos.n < 11; q += largo) {
        char uno[8] = "";
        largo = 1;
        while ((q[largo] & 0xC0) == 0x80 && largo < 6) largo++;
        memcpy(uno, q, largo);
        if (!(u[signos.n] = TTF_RenderUTF8_Blended(f, uno, BLANCO))) continue;
        signos.x[signos.n] = x; signos.w[signos.n] = u[signos.n]->w;
        x += u[signos.n]->w + 2;
        signos.h = SDL_max(signos.h, u[signos.n]->h);
        signos.n++;
    }
    SDL_Surface *todo = SDL_CreateRGBSurfaceWithFormat(0, SDL_max(1, x), signos.h, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int i = 0; i < signos.n; i++) {
        SDL_SetSurfaceBlendMode(u[i], SDL_BLENDMODE_NONE);
        SDL_BlitSurface(u[i], 0, todo, &(SDL_Rect){signos.x[i], 0, 0, 0});
        SDL_FreeSurface(u[i]);
    }
    signos.t = todo;
}

// `p` son los puntos del renglón: `w` de ancho y `h` de alto.
static Celda hacer_celda(const Uint32 *p, int w, int h, int k, float M, bool dibujo, Uint32 papel) {
    int cw = celda_w(), ch = celda_h(), x0 = k * cw * M, x1 = SDL_min(w, (int)((k + 1) * cw * M)), y0 = 0, y1 = h;
    Celda c = {0};
    if (x1 <= x0 || y1 <= y0) return c;
    Uint32 fondo = 0, primero = p[y0 * w + x0], distinto = 0;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) distinto |= p[y * w + x] ^ primero;
    if (!distinto) fondo = primero;
    else for (int votos = 0, y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {  // el color de la mayoría
            Uint32 v = p[y * w + x];
            if (!votos) fondo = v;
            votos += v == fondo ? 1 : -1;
        }
    if (dibujo) fondo = papel;
    else if (con_fondos && cfg[UNCOLOR] == 0 && ((fondo ^ papel) & 0xFFFFFF)) c.con_fondo = true;
    c.fondo = fondo;
    if (!dibujo && !distinto) return c;
    int tinta = 0, cx0 = w, cx1 = 0, cy0 = h, cy1 = 0;
    Uint16 cuenta[3][256] = {0};
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            Uint32 v = p[y * w + x];
            int d = 0;
            if (v == fondo) continue;
            for (int s = 0; s < 24; s += 8) d += abs((int)(v >> s & 255) - (int)(fondo >> s & 255));
            if (d <= 25) continue;
            tinta++;
            for (int s = 0; s < 3; s++) cuenta[s][v >> (16 - 8 * s) & 255]++;
            cx0 = SDL_min(cx0, x); cx1 = SDL_max(cx1, x); cy0 = SDL_min(cy0, y); cy1 = SDL_max(cy1, y);
        }
    float lleno = (float)tinta / ((x1 - x0) * (y1 - y0));
    if (lleno < .02f) return c;
    float alto = (cy1 - cy0 + 1) / M, largo = (cx1 - cx0 + 1) / M;
    int i = alto <= 3 && largo > cw * .6f ? 2 : largo <= 3 && alto > ch * .65f ? 10 : SDL_min(9, (int)(lleno * 10)), n = signos.n;
    if (n != 11) i = i == 10 ? n - 1 : i * (n - 1) / 10;  // una rampa propia puede tener menos signos
    for (int s = 0; s < 3; s++) {
        int suma = 0, v = 0;
        while (v < 255 && (suma += cuenta[s][v]) * 2 < tinta) v++;
        c.tinta = c.tinta << 8 | v;
    }
    c.signo = i + 1;
    return c;
}

static Uint32 mezclar(Uint32 abajo, Uint32 c, int a) {  // `a`, de 0 a 255
    a += a >> 7;
    Uint32 rb = abajo & 0xFF00FF, g = abajo & 0x00FF00;
    rb += (((c & 0xFF00FF) - rb) * a) >> 8;
    g += (((c & 0x00FF00) - g) * a) >> 8;
    return 0xFF000000u | (rb & 0xFF00FF) | (g & 0x00FF00);
}
static Uint32 punto_de(const Forma *f, int x, int y, int *a) {  // el color del dibujo en ese lugar, entre sus cuatro puntos más cercanos
    float u = f->s.x + (x + .5f - f->d.x) * f->s.w / f->d.w - .5f, v = f->s.y + (y + .5f - f->d.y) * f->s.h / f->d.h - .5f;
    int iu = SDL_floorf(u), iv = SDL_floorf(v), fu = (u - iu) * 256, fv = (v - iv) * 256, suma[4] = {0};
    for (int k = 0; k < 4; k++) {
        int px_ = SDL_clamp(iu + (k & 1), f->s.x, f->s.x + f->s.w - 1), py = SDL_clamp(iv + (k >> 1), f->s.y, f->s.y + f->s.h - 1);
        Uint32 q = *(Uint32 *)((char *)f->u->pixels + SDL_clamp(py, 0, f->u->h - 1) * f->u->pitch + SDL_clamp(px_, 0, f->u->w - 1) * 4);
        int peso = (k & 1 ? fu : 256 - fu) * (k >> 1 ? fv : 256 - fv);
        for (int s = 0; s < 4; s++) suma[s] += (int)(q >> (8 * s) & 255) * peso >> 8;
    }
    *a = (suma[3] >> 8) * f->c.a / 255;
    return (Uint32)((suma[2] >> 8) * f->c.r / 255) << 16 | (Uint32)((suma[1] >> 8) * f->c.g / 255) << 8 | (Uint32)((suma[0] >> 8) * f->c.b / 255);
}
static SDL_Rect borde_de(const Forma *f) {
    int x = SDL_roundf(f->d.x), y = SDL_roundf(f->d.y);
    return (SDL_Rect){x, y, SDL_max(1, SDL_roundf(f->d.x + f->d.w) - x), SDL_max(1, SDL_roundf(f->d.y + f->d.h) - y)};
}
static void pintar_forma(const Forma *f, Uint32 *p, int w, int y0, int y1) {  // lo que le toca al renglón que va de y0 a y1
    SDL_Rect b = borde_de(f);
    int x0 = SDL_max(0, b.x), x1 = SDL_min(w, b.x + b.w), a = f->c.a;
    Uint32 c = 0xFF000000u | (Uint32)f->c.r << 16 | (Uint32)f->c.g << 8 | f->c.b;
    for (int y = SDL_max(y0, b.y); y < SDL_min(y1, b.y + b.h); y++) {
        Uint32 *q = p + (size_t)(y - y0) * w;
        if (f->u) for (int x = x0; x < x1; x++) { Uint32 v = punto_de(f, x, y, &a); if (a) q[x] = mezclar(q[x], v, a); }
        else if (a == 255) for (int x = x0; x < x1; x++) q[x] = c;
        else for (int x = x0; x < x1; x++) q[x] = mezclar(q[x], c, a);
    }
}
static Uint64 sumar(Uint64 h, const void *p, size_t n) {
    for (const int *q = p; n >= sizeof *q; n -= sizeof *q) h = (h ^ (Uint32)*q++) * 0x100000001B3ull, h ^= h >> 29;
    return h;
}

// `lado`: qué mitad de la vista dividida. Las formas están a escala E; lo que sale se dibuja a la de la pantalla, `real`.
static void pasar_a_ascii(float desde, float real, int lado) {
    static Uint32 *tira;
    static int *tocan, cabe_tocan, cabe_tira;
    struct Trama *q = &tramas[lado];
    float M = E;
    int cw = celda_w(), ch = celda_h(), cols = (W + cw - 1) / cw, filas = (H + ch - 1) / ch, w = W * M, h = H * M;
    int sw = SDL_max(1, (int)(W * real)), sh = SDL_max(1, (int)(H * real)), primera = desde / ch;
    if (q->cols != cols || q->filas != filas || q->w != sw || q->h != sh) {
        q->c = pedir(q->c, (size_t)cols * filas * sizeof *q->c); q->c_antes = pedir(q->c_antes, (size_t)cols * filas * sizeof *q->c);
        q->firma = pedir(q->firma, filas * sizeof *q->firma); q->antes = pedir(q->antes, filas * sizeof *q->antes);
        soltar_textura(q->t);
        q->t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, sw, sh);
        if (q->t) SDL_SetTextureBlendMode(q->t, SDL_BLENDMODE_NONE);
        q->w = sw; q->h = sh; q->cols = cols; q->filas = filas; q->vale = false;
    }
    if (nformas > cabe_tocan) tocan = pedir(tocan, (cabe_tocan = nformas * 2) * sizeof *tocan);
    int alto_max = ch * M + 2;
    if (w * alto_max > cabe_tira) tira = pedir(tira, (size_t)(cabe_tira = w * alto_max) * 4);
    Celda *c = q->c_antes; q->c_antes = q->c; q->c = c;
    Uint64 *firmas = q->antes; q->antes = q->firma; q->firma = firmas;
    int px_antes = signos.px;
    Uint32 *de_antes = signos.t ? signos.t->pixels : 0;
    E = real;
    preparar_signos();
    if (signos.px != px_antes || !signos.t || signos.t->pixels != de_antes) q->vale = false;
    Uint32 papel = 0xFF000000u | (Uint32)(t.fondo.r << 16 | t.fondo.g << 8 | t.fondo.b);
    int ajustes_[] = {papel, con_fondos, cfg[UNCOLOR], signos.n, cols, cw, ch, w};
    Uint64 semilla = sumar(14695981039346656037ull, ajustes_, sizeof ajustes_);
    bool igual = q->vale;
    for (int r = primera; r < filas; r++) {
        int y0 = r * ch * M, y1 = SDL_min(h, (int)((r + 1) * ch * M)), nt = 0;
        Uint64 f_ = semilla;
        for (int i = 0; i < nformas; i++) {
            SDL_Rect b = borde_de(&formas[i]);
            if (b.y >= y1 || b.y + b.h <= y0) continue;
            tocan[nt++] = i;
            // De un color liso importa solo lo que cae en el renglón; de un dibujo, desde dónde está puesto.
            int suyo[] = {b.x, formas[i].u ? b.y - y0 : SDL_max(b.y, y0) - y0, b.w, formas[i].u ? b.h : SDL_min(b.y + b.h, y1) - y0,
                formas[i].c.r << 24 | formas[i].c.g << 16 | formas[i].c.b << 8 | formas[i].c.a, formas[i].num, formas[i].s.x, formas[i].s.y};
            f_ = sumar(f_, suyo, sizeof suyo);
        }
        float medio = r * ch + ch / 2;
        for (int i = 0; i < narte; i++)
            if (medio >= arte[i].y && medio < arte[i].y + arte[i].h) f_ = sumar(f_, (int[]){(int)arte[i].x, (int)arte[i].w, 7}, 12);
        f_ = sumar(f_, (int[]){y1 - y0}, 4);
        q->firma[r] = f_;
        if (q->vale && q->antes[r] == f_) { memcpy(c + (size_t)r * cols, q->c_antes + (size_t)r * cols, cols * sizeof *c); continue; }
        igual = false;
        int vieja = -1;
        for (int k = primera; q->vale && k < filas && vieja < 0; k++) if (q->antes[k] == f_) vieja = k;
        if (vieja >= 0) { memcpy(c + (size_t)r * cols, q->c_antes + (size_t)vieja * cols, cols * sizeof *c); continue; }
        if (y1 <= y0) { memset(c + (size_t)r * cols, 0, cols * sizeof *c); continue; }
        for (size_t i = 0; i < (size_t)w * (y1 - y0); i++) tira[i] = papel;
        for (int i = 0; i < nt; i++) pintar_forma(&formas[tocan[i]], tira, w, y0, y1);
        for (int k = 0; k < cols; k++) {
            bool dibujo = false;
            for (int i = 0; i < narte; i++)
                dibujo |= k * cw + cw / 2 >= arte[i].x && k * cw + cw / 2 < arte[i].x + arte[i].w && medio >= arte[i].y && medio < arte[i].y + arte[i].h;
            c[r * cols + k] = hacer_celda(tira, w, y1 - y0, k, M, dibujo, papel);
        }
    }
    void *sale;
    int paso;
    if (!igual && q->t && !SDL_LockTexture(q->t, 0, &sale, &paso)) {  // los signos se escriben acá, y van juntos a la pantalla
        for (int y = 0; y < sh; y++) { Uint32 *p = (Uint32 *)((char *)sale + (size_t)y * paso); for (int x = 0; x < sw; x++) p[x] = papel; }
        for (int vuelta = 0; vuelta < 2; vuelta++)  // primero los fondos: un signo puede asomarse a la celda de abajo
            for (int r = primera; r < filas; r++)
                for (int k = 0; k < cols; k++) {
                    Celda e = c[r * cols + k];
                    if (vuelta ? !e.signo : !e.con_fondo) continue;
                    int i = e.signo - 1, x0 = vuelta ? (int)(k * cw * E) : (int)SDL_roundf(k * cw * E), y0 = vuelta ? (int)(r * ch * E) : (int)SDL_roundf(r * ch * E);
                    int x1 = SDL_min(sw, vuelta ? x0 + signos.w[i] : (int)SDL_roundf((k + 1) * cw * E)), y1 = SDL_min(sh, vuelta ? y0 + signos.h : (int)SDL_roundf((r + 1) * ch * E));
                    Uint32 v = !vuelta ? e.fondo | 0xFF000000u : cfg[UNCOLOR] ? (Uint32)(t.tinta.r << 16 | t.tinta.g << 8 | t.tinta.b) : e.tinta;
                    for (int y = y0; y < y1; y++) {
                        Uint32 *p = (Uint32 *)((char *)sale + (size_t)y * paso);
                        if (!vuelta) { for (int x = x0; x < x1; x++) p[x] = v; continue; }
                        const Uint32 *g = (Uint32 *)((char *)signos.t->pixels + (y - y0) * signos.t->pitch) + signos.x[i];
                        for (int x = x0; x < x1; x++) if (g[x - x0] >> 24) p[x] = mezclar(p[x], v, g[x - x0] >> 24);
                    }
                }
        SDL_UnlockTexture(q->t);
    }
    q->vale = q->t;
    int corta = SDL_min(sh - 1, (int)SDL_roundf(desde * E));
    if (q->t) SDL_RenderCopy(ren, q->t, &(SDL_Rect){0, corta, sw, sh - corta}, &(SDL_Rect){0, corta, sw, sh - corta});
    for (int i = 0; i < nespera; i++) {
        Texto *q_ = &espera[i];
        int n = 0;
        for (char *s = q_->s; *s; s++) n += (*s & 0xC0) != 0x80;
        float w0 = ancho(q_->s, q_->cara, q_->tam), tam = q_->cara == INTER || q_->cara == SERIF ? SDL_min(q_->tam, w0 / n / .6f) : q_->tam;
        int fx = SDL_clamp((int)((q_->x - 1.5f) * M), 0, w - 1), fy = SDL_clamp((int)((q_->y - 4) * M), 0, h - 1), a;
        Uint32 v = papel;
        for (int k = 0; k < nformas && !cfg[UNCOLOR]; k++) {  // qué color tiene detrás
            SDL_Rect b = borde_de(&formas[k]);
            if (fx < b.x || fy < b.y || fx >= b.x + b.w || fy >= b.y + b.h) continue;
            Uint32 u = formas[k].u ? punto_de(&formas[k], fx, fy, &a) : (a = formas[k].c.a, (Uint32)(formas[k].c.r << 16 | formas[k].c.g << 8 | formas[k].c.b));
            v = mezclar(v, u, a);
        }
        R(q_->x - 1, q_->y - q_->tam * .85f, w0 + 2, q_->tam * 1.05f, C(v & 0xFFFFFF));
        q_->tam = tam;
    }
    for (int i = 0; i < nespera; i++) {
        int base = espera[i].cara & ~CURSIVA;
        base = base == PROPIA ? PROPIA : base == INTERB || base == MONOB ? MONOB : MONOM;
        letras(espera[i].x, espera[i].y, espera[i].s, base | (espera[i].cara & CURSIVA), espera[i].tam, cfg[UNCOLOR] ? t.tinta : espera[i].c);
        free(espera[i].s);
    }
    nespera = narte = nformas = 0;
}
