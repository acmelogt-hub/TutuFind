// ---------------------------------------------------------------- TutuFind en la terminal: `tutufind-terminal [DIRECCIÓN]`
//
// Es el mismo programa que la ventana: pestañas, cookies, formularios, JavaScript y descargas son los de los otros
// archivos. Acá se cambia lo que se ve y lo que se toca. El núcleo acomoda con letras de una celda de ancho (ver
// `anchos_celda`), y `disponer` pasa cada cosa a un renglón y una columna. `V()->y` se cuenta en renglones.

#include <locale.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <wchar.h>

enum { FUERTE = 1, INCLINADO = 2, RAYADO = 4, TACHADO = 8 };
typedef struct { char s[13]; Uint8 modo, sigue; Uint32 fg, bg; } Cuadrito;  // `sigue`: la segunda mitad de una letra ancha
static Cuadrito *pant, *pant_antes;
static int TC, TF;             // columnas y filas de la terminal
static struct termios como_estaba;
static bool cruda, colores, con_fotos;
static volatile sig_atomic_t cambio_tamano, basta;
static char *va_;              // lo que falta escribir
static size_t nva_, cabe_va;
static int cur_f = -1, cur_c;  // dónde va el cursor, o -1

typedef struct { int f, c, w, h, cosa, modo, arg, orden; Uint32 fg; char *s; Accion fn; } Pieza;
static Pieza *piezas;
static int npiezas, largo_t;   // `largo_t`: renglones de la página
static int foco_t = -1;        // qué pieza está elegida con Tab
static bool ayuda_t;
static int modo_img;           // 0 fotos, 1 caracteres, 2 ninguna
static struct { int f, c, w, h; Accion fn; int arg; const char *url; } toques[1024];
static int ntoques;
static const char *RAMPA = " .:-=+*#%@";

static Uint32 rgb(Color c) { return (Uint32)c.r << 16 | (Uint32)c.g << 8 | c.b; }

// ---- escribir en la terminal

static void sale(const char *s, size_t n) {
    if (nva_ + n > cabe_va) va_ = pedir(va_, cabe_va = (nva_ + n) * 2 + 65536);
    memcpy(va_ + nva_, s, n);
    nva_ += n;
}
static void salef(const char *formato, ...) {
    char b[600];
    va_list a;
    va_start(a, formato);
    int n = vsnprintf(b, sizeof b, formato, a);
    va_end(a);
    sale(b, SDL_clamp(n, 0, (int)sizeof b - 1));
}
static void vaciar_salida(void) {
    for (size_t i = 0; i < nva_ && !basta;) {
        ssize_t k = write(1, va_ + i, nva_ - i);
        if (k > 0) i += k;
        else if (k < 0 && errno == EAGAIN) poll(&(struct pollfd){1, POLLOUT, 0}, 1, 200);
        else if (k < 0 && errno != EINTR) { fuera = true; break; }
    }
    nva_ = 0;
}

// Una letra de `s`: la copia a `d` y dice cuántas celdas ocupa. Lo que una terminal podría obedecer sale como espacio.
static int letra_t(const char **s, char d[8], Uint32 *codigo) {
    const unsigned char *q = (const unsigned char *)*s;
    int n = *q < 0x80 ? 1 : *q >= 0xF0 ? 4 : *q >= 0xE0 ? 3 : *q >= 0xC0 ? 2 : 1;
    Uint32 c = n == 1 ? *q : *q & (0x7F >> n);
    for (int i = 1; i < n; i++) { if ((q[i] & 0xC0) != 0x80) { n = i; c = 0xFFFD; break; } c = c << 6 | (q[i] & 0x3F); }
    if (n == 1 && *q >= 0x80) c = 0xFFFD;
    *s += n;
    if (codigo) *codigo = c;
    if (c < 32 || (c >= 127 && c < 160) || c == 0xFFFD) { strcpy(d, " "); return 1; }
    if ((c >= 0x200B && c <= 0x200F) || (c >= 0x2028 && c <= 0x202E) || (c >= 0x2060 && c <= 0x206F) || c == 0xFEFF || c == 0xAD) { *d = 0; return 0; }
    memcpy(d, q, n); d[n] = 0;
    int w = c < 127 ? 1 : wcwidth(c);
    if (w < 0) { strcpy(d, " "); return 1; }
    return w;
}
static int celdas_de(const char *s) { char d[8]; int n = 0; while (*s) n += letra_t(&s, d, 0); return n; }
static int celdas_hasta(const char *s, int byte) { char d[8]; const char *q = s; int n = 0; while (*q && q - s < byte) n += letra_t(&q, d, 0); return n; }

// Escribe desde (f, c) y sin pasar de `hasta`. Devuelve la columna que sigue.
static int pon_t(int f, int c, int hasta, const char *s, Uint32 fg, Uint32 bg, int modo) {
    hasta = SDL_min(hasta, TC);
    if (f < 0 || f >= TF) return c;
    while (*s) {
        char d[8];
        int w = letra_t(&s, d, 0);
        if (!w) {  // se suma a la anterior
            if (*d && c > 0 && c <= TC) { Cuadrito *q = &pant[f * TC + c - 1]; if (strlen(q->s) + strlen(d) < sizeof q->s) strcat(q->s, d); }
            continue;
        }
        if (c + w > hasta) break;
        if (c >= 0) {
            Cuadrito *q = &pant[f * TC + c];
            *q = (Cuadrito){.modo = modo, .fg = fg, .bg = bg};
            strcpy(q->s, d);
            if (w == 2) q[1] = (Cuadrito){.sigue = 1, .fg = fg, .bg = bg};
        }
        c += w;
    }
    return c;
}
static void llenar_t(int f, int c, int w, Uint32 bg) { for (int i = SDL_max(0, c); i < SDL_min(TC, c + w) && f >= 0 && f < TF; i++) pant[f * TC + i] = (Cuadrito){.s = " ", .fg = bg, .bg = bg}; }
static void cortado_t(int f, int c, int w, const char *s, Uint32 fg, Uint32 bg, int modo) {  // con «…» si no entra
    if (w < 1) return;
    if (celdas_de(s) <= w) pon_t(f, c, c + w, s, fg, bg, modo);
    else pon_t(f, pon_t(f, c, c + w - 1, s, fg, bg, modo), c + w, "…", fg, bg, modo);
}
static void toque(int f, int c, int w, int h, Accion fn, int arg, const char *url) {
    if (ntoques < N(toques)) { toques[ntoques].f = f; toques[ntoques].c = c; toques[ntoques].w = w; toques[ntoques].h = h; toques[ntoques].fn = fn; toques[ntoques].arg = arg; toques[ntoques++].url = url; }
}
static void color_t_(int que, Uint32 c) {
    int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255;
    if (colores) salef("\x1b[%d;2;%d;%d;%dm", que, r, g, b);
    else salef("\x1b[%d;5;%dm", que, abs(r - g) + abs(g - b) < 24 ? r > 244 ? 231 : r < 8 ? 16 : 232 + (r - 8) * 24 / 240 : 16 + 36 * ((r + 25) / 51) + 6 * ((g + 25) / 51) + (b + 25) / 51);
}
static void mandar_pantalla(void) {  // solo lo que cambió
    Uint32 fg = ~0u, bg = ~0u;
    int modo = -1, en = -1;
    sale("\x1b[?2026h\x1b[?25l", 14);
    for (int f = 0; f < TF; f++)
        for (int c = 0; c < TC; c++) {
            Cuadrito *q = &pant[f * TC + c];
            if (!memcmp(q, &pant_antes[f * TC + c], sizeof *q) || q->sigue) continue;
            if (en != f * TC + c) salef("\x1b[%d;%dH", f + 1, c + 1);
            if (modo != q->modo) {
                salef("\x1b[0%s%s%s%sm", q->modo & FUERTE ? ";1" : "", q->modo & INCLINADO ? ";3" : "", q->modo & RAYADO ? ";4" : "", q->modo & TACHADO ? ";9" : "");
                modo = q->modo; fg = bg = ~0u;
            }
            if (fg != q->fg) color_t_(38, fg = q->fg);
            if (bg != q->bg) color_t_(48, bg = q->bg);
            sale(q->s, strlen(q->s));
            Uint32 cod;
            char d[8];
            const char *resto = q->s;
            letra_t(&resto, d, &cod);
            if (*resto || (cod >= 0x590 && cod < 0x1D00) || cod > 0xFFFF) { en = -1; continue; }  // cada terminal mide estas a su modo: se vuelve a ubicar
            en = c + 1 < TC && q[1].sigue ? f * TC + c + 2 : c + 1 < TC ? f * TC + c + 1 : -1;
        }
    memcpy(pant_antes, pant, (size_t)TC * TF * sizeof *pant);
    sale("\x1b[0m", 4);
}

// ---- las páginas, en renglones

static const char *anchos_celda(void) {  // cada letra mide 8 píxeles por celda, sea del tamaño que sea
    static unsigned char tabla[4 * GLIFOS * 2];
    static const int UNA[] = {8000 / 17, 8000 / 15, 8000 / 17, 8000 / 17};
    if (!tabla[' ' * 2]) for (int i = 0; i < 4; i++)
        for (int c = 32; c < GLIFOS; c++) {
            int w = c < 127 ? 1 : SDL_max(0, wcwidth(c)), m = w * UNA[i];
            tabla[(i * GLIFOS + c) * 2] = m; tabla[(i * GLIFOS + c) * 2 + 1] = m >> 8;
        }
    return (char *)tabla;
}
static Pieza *sumar_pieza(Pieza q) {
    if (!(npiezas & 255)) piezas = pedir(piezas, (npiezas + 256) * sizeof *piezas);
    q.orden = npiezas;
    piezas[npiezas] = q;
    return &piezas[npiezas++];
}
static void soltar_piezas(void) { for (int i = 0; i < npiezas; i++) free(piezas[i].s); npiezas = 0; }
static const Cosa *cosas_;
static int altura_de(const Cosa *c) { return c->que == 'i' ? c->y + 14 : c->que == 'f' ? c->y + 22 : c->y; }
static int por_altura(const void *a, const void *b) {
    int i = *(const int *)a, j = *(const int *)b, d = altura_de(&cosas_[i]) - altura_de(&cosas_[j]);
    return d ? d : i - j;
}
static int por_lugar(const void *a, const void *b) {
    const Pieza *p = a, *q = b;
    return p->f != q->f ? p->f - q->f : p->c != q->c ? p->c - q->c : p->orden - q->orden;
}
static void disponer_pagina(Pestana *p) {
    static int *orden;
    int fila_ = 0, antes = 0, bajo = -1, baja_y = 0;  // `bajo`: hasta qué renglón ocupa una imagen, y hasta qué altura de la página
    orden = pedir(orden, (p->nc + 1) * sizeof *orden);
    for (int i = 0; i < p->nc; i++) orden[i] = i;
    cosas_ = p->cosas;
    qsort(orden, p->nc, sizeof *orden, por_altura);
    for (int k = 0; k < p->nc; k++) {
        const Cosa *c = &p->cosas[orden[k]];
        int y = altura_de(c), d = y - antes;
        if (c->que == 'i' && modo_img == 2) continue;
        bool item = c->que == 'g' || (k + 1 < p->nc && p->cosas[orden[k + 1]].que == 'g' && altura_de(&p->cosas[orden[k + 1]]) - y <= 9);
        if (npiezas) fila_ += d <= 9 ? 0 : d <= (item ? 70 : 38) ? 1 : 2;  // los de una lista van juntos
        antes = y;
        if (bajo >= 0 && y > baja_y) { fila_ = SDL_max(fila_, bajo); bajo = -1; }
        Pieza q = {.f = fila_, .c = (c->x + 4) / 8, .h = 1, .cosa = orden[k]};
        if (c->que == 't') q.w = celdas_de(c->s);
        else if (c->que == 'g') q.w = 2;
        else if (c->que == 'r') q.w = SDL_max(1, c->w / 8);
        else if (c->que == 'f') {
            Campo *f = &p->campos[c->k];
            q.w = strchr("cr", f->tipo) ? 3 : SDL_clamp((c->w + 7) / 8, 6, TC - 2);
            if (strchr("sb", f->tipo)) q.w = SDL_max(q.w, celdas_de(*f->valor ? f->valor : f->rotulo) + 4);
            if (f->tipo == 'a') q.h = SDL_clamp(c->h / 22, 2, 10);
        } else if (c->que == 'i') {
            q.w = SDL_clamp((c->w + 7) / 8, 1, SDL_min(TC - 4, 72));
            q.h = SDL_max(1, (int)((float)q.w * c->h / SDL_max(1, c->w) / 2 + .5f));
            int tope_ = SDL_max(4, SDL_min(22, TF - 8));
            if (q.h > tope_) { q.w = SDL_max(1, q.w * tope_ / q.h); q.h = tope_; }
        }
        if (q.h > 1) { bajo = SDL_max(bajo, fila_ + q.h); baja_y = SDL_max(baja_y, c->y + c->h); }
        sumar_pieza(q);
    }
    largo_t = SDL_max(fila_ + 1, bajo);
    // En un mismo renglón nada se pisa: lo que no entra en su lugar se corre a la derecha.
    if (npiezas) qsort(piezas, npiezas, sizeof *piezas, por_lugar);
    int f = -1, sigue = 0;
    const Cosa *ant = 0;
    for (int i = 0; i < npiezas; i++) {
        Pieza *q = &piezas[i];
        const Cosa *c = &p->cosas[q->cosa];
        if (q->f != f) f = q->f, sigue = 0, ant = 0;
        if (q->c < sigue || (ant && q->c == sigue && c->x - ant->x - (ant->que == 't' ? celdas_de(ant->s) * 8 * ant->tam / (ant->letra == 1 ? 15 : 17) : ant->w) > 3))
            q->c = sigue + (ant && c->que == 't' && c->x - ant->x - (ant->que == 't' ? celdas_de(ant->s) * 8 * ant->tam / (ant->letra == 1 ? 15 : 17) : ant->w) > 3);
        sigue = q->c + q->w;
        ant = c;
    }
}

// Las páginas propias se arman con `renglon_t`, que corta por palabras.
static int renglon_t(int f, int c, const char *s, Uint32 fg, int modo, Accion fn, int arg) {
    int ancho_ = SDL_max(10, SDL_min(TC - c - 2, 84));
    char *todo = strdup(s), *resto = todo, *pal;
    char linea[LARGO] = "";
    bool uno = fn;             // lo que se toca va en un solo renglón
    if (uno) { sumar_pieza((Pieza){.f = f, .c = c, .w = SDL_min(ancho_, celdas_de(s)), .h = 1, .cosa = -1, .modo = modo, .fg = fg, .s = strdup(s), .fn = fn, .arg = arg}); free(todo); return f + 1; }
    while ((pal = strsep(&resto, " "))) {
        if (*linea && celdas_de(linea) + 1 + celdas_de(pal) > ancho_) { sumar_pieza((Pieza){.f = f++, .c = c, .w = celdas_de(linea), .h = 1, .cosa = -1, .modo = modo, .fg = fg, .s = strdup(linea)}); *linea = 0; }
        if (strlen(linea) + strlen(pal) + 2 < sizeof linea) { if (*linea) strcat(linea, " "); strcat(linea, pal); }
    }
    if (*linea) sumar_pieza((Pieza){.f = f++, .c = c, .w = celdas_de(linea), .h = 1, .cosa = -1, .modo = modo, .fg = fg, .s = strdup(linea)});
    free(todo);
    return f;
}
static int logo_t(int f, int c, int filas) {  // el dibujo de TutuFind, en caracteres
    static SDL_Surface *u;
    static bool de_noche;
    if (u && de_noche != oscuro) { SDL_FreeSurface(u); u = 0; }
    if (!u) {
        SDL_Surface *v = IMG_Load(recurso((de_noche = oscuro) ? "logo-noche@1x.png" : "logo-tinta@1x.png"));
        if (!v) return f;
        u = SDL_ConvertSurfaceFormat(v, SDL_PIXELFORMAT_ARGB8888, 0);
        SDL_FreeSurface(v);
        if (!u) return f;
    }
    int cols = filas * 2 * u->w / u->h;
    for (int r = 0; r < filas; r++)
        for (int k = 0; k < cols; k++) {
            long a = 0, n = 0, rojo_ = 0, azul = 0, claro = 0;
            for (int y = r * u->h / filas; y < (r + 1) * u->h / filas; y++)
                for (int x = k * u->w / cols; x < (k + 1) * u->w / cols; x++, n++) {
                    Uint32 v = ((Uint32 *)((char *)u->pixels + y * u->pitch))[x];
                    int q = v >> 24, R_ = v >> 16 & 255, G_ = v >> 8 & 255, B_ = v & 255;
                    if (SDL_max(R_, SDL_max(G_, B_)) - SDL_min(R_, SDL_min(G_, B_)) < 50 && (R_ > 128) != oscuro) continue;  // color de fondo
                    a += q;
                    if (R_ > B_ + 40) rojo_ += q; else if (B_ > R_ + 40) azul += q; else claro += q;
                }
            int lleno = n ? SDL_min(9, a * 15 / (n * 255)) : 0;
            if (n && a * 100 > n * 255 * 3 && !lleno) lleno = 1;
            if (!lleno) continue;
            char s[2] = {RAMPA[lleno], 0};
            sumar_pieza((Pieza){.f = f + r, .c = c + k, .w = 1, .h = 1, .cosa = -1, .modo = FUERTE, .s = strdup(s), .fg = rgb(rojo_ > azul && rojo_ > claro ? t.rojo : azul >= claro ? t.linea : t.tinta)});
        }
    return f + filas;
}
static void a_abrir_ventana(int nada);
static void a_escribir_t(int nada) { (void)nada; if (ed.en != INICIO) escribir_en(INICIO, 0, ""); }
static int inicio_f, inicio_c, inicio_w;
static int disponer_propia(void) {
    Uint32 tinta = rgb(t.tinta), gris = rgb(t.gris), enl = rgb(t.enlace), lin = rgb(t.linea);
    int f = 1, c = SDL_max(2, (TC - 84) / 2);
    char s[LARGO + 300];
    Pestana *p = P();
    if (ayuda_t) {
        static const char *AYUDA[][2] = {{"a  Ctrl+L", "escribir una dirección o una búsqueda"}, {"↑ ↓  j k", "un renglón"}, {"espacio  Av/Re Pág", "una pantalla"}, {"g  G", "el comienzo y el final"}, {"c", "el título de la página, salteando los menús"},
            {"Tab  Mayús+Tab", "el enlace o campo que sigue, o el de antes"}, {"Enter", "abrir o usar lo elegido"}, {"o", "abrir lo elegido en otra pestaña"}, {"←  →", "atrás y adelante"}, {"r", "volver a cargar"},
            {"/  n  N", "buscar en la página, la que sigue, la de antes"}, {"t  w  u", "pestaña nueva, cerrarla, reabrirla"}, {"1 … 9  [ ]", "ir a una pestaña"}, {"d", "guardar o sacar de Marcadores"},
            {"H  M  D", "Historial, Marcadores y Descargas"}, {"e", "con el estilo del sitio, o sin él"}, {"i", "imágenes: fotos, en caracteres, ninguna"}, {"y", "copiar la dirección"},
            {"v", "abrir esta página en la ventana"}, {"Esc", "salir de lo que se escribe, o frenar la carga"}, {"q  Ctrl+Q", "salir"}};
        f = renglon_t(f, c, "Teclas", lin, FUERTE, 0, 0) + 1;
        for (int i = 0; i < N(AYUDA); i++) { renglon_t(f, c, AYUDA[i][0], lin, FUERTE, 0, 0); f = renglon_t(f, c + 22, AYUDA[i][1], tinta, 0, 0, 0); }
        return renglon_t(f + 1, c, "También anda el mouse: tocar, la rueda, y el botón del medio para otra pestaña.", gris, 0, 0, 0);
    }
    if (p->error[0]) {
        bool sin_red = (p->codigo == 6 || p->codigo == 7) && !hay_red();
        f = renglon_t(f + 1, c, sin_red ? "Sin conexión" : p->codigo == 6 ? "No encontramos el sitio" : p->codigo == 7 ? "No se pudo conectar" : p->codigo == 28 ? "El sitio tardó demasiado" :
            p->codigo == 37 ? "No se pudo leer el archivo" : "No se pudo abrir", lin, FUERTE, 0, 0) + 1;
        f = renglon_t(f, c, p->error, tinta, 0, 0, 0);
        f = renglon_t(f, c, V()->url, gris, 0, 0, 0) + 1;
        f = renglon_t(f, c, "Reintentar", enl, RAYADO, recargar, 0);
        return empieza(V()->url, "http") ? renglon_t(f, c, "Abrir en la ventana", enl, RAYADO, a_abrir_ventana, 0) : f;
    }
    if (es("tutu://inicio")) {
        int alto = SDL_clamp(TF - 16, 0, 20);
        if (alto >= 8 && TC >= 50) f = logo_t(f, SDL_max(0, (TC - alto * 2) / 2), alto) + 1; else f = 3;
        c = SDL_max(2, (TC - 60) / 2);
        inicio_f = f; inicio_c = c; inicio_w = SDL_min(60, TC - 4);
        f += 3;
        for (int i = 0; i < naccesos; i++) f = renglon_t(f, c, accesos[i].nombre, enl, RAYADO, a_acceso, i);
        for (int i = marcadores.n - 1, n = 0; i >= 0 && n < 6; i--, n++) {
            snprintf(s, sizeof s, "%s", *marcadores.l[i].titulo ? marcadores.l[i].titulo : sin_esquema(marcadores.l[i].url));
            f = renglon_t(f, c, s, enl, RAYADO, a_marcador, i);
        }
        return f + 1;
    }
    bool h = es("tutu://historial"), m = es("tutu://marcadores");
    if (h || m) {
        Lista *l = h ? &historial : &marcadores;
        f = renglon_t(f, c, h ? "Historial" : "Marcadores", lin, FUERTE, 0, 0) + 1;
        if (!l->n) return renglon_t(f, c, h ? "Todavía no abriste ninguna página." : "Todavía no guardaste ninguna página. La tecla d guarda la que estés viendo.", gris, 0, 0, 0);
        for (int i = l->n - 1, n = 0; i >= 0 && n < 300; i--, n++) {
            f = renglon_t(f, c, *l->l[i].titulo ? l->l[i].titulo : l->l[i].url, enl, RAYADO, h ? a_historial : a_marcador, i);
            snprintf(s, sizeof s, "%.*s", TC > 90 ? 80 : SDL_max(8, TC - 8), sin_esquema(l->l[i].url));
            f = renglon_t(f, c + 2, s, gris, 0, 0, 0);
        }
        return f;
    }
    if (es("tutu://descargas")) {
        f = renglon_t(f, c, "Descargas", lin, FUERTE, 0, 0) + 1;
        if (!nbajadas) return renglon_t(f, c, "Acá va a aparecer lo que bajes. Antes de guardar algo, siempre te pregunto.", gris, 0, 0, 0);
        for (int i = nbajadas - 1; i >= 0; i--) {
            Bajada *b = &bajadas[i];
            char van[40], de[40];
            tamano(van, sizeof van, b->van); tamano(de, sizeof de, b->total);
            f = renglon_t(f, c, b->nombre, tinta, FUERTE, 0, 0);
            snprintf(s, sizeof s, b->es == VIENE ? b->total > 0 ? "%s de %s" : "%s" : "%s", b->es == VIENE ? van : b->es == LISTO ? b->ruta : b->es == PIDE ? "espera tu respuesta" : b->por, de);
            f = renglon_t(f, c + 2, s, gris, 0, 0, 0);
            if (b->es == VIENE) f = renglon_t(f, c + 2, "Frenar", enl, RAYADO, a_cancelar_bajada, b->id);
        }
        return f;
    }
    if (es("tutu://ajustes")) {
        f = renglon_t(f, c, "Ajustes", lin, FUERTE, 0, 0) + 1;
        f = renglon_t(f, c, "Los ajustes son los mismos de la ventana. Se cambian ahí, o en este archivo:", tinta, 0, 0, 0);
        f = renglon_t(f, c, config, gris, 0, 0, 0);
    }
    return f;
}

static bool propia_t(void) { return ayuda_t || P()->error[0] || empieza(V()->url, "tutu://"); }
static void disponer(void) {
    static struct { Pestana *p; Uint32 cuando; int cols, filas, img; const Cosa *cosas; int nc; } hecho;
    Pestana *p = P();
    if (propia_t()) { hecho.p = 0; soltar_piezas(); largo_t = disponer_propia(); }
    else if (hecho.p != p || hecho.cuando != acomodado || hecho.cols != TC || hecho.filas != TF || hecho.img != modo_img || hecho.cosas != p->cosas || hecho.nc != p->nc) {
        soltar_piezas();
        disponer_pagina(p);
        hecho.p = p; hecho.cuando = acomodado; hecho.cols = TC; hecho.filas = TF; hecho.img = modo_img; hecho.cosas = p->cosas; hecho.nc = p->nc;
    }
    if (foco_t >= npiezas) foco_t = -1;
}

// Entre un cuadro y la tecla que sigue la página pudo cambiar. Antes de cada una: las piezas se rehacen, y lo que se
// podía tocar deja de valer hasta el próximo cuadro.
static struct { Pestana *p; Uint32 cuando; const Cosa *cosas; int nc, ntabs, act; bool propia; } dibujado;
static bool vale_lo_dibujado(void) { return dibujado.p == P() && dibujado.cuando == acomodado && dibujado.ntabs == ntabs && dibujado.act == act && dibujado.propia == propia_t() && dibujado.cosas == P()->cosas && dibujado.nc == P()->nc; }
static void al_dia(void) {
    if (vale_lo_dibujado()) return;
    disponer();
    ntoques = 0;
}

// ---- imágenes: puntos de verdad en las terminales que los muestran (kitty, Ghostty), y si no, medias celdas de color

static void achicar(const Imagen *m, int w, int h, unsigned char *d) {  // el promedio de lo que cae en cada punto, sobre el fondo
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            long s[3] = {0}, a = 0, n = 0;
            int y0 = (long)y * m->ph / h, y1 = SDL_max(y0 + 1, (long)(y + 1) * m->ph / h), x0 = (long)x * m->pw / w, x1 = SDL_max(x0 + 1, (long)(x + 1) * m->pw / w);
            int py = SDL_max(1, (y1 - y0) / 4), px_ = SDL_max(1, (x1 - x0) / 4);
            for (int j = y0; j < y1; j += py) for (int i = x0; i < x1; i += px_, n++) {
                const unsigned char *q = m->puntos + ((size_t)j * m->pw + i) * 4;
                for (int k = 0; k < 3; k++) s[k] += q[k] * q[3];
                a += q[3];
            }
            Uint8 f[3] = {t.fondo.r, t.fondo.g, t.fondo.b};
            for (int k = 0; k < 3; k++) d[(y * w + x) * 3 + k] = (s[k] + f[k] * (255 * n - a)) / (255 * n);
        }
}
static int cel_w = 10, cel_h = 20;   // lo que mide una celda, en puntos
static Uint32 nfoto = 1000;
static void mandar_foto(Imagen *m, int w, int h) {
    static const char L[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int pw = SDL_min(w * cel_w, SDL_max(m->pw, w)), ph = SDL_min(h * cel_h, SDL_max(m->ph, h));
    size_t n = (size_t)pw * ph * 3, k = 0;
    unsigned char *d = pedir(0, n + 3);
    achicar(m, pw, ph, d);
    d[n] = d[n + 1] = d[n + 2] = 0;
    char *b = pedir(0, n / 3 * 4 + 8);
    for (size_t i = 0; i < n; i += 3) {  // `n` es múltiplo de 3
        Uint32 v = d[i] << 16 | d[i + 1] << 8 | d[i + 2];
        b[k++] = L[v >> 18]; b[k++] = L[v >> 12 & 63]; b[k++] = L[v >> 6 & 63]; b[k++] = L[v & 63];
    }
    if (m->foto) salef("\x1b_Ga=d,d=I,i=%u,q=2\x1b\\", m->foto);
    m->foto = nfoto++; m->fw = w; m->fh = h; m->fpw = pw; m->fph = ph;
    for (size_t i = 0; i < k; i += 4096) {
        size_t va = SDL_min((size_t)4096, k - i);
        if (!i) salef("\x1b_Ga=t,f=24,q=2,i=%u,s=%d,v=%d,m=%d;", m->foto, pw, ph, i + va < k); else salef("\x1b_Gm=%d,q=2;", i + va < k);
        sale(b + i, va);
        sale("\x1b\\", 2);
    }
    free(b); free(d);
}
static struct { Uint32 foto; int f, c, w, h, desde; } puestas[64], puestas_antes[64];
static int npuestas, npuestas_antes;
static void soltar_puntos(Imagen *m) {
    free(m->puntos); m->puntos = 0;
    if (en_terminal && m->foto) { salef("\x1b_Ga=d,d=I,i=%u,q=2\x1b\\", m->foto); m->foto = 0; npuestas_antes = -1; }
}
static void dibujar_imagen(Imagen *m, int f, int c, int w, int h, int f0, int f1) {  // se ve de la fila f0 a la f1
    int desde = SDL_max(f, f0), hasta = SDL_min(f + h, f1);
    if (hasta <= desde) return;
    if (!m || !m->puntos) {
        for (int r = desde; r < hasta; r++) for (int k = 0; k < w; k++) if (r == f || r == f + h - 1 || !k || k == w - 1) pon_t(r, c + k, TC, "·", rgb(t.palido), rgb(t.fondo), 0);
        return;
    }
    if (con_fotos && !modo_img) {
        if (!m->foto || m->fw != w || m->fh != h) mandar_foto(m, w, h);
        if (npuestas < N(puestas)) { puestas[npuestas].foto = m->foto; puestas[npuestas].f = desde; puestas[npuestas].c = c; puestas[npuestas].w = w; puestas[npuestas].h = hasta - desde;
            puestas[npuestas].desde = (desde - f) * m->fph / h | (SDL_max(1, (hasta - desde) * m->fph / h)) << 16; npuestas++; }
        return;
    }
    unsigned char *d = pedir(0, (size_t)w * h * 6);
    achicar(m, w, h * 2, d);
    for (int r = desde; r < hasta; r++)
        for (int k = 0; k < w; k++) {
            unsigned char *a = d + ((r - f) * 2 * w + k) * 3, *b = a + w * 3;
            Uint32 arriba_ = a[0] << 16 | a[1] << 8 | a[2], abajo = b[0] << 16 | b[1] << 8 | b[2];
            if (!modo_img) { pon_t(r, c + k, TC, "▀", arriba_, abajo, 0); continue; }
            Color q = {(a[0] + b[0]) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2, 255};
            int l = luz(q) * 9 / 255;
            char s[2] = {RAMPA[oscuro ? l : 9 - l], 0};
            pon_t(r, c + k, TC, s, cfg[UNCOLOR] ? rgb(t.tinta) : rgb(q), rgb(t.fondo), 0);
        }
    free(d);
}
static void poner_fotos(void) {
    if (!con_fotos || (npuestas == npuestas_antes && !memcmp(puestas, puestas_antes, npuestas * sizeof *puestas))) return;
    sale("\x1b_Ga=d,d=a,q=2\x1b\\", 16);
    for (int i = 0; i < npuestas; i++)
        salef("\x1b[%d;%dH\x1b_Ga=p,q=2,C=1,i=%u,c=%d,r=%d,x=0,y=%d,h=%d\x1b\\", puestas[i].f + 1, puestas[i].c + 1, puestas[i].foto, puestas[i].w, puestas[i].h, puestas[i].desde & 0xFFFF, puestas[i].desde >> 16);
    memcpy(puestas_antes, puestas, sizeof puestas);
    npuestas_antes = npuestas;
}

// ---- cada cuadro

static int alto_t(void) { return SDL_max(1, TF - 4); }
static void correr_t(int d) { V()->y = SDL_clamp(V()->y + d, 0, SDL_max(0, largo_t - alto_t() + 1)); sucio = true; }
static bool se_usa(const Pieza *q) {
    if (q->cosa < 0) return q->fn;
    if (q->cosa >= P()->nc) return false;
    const Cosa *c = &P()->cosas[q->cosa];
    return c->enlace || (c->que == 'f' && !P()->campos[c->k].apagado);
}
static const char *destino_de(int i) {
    if (i < 0 || i >= npiezas || piezas[i].cosa < 0 || piezas[i].cosa >= P()->nc) return 0;
    int e = P()->cosas[piezas[i].cosa].enlace;
    return e > 0 && e <= P()->ne ? P()->enlaces[e - 1] : 0;
}
static void a_pieza(int i) {
    if (i < 0 || i >= npiezas) return;
    Pieza q = piezas[i];
    foco_t = i;
    if (q.cosa >= P()->nc) return;
    if (q.cosa < 0) { if (q.fn) q.fn(q.arg); return; }
    const Cosa *c = &P()->cosas[q.cosa];
    if (c->que == 'f') a_campo(c->k); else if (c->enlace) a_enlace(q.cosa); else a_texto(q.cosa);
}
static void a_pieza_aparte(int i) { if (destino_de(i)) a_enlace_aparte(piezas[i].cosa); }
static void escrito_t(int f, int c, int w, const char *vacio, Uint32 bg, bool tapado) {  // lo que se está escribiendo, con su cursor
    char *s = strdup(ed.s);
    if (tapado) { char *d = pedir(0, strlen(s) * 3 + 1), *k = d; for (char *q = s; *q; q++) if ((*q & 0xC0) != 0x80) { memcpy(k, "•", 3); k += 3; } *k = 0; free(s); s = d; }
    int cur = tapado ? celdas_hasta(ed.s, ed.cur) : celdas_hasta(s, ed.cur), corre = SDL_max(0, cur - w + 1), n = 0;
    const char *q = s;
    char d[8];
    while (*q && n < corre) n += letra_t(&q, d, 0);
    llenar_t(f, c, w, bg);
    if (*s) pon_t(f, c, c + w, q, rgb(ed.todo ? t.fondo : t.tinta), ed.todo ? rgb(t.linea) : bg, 0); else pon_t(f, c, c + w, vacio, rgb(t.gris), bg, 0);
    cur_f = f; cur_c = c + cur - n;
    free(s);
}
static void dibujar_campo_t(const Pieza *q, int f, bool elegido) {
    Campo *k = &P()->campos[P()->cosas[q->cosa].k];
    Uint32 bg = rgb(elegido ? t.elegido : t.campo), tinta = rgb(k->apagado ? t.gris : t.tinta), lin = rgb(t.linea), fondo = rgb(t.fondo);
    bool foco = ed.en == CAMPO && ed.arg == P()->cosas[q->cosa].k;
    char s[600];
    if (k->tipo == 'c' || k->tipo == 'r') { pon_t(f, q->c, TC, k->tipo == 'c' ? k->marcado ? "[x]" : "[ ]" : k->marcado ? "(•)" : "( )", lin, elegido ? bg : fondo, FUERTE); return; }
    if (strchr("sb", k->tipo)) { snprintf(s, sizeof s, "[ %.500s ]", *k->valor ? k->valor : *k->rotulo ? k->rotulo : "Enviar"); cortado_t(f, q->c, q->w, s, elegido ? fondo : lin, elegido ? lin : bg, FUERTE); return; }
    for (int r = 0; r < q->h; r++) llenar_t(f + r, q->c, q->w, bg);
    if (k->tipo == 'a') {  // por renglones; escribiendo, muestra la parte del cursor
        const char *v = foco ? ed.s : k->valor;
        int fila_ = 0, col = 0, cur = -1, curc = 0;
        for (int vuelta = 0; vuelta < 2; vuelta++) {
            int salta = foco ? SDL_max(0, cur - q->h + 1) : 0;
            fila_ = col = 0;
            for (const char *z_ = v;;) {
                if (!vuelta && foco && z_ - v == ed.cur) cur = fila_, curc = col;
                if (!*z_) break;
                if (*z_ == '\n') { z_++; fila_++; col = 0; continue; }
                char d[8];
                int w = letra_t(&z_, d, 0);
                if (col + w > q->w - 1) fila_++, col = 0;
                if (vuelta && fila_ >= salta && fila_ < salta + q->h) pon_t(f + fila_ - salta, q->c + col, TC, d, tinta, bg, 0);
                col += w;
            }
            if (vuelta && foco) cur_f = f + cur - salta, cur_c = q->c + curc;
        }
        return;
    }
    if (foco) { escrito_t(f, q->c, q->w, k->rotulo, bg, k->tipo == 'p'); return; }
    const char *dice = k->tipo == 'f' ? "Archivos: todavía no" : k->tipo == 'o' ? k->nop ? k->op[k->opcion].rotulo : "" : k->valor;
    if (k->tipo == 'o' && k->nop && !*dice) dice = k->op[k->opcion].valor;
    if (k->tipo == 'p') { *s = 0; for (const char *z_ = dice; *z_ && strlen(s) < 590; z_++) if ((*z_ & 0xC0) != 0x80) strcat(s, "•"); dice = s; }
    cortado_t(f, q->c, q->w - (k->tipo == 'o' ? 2 : 0), *dice ? dice : k->rotulo, *dice ? tinta : rgb(t.gris), bg, RAYADO);
    if (k->tipo == 'o') pon_t(f, q->c + q->w - 1, TC, "▾", lin, bg, 0);
}
static int hallada_en(int cosa, int byte) {  // 1 si esa letra es de algo buscado, 2 si es la actual
    for (int i = 0; buscado.p == P() && i < nhalladas; i++) {
        Punto a = origenes[halladas[i].a], b = origenes[halladas[i].b - 1];
        if (a.cosa > cosa) break;
        if (!antes_de(cosa, byte, a.cosa, a.byte) && !antes_de(b.cosa, b.byte, cosa, byte)) return i == buscado.cual ? 2 : 1;
    }
    return 0;
}
static void dibujar_pieza(int i, int f) {
    Pieza *q = &piezas[i];
    Pestana *p = P();
    bool elegido = i == foco_t;
    Uint32 fondo = rgb(t.fondo), bg = elegido ? rgb(t.linea) : fondo;
    if (q->cosa < 0) { cortado_t(f, q->c, SDL_max(q->w, 1), q->s, elegido ? fondo : q->fg, bg, q->modo); return; }
    const Cosa *c = &p->cosas[q->cosa];
    if (c->que == 'r') { for (int k = 0; k < q->w; k++) pon_t(f, q->c + k, TC, c->k ? "━" : "─", rgb(c->k ? t.linea : t.palido), fondo, 0); return; }
    if (c->que == 'g') { pon_t(f, q->c, TC, "•", rgb(t.linea), fondo, 0); return; }
    if (c->que == 'f') { dibujar_campo_t(q, f, elegido); return; }
    if (c->que == 'i') { dibujar_imagen(c->k < 0 ? 0 : &p->img[c->k], f, q->c, q->w, q->h, 3, TF - 1); return; }
    Uint32 fg = elegido ? fondo : rgb(c->enlace ? t.enlace : c->letra == 2 ? t.linea : c->estilo & 1 ? t.gris : t.tinta);
    int modo = (c->estilo & 2 || c->letra == 2 ? FUERTE : 0) | (c->estilo & 4 ? INCLINADO : 0) | (c->enlace || c->estilo & 32 ? RAYADO : 0) | (c->estilo & 64 ? TACHADO : 0);
    if (c->letra == 1 && !elegido) bg = rgb(t.codigo);
    if (buscado.p != p || !nhalladas) { pon_t(f, q->c, TC, c->s, fg, bg, modo); return; }
    int col = q->c;
    for (const char *s = c->s; *s;) {
        char d[8];
        int h = hallada_en(q->cosa, s - c->s);
        letra_t(&s, d, 0);
        col = pon_t(f, col, TC, d, h ? rgb(t.fondo) : fg, h ? rgb(h == 2 ? t.rojo : t.linea) : bg, modo);
    }
}

static int opc_t;              // la opción elegida de la lista abierta
static void dibujar_lista_t(int f, int c, int w, int n, int cual, const char *(*dice)(int), Accion fn) {
    int ve = SDL_min(n, SDL_min(10, TF - 5)), ini = SDL_clamp(cual - ve / 2, 0, n - ve);
    if (f + ve > TF - 1) f = SDL_max(2, TF - 1 - ve);
    c = SDL_clamp(c, 0, SDL_max(0, TC - w));
    toque(0, 0, TC, TF, fn, -1, 0);
    for (int i = ini; i < ini + ve; i++, f++) {
        Uint32 bg = rgb(i == cual ? t.linea : t.elegido);
        llenar_t(f, c, w, bg);
        cortado_t(f, c + 1, w - 2, dice(i), rgb(i == cual ? t.fondo : t.tinta), bg, 0);
        toque(f, c, w, 1, fn, i, 0);
    }
    npuestas = 0;  // una foto taparía la lista
}
static const char *dice_opcion(int i) { Campo *k = &P()->campos[abierto]; return *k->op[i].rotulo ? k->op[i].rotulo : k->op[i].valor; }
static Sugerencia sug_t[8];
static const char *dice_sugerencia(int i) { static char s[LARGO + 300]; const Sugerencia *q = &sug_t[i]; snprintf(s, sizeof s, "%s %s%s%s", q->icono == LUPA ? "?" : q->icono == ESTRELLA ? "★" : q->icono == FLECHA ? "→" : "·", q->a, q->b ? "  " : "", q->b ? sin_esquema(q->b) : ""); return s; }
static void a_decir_no(int nada) { (void)nada; despreguntar(); }
static void a_sug_t(int i) { if (i >= 0) a_sugerencia(i); }

static void dibujar_t(void) {
    Uint32 barra = rgb(t.barra), fondo = rgb(t.fondo), blanco = rgb(luz(t.barra) < 140 ? BLANCO : (Color){0, 0, 0, 255}), rojo_ = rgb(t.rojo);
    Pestana *p = P();
    char s[LARGO + 400];
    if (TC < 20 || TF < 6) return;
    for (int i = 0; i < 2; i++) { Pestana *q = i ? 0 : p; if (q && !q->dormida && !empieza(q->v[q->iv].url, "tutu://") && q->firma != firma(q)) acomodar(q, true); }
    ntoques = 0; npuestas = 0; cur_f = -1;
    memset(pant, 0, (size_t)TC * TF * sizeof *pant);
    for (int f = 0; f < TF; f++) llenar_t(f, 0, TC, fondo);
    disponer();
    dibujado.p = p; dibujado.cuando = acomodado; dibujado.ntabs = ntabs; dibujado.act = act; dibujado.propia = propia_t(); dibujado.cosas = p->cosas; dibujado.nc = p->nc;
    int y = V()->y = SDL_clamp((int)V()->y, 0, SDL_max(0, largo_t - alto_t() + 1));

    for (int i = 0; i < npiezas; i++) {
        Pieza *q = &piezas[i];
        int f = q->f - y + 3;
        if (f + q->h <= 3 || f >= TF - 1) continue;
        dibujar_pieza(i, f);
        if (se_usa(q) || (q->cosa >= 0 && p->js && p->js->pid && p->cosas[q->cosa].elem)) toque(SDL_max(3, f), q->c, q->w, SDL_min(q->h, TF - 1 - f), a_pieza, i, destino_de(i));
    }
    if (!propia_t() && p->espera && faltan_hojas(p)) for (int f = 3; f < TF - 1; f++) llenar_t(f, 0, TC, fondo);
    if (es("tutu://inicio") && !ayuda_t && !p->error[0]) {
        int f = inicio_f - y + 3;
        if (f >= 3 && f < TF - 2) {
            if (ed.en == INICIO) escrito_t(f, inicio_c, inicio_w, cfg[FRASE] ? propio[FRASE] : "¿A quién buscas?", fondo, false);
            else pon_t(f, inicio_c, TC, cfg[FRASE] ? propio[FRASE] : "¿A quién buscas?", rgb(t.gris), fondo, 0);
            for (int k = 0; k < inicio_w; k++) pon_t(f + 1, inicio_c + k, TC, k == inicio_w - 3 ? "┰" : "─", rgb(t.linea), fondo, 0);
            toque(f, inicio_c, inicio_w, 2, a_escribir_t, 0, 0);
        }
    }
    if (largo_t > alto_t()) {  // cuánto falta
        int ve = alto_t(), a = SDL_max(1, ve * ve / largo_t), b = (ve - a) * y / SDL_max(1, largo_t - ve + 1);
        for (int k = 0; k < a; k++) pon_t(3 + b + k, TC - 1, TC, "▐", rgb(t.palido), fondo, 0);
    }

    // Las pestañas
    llenar_t(0, 0, TC, barra);
    int w = SDL_clamp((TC - 4) / ntabs, 8, 26), vis = SDL_max(1, SDL_min(ntabs, (TC - 4) / w)), ini = SDL_clamp(act - vis / 2, 0, ntabs - vis), ax = 0, c = 0;
    for (int i = ini; i < ini + vis; i++, c += w) {
        bool a = i == act;
        Uint32 bg = a ? fondo : barra, fg = a ? rgb(t.tinta) : blanco;
        llenar_t(0, c, w, bg);
        pon_t(0, c + 1, TC, tab[i]->pid ? "◌" : a ? "●" : " ", a ? rojo_ : fg, bg, 0);
        toque(0, c, w, 1, ver, i, 0);
        cortado_t(0, c + 3, w - (a ? 6 : 4), tab[i]->titulo, fg, bg, a ? FUERTE : 0);
        if (a) { ax = c; pon_t(0, c + w - 2, TC, "×", rgb(t.cruz), bg, 0); toque(0, c + w - 3, 3, 1, cerrar, i, 0); }
    }
    pon_t(0, c + 1, TC, "+", blanco, barra, FUERTE);
    toque(0, c, 3, 1, nueva_vacia, 0, 0);

    // La dirección, y la línea roja: la pestaña activa gotea sobre ella
    pon_t(1, 1, TC, "‹", rgb(p->iv > 0 ? t.linea : t.palido), fondo, FUERTE); toque(1, 0, 3, 1, moverse, -1, 0);
    pon_t(1, 4, TC, "›", rgb(p->iv + 1 < p->nv ? t.linea : t.palido), fondo, FUERTE); toque(1, 3, 3, 1, moverse, 1, 0);
    pon_t(1, 7, TC, p->pid ? "×" : "↻", rgb(t.linea), fondo, FUERTE); toque(1, 6, 3, 1, recargar, 0, 0);
    if (ed.en == DIRECCION) escrito_t(1, 10, TC - 12, "Dirección o búsqueda", fondo, false);
    else { cortado_t(1, 10, TC - 14, p->pid ? p->pide : es("tutu://inicio") || es("tutu://blanco") ? "Dirección o búsqueda" : sin_esquema(V()->url), rgb(p->pid || empieza(V()->url, "tutu://") ? t.gris : t.tinta), fondo, 0); toque(1, 10, TC - 14, 1, a_direccion, 0, 0); }
    if (empieza(V()->url, "http") && ed.en != DIRECCION) { pon_t(1, TC - 2, TC, buscar_lugar(&marcadores, V()->url) >= 0 ? "★" : "☆", rgb(t.linea), fondo, 0); toque(1, TC - 3, 3, 1, marcar, 0, 0); }
    int corre = p->pid ? (int)(SDL_GetTicks() / 40 % TC) : -9;
    for (int k = 0; k < TC; k++) pon_t(2, k, TC, k == ax + 2 || k == ax + 6 ? "┳" : k == ax + 4 ? "┯" : abs(k - corre) < 4 ? "═" : "━", rojo_, fondo, 0);

    // El último renglón: lo que se pregunta, se busca, se avisa o se puede hacer
    Uint32 pie = rgb(t.elegido);
    llenar_t(TF - 1, 0, TC, pie);
    if (pregunta.f) {
        snprintf(s, sizeof s, " %s  ", pregunta.s);
        int k = SDL_min(pon_t(TF - 1, 0, TC - 24, s, rgb(t.tinta), pie, FUERTE), TC - 24);
        snprintf(s, sizeof s, " s: %s ", pregunta.si);
        int k2 = pon_t(TF - 1, k, TC, s, fondo, rgb(t.linea), FUERTE);
        toque(TF - 1, k, k2 - k, 1, a_responder, 0, 0);
        pon_t(TF - 1, k2 + 1, TC, " n: No ", rgb(t.tinta), pie, 0);
        toque(TF - 1, k2 + 1, 7, 1, a_decir_no, 0, 0);
    } else if (ed.en == BUSCAR || (buscado.p == p && *buscado.s && !aviso[0])) {
        int k = pon_t(TF - 1, 1, TC, "Buscar: ", rgb(t.gris), pie, 0);
        if (ed.en == BUSCAR) escrito_t(TF - 1, k, TC - k - 16, "", pie, false); else cortado_t(TF - 1, k, TC - k - 16, buscado.s, rgb(t.tinta), pie, 0);
        if (*buscado.s) { if (buscado.n) snprintf(s, sizeof s, "%d de %d", buscado.cual + 1, buscado.n); else copiar(s, sizeof s, "no está"); pon_t(TF - 1, TC - 14, TC, s, rgb(buscado.n ? t.linea : t.rojo), pie, 0); }
    } else {
        const char *u = foco_t >= 0 ? destino_de(foco_t) : 0;
        char *dice = 0;
        if (quiso[0]) { snprintf(s, sizeof s, "No está %s. ¿Quisiste decir %s? Enter lo abre", no_esta, quiso); dice = s; }
        else if (aviso[0]) dice = aviso;
        cortado_t(TF - 1, 1, TC - 9, dice ? dice : u ? u : ed.en == INICIO ? "Enter busca · Tab elige · Esc y ? muestra las teclas" : ed.en ? "Enter acepta · Esc sale" : "a dirección · / buscar · Tab enlaces · t pestaña · ? teclas · q salir", rgb(dice ? t.tinta : t.gris), pie, dice ? FUERTE : 0);
        if (largo_t > alto_t()) { snprintf(s, sizeof s, "%3d %%", SDL_min(100, (y + alto_t()) * 100 / largo_t)); pon_t(TF - 1, TC - 7, TC, s, rgb(t.gris), pie, 0); }
    }
    if (abierto >= 0 && abierto < p->ncampos) {
        for (int i = 0; i < npiezas; i++) if (piezas[i].cosa >= 0 && p->cosas[piezas[i].cosa].que == 'f' && p->cosas[piezas[i].cosa].k == abierto) {
            int ancho_ = piezas[i].w;
            for (int k = 0; k < p->campos[abierto].nop; k++) ancho_ = SDL_max(ancho_, SDL_min(50, celdas_de(dice_opcion(k)) + 2));
            opc_t = SDL_clamp(opc_t, 0, SDL_max(0, p->campos[abierto].nop - 1));
            if (p->campos[abierto].nop) dibujar_lista_t(piezas[i].f - y + 4, piezas[i].c, ancho_, p->campos[abierto].nop, opc_t, dice_opcion, a_opcion_de);
        }
    } else if (ed.en == DIRECCION) {
        int n = sugerencias(sug_t);
        if (n) { fila = SDL_clamp(fila, 0, n - 1); dibujar_lista_t(2, 9, TC - 11, n, fila, dice_sugerencia, a_sug_t); }
    }

    static char nombre[300];
    snprintf(s, 300, "%s · TutuFind", p->titulo);
    if (strcmp(nombre, s)) {
        copiar(nombre, sizeof nombre, s);
        sale("\x1b]2;", 4);
        for (const char *q = s; *q;) { char d[8]; letra_t(&q, d, 0); sale(d, strlen(d)); }
        sale("\x1b\\", 2);
    }
    mandar_pantalla();
    poner_fotos();
    if (cur_f >= 0) salef("\x1b[%d;%dH\x1b[?25h", cur_f + 1, SDL_clamp(cur_c, 0, TC - 1) + 1);
    sale("\x1b[?2026l", 8);
    vaciar_salida();
}

// ---- teclado y mouse

static void medir_t(void) {
    struct winsize q = {0};
    ioctl(1, TIOCGWINSZ, &q);
    TC = SDL_clamp(q.ws_col ? q.ws_col : 80, 1, 500); TF = SDL_clamp(q.ws_row ? q.ws_row : 24, 1, 300);
    if (q.ws_xpixel && q.ws_ypixel) { cel_w = SDL_max(4, q.ws_xpixel / TC); cel_h = SDL_max(8, q.ws_ypixel / TF); }
    size_t n = (size_t)TC * TF * sizeof *pant;
    pant = pedir(pant, n); pant_antes = pedir(pant_antes, n);
    memset(pant_antes, 255, n);
    VW = W = (TC - 1) * 8; VH = H = alto_t() * 16;
    caja = (Caja){0, 0, VW, VH};
    sale("\x1b[2J", 4);
    npuestas_antes = -1;
    sucio = true;
}
static void mover_foco(int d) {
    int y = V()->y, i = foco_t;
    bool visible = i >= 0 && piezas[i].f >= y && piezas[i].f < y + alto_t();
    if (!visible) { for (i = 0; i < npiezas && piezas[i].f < (d > 0 ? y : y + alto_t()); i++); if (d > 0) i--; }
    int e = visible && piezas[i].cosa >= 0 && piezas[i].cosa < P()->nc ? P()->cosas[piezas[i].cosa].enlace : 0;
    for (i += d; i >= 0 && i < npiezas; i += d)
        if (se_usa(&piezas[i]) && !(e && piezas[i].cosa >= 0 && P()->cosas[piezas[i].cosa].enlace == e)) break;  // un enlace partido en renglones es uno
    if (i < 0 || i >= npiezas) return;
    foco_t = i;
    if (piezas[i].f < y || piezas[i].f + piezas[i].h > y + alto_t() - 1) V()->y = SDL_max(0, piezas[i].f - alto_t() / 3);
    if (ed.en == CAMPO || ed.en == INICIO) soltar_ed();
    if (piezas[i].cosa >= 0 && P()->cosas[piezas[i].cosa].que == 'f' && escribible(&P()->campos[P()->cosas[piezas[i].cosa].k])) enfocar(P()->cosas[piezas[i].cosa].k);
    sucio = true;
}
static void ir_a_hallada(void) {
    if (buscado.p != P() || buscado.cual >= nhalladas) return;
    int cosa = origenes[halladas[buscado.cual].a].cosa;
    for (int i = 0; i < npiezas; i++) if (piezas[i].cosa == cosa) {
        if (piezas[i].f < V()->y || piezas[i].f > V()->y + alto_t() - 2) V()->y = SDL_max(0, piezas[i].f - alto_t() / 3);
        return;
    }
}
static void copiar_t(const char *s) {  // le pide a la terminal que lo ponga en el portapapeles
    static const char L[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t n = strlen(s);
    sale("\x1b]52;c;", 7);
    for (size_t i = 0; i < n; i += 3) {
        Uint32 v = (Uint8)s[i] << 16 | (i + 1 < n ? (Uint8)s[i + 1] : 0) << 8 | (i + 2 < n ? (Uint8)s[i + 2] : 0);
        char b[4] = {L[v >> 18], L[v >> 12 & 63], i + 1 < n ? L[v >> 6 & 63] : '=', i + 2 < n ? L[v & 63] : '='};
        sale(b, 4);
    }
    sale("\x1b\\", 2);
}
static void a_abrir_ventana(int nada) {
    (void)nada;
    const char *u = V()->url;
    if (empieza(u, "file://")) u += 7;
    if (!getenv("DISPLAY") && !getenv("WAYLAND_DISPLAY")) { copiar(aviso, sizeof aviso, "Acá no hay un escritorio donde abrir la ventana."); return; }
    pid_t a = fork();
    if (!a) {  // dos veces, para que siga aunque se cierre la terminal
        if (fork()) _exit(0);
        setsid();
        int nada_ = open("/dev/null", O_RDWR);
        dup2(nada_, 0); dup2(nada_, 1); dup2(nada_, 2);
        close_range(3, ~0u, 0);
        signal(SIGPIPE, SIG_DFL);
        execl(yo, "tutufind-ventana", u, (char *)0);
        _exit(127);
    }
    if (a > 0) waitpid(a, 0, 0);
    copiar(aviso, sizeof aviso, "La abrí en la ventana.");
}
static void a_titulo_t(void) {  // el título más grande
    int cual = -1, tam = 0;
    for (int i = 0; i < npiezas; i++) {
        const Cosa *c = piezas[i].cosa < 0 ? 0 : &P()->cosas[piezas[i].cosa];
        if (c && c->que == 't' && c->letra == 2 && c->tam > tam) tam = c->tam, cual = i;
    }
    if (cual >= 0) V()->y = piezas[cual].f;
}
static void otra_pestana(const char *lugar) { ayuda_t = false; foco_t = -1; if (empieza(V()->url, "tutu://")) abrir(P(), lugar, IR, false); else nueva(lugar, true); }
static void escape_t(void) {
    if (ayuda_t) ayuda_t = false;
    else if (ed.en == BUSCAR || (!ed.en && buscado.p == P() && *buscado.s)) { dejar_de_buscar(); buscado.s[0] = 0; soltar_ed(); }
    else tecla((SDL_Keysym){.sym = SDLK_ESCAPE});
    foco_t = -1;
}
static void tecla_t(int k, const char *s, bool ctrl, bool alt, bool may) {  // `k`: de SDL, o 0 si es la letra `s`
    sucio = true;
    al_dia();
    if (ctrl && *s) {
        switch (*s) {
        case 'q': case 'c': fuera = true; return;
        case 'l': ayuda_t = false; ed.en = NADA; a_direccion(0); return;
        case 't': ayuda_t = false; nueva_vacia(0); return;
        case 'w': cerrar(act); return;
        case 'f': if (!ayuda_t) a_buscar_aca(0); return;
        case 'd': marcar(0); return;
        case 'r': recargar(0); return;
        case 'a': if (ed.en) ed.todo = *ed.s; return;
        case 'u': if (ed.en) { ed.todo = true; borrar(-1); } return;
        case 'n': case 'p': tecla_t(*s == 'n' ? SDLK_DOWN : SDLK_UP, "", false, false, false); return;
        }
        return;
    }
    if (k == SDLK_ESCAPE) { escape_t(); return; }
    if (abierto >= 0 && abierto < P()->ncampos) {
        if (k == SDLK_UP) opc_t--; else if (k == SDLK_DOWN) opc_t++; else if (k == SDLK_RETURN) a_opcion_de(opc_t); else abierto = -1;
        opc_t = SDL_max(0, opc_t);
        return;
    }
    if (pregunta.f && ed.en != CAMPO) {  // Enter no alcanza: hay que decir que sí
        if (*s == 's' || *s == 'S') a_responder(0); else if (*s == 'n' || *s == 'N') despreguntar();
        if (*s && !k) return;
    }
    if (alt && (k == SDLK_LEFT || k == SDLK_RIGHT)) { foco_t = -1; moverse(k == SDLK_LEFT ? -1 : 1); return; }
    if (k == SDLK_TAB) { mover_foco(may ? -1 : 1); return; }
    if (ed.en) {
        if (*s && !k && !alt) insertar(s);
        else if (k == SDLK_RETURN && ed.en == BUSCAR) soltar_ed();
        else if (k == SDLK_UP || k == SDLK_DOWN) { if (ed.en == DIRECCION) editar(k, false); else correr_t(k == SDLK_UP ? -1 : 1); }
        else if (k == SDLK_PAGEUP || k == SDLK_PAGEDOWN) correr_t((alto_t() - 2) * (k == SDLK_PAGEUP ? -1 : 1));
        else if (k) editar(k, false);
        if (buscado.p == P()) { al_dia(); ir_a_hallada(); }
        return;
    }
    switch (k) {
    case SDLK_UP: correr_t(-1); return;
    case SDLK_DOWN: correr_t(1); return;
    case SDLK_PAGEUP: correr_t(-alto_t() + 2); return;
    case SDLK_PAGEDOWN: correr_t(alto_t() - 2); return;
    case SDLK_HOME: correr_t(-(1 << 24)); return;
    case SDLK_END: correr_t(1 << 24); return;
    case SDLK_LEFT: case SDLK_BACKSPACE: foco_t = -1; moverse(-1); return;
    case SDLK_RIGHT: foco_t = -1; moverse(1); return;
    case SDLK_RETURN: if (quiso[0]) a_quiso(0); else if (foco_t >= 0) a_pieza(foco_t); return;
    }
    if (strlen(s) != 1) return;
    if (*s != 'n' && *s != 'N') aviso[0] = 0;
    if (*s >= '1' && *s <= '9') { ayuda_t = false; foco_t = -1; a_ir_pestana(*s - '1'); return; }
    switch (*s) {
    case '?': ayuda_t = !ayuda_t; foco_t = -1; V()->y = 0; break;
    case 'q': if (ayuda_t) ayuda_t = false; else fuera = true; break;
    case 'j': correr_t(1); break;
    case 'k': correr_t(-1); break;
    case ' ': correr_t(alto_t() - 2); break;
    case 'b': correr_t(-alto_t() + 2); break;
    case 'g': correr_t(-(1 << 24)); break;
    case 'G': correr_t(1 << 24); break;
    case 'c': a_titulo_t(); break;
    case 'a': ayuda_t = false; a_direccion(0); break;
    case 't': ayuda_t = false; nueva_vacia(0); break;
    case 'w': cerrar(act); break;
    case 'u': a_reabrir(0); break;
    case '[': foco_t = -1; ver((act + ntabs - 1) % ntabs); break;
    case ']': foco_t = -1; ver((act + 1) % ntabs); break;
    case '/': if (!ayuda_t) a_buscar_aca(0); break;
    case 'n': case 'N': a_otra(*s == 'n' ? 1 : -1); ir_a_hallada(); break;
    case 'o': a_pieza_aparte(foco_t); break;
    case 'r': foco_t = -1; recargar(0); break;
    case 'd': marcar(0); break;
    case 'H': otra_pestana("tutu://historial"); break;
    case 'M': otra_pestana("tutu://marcadores"); break;
    case 'D': otra_pestana("tutu://descargas"); break;
    case 'e':
        con_estilo_t = !con_estilo_t; cfg[ESTILO] = !con_estilo_t; foco_t = -1; V()->y = 0;
        copiar(aviso, sizeof aviso, con_estilo_t ? "Con el estilo del sitio." : "Con el estilo de TutuFind.");
        break;
    case 'i': modo_img = (modo_img + 1) % 3; foco_t = -1; copiar(aviso, sizeof aviso, (char *[]){"Imágenes: fotos.", "Imágenes: en caracteres.", "Imágenes: ninguna."}[modo_img]); break;
    case 'y': copiar_t(V()->url); copiar(aviso, sizeof aviso, "Copié la dirección."); break;
    case 'v': a_abrir_ventana(0); break;
    }
}
static void raton_t(int b, int c, int f, bool baja) {
    if (b & 64) { if (baja) correr_t(b & 1 ? 3 : -3); return; }
    if (!baja || b & 32 || (b & 3) > 1) return;
    al_dia();
    for (int i = ntoques - 1; i >= 0; i--)
        if (f >= toques[i].f && f < toques[i].f + toques[i].h && c >= toques[i].c && c < toques[i].c + toques[i].w) {
            sucio = true;
            __typeof__(toques[0]) q = toques[i];
            if ((b & 3) == 1) { if (q.url) a_pieza_aparte(q.arg); else if (q.fn == ver) cerrar(q.arg); return; }
            if (q.fn == ver || q.fn == moverse || q.fn == recargar) foco_t = -1, ayuda_t = false;
            q.fn(q.arg);
            if (abierto >= 0 && abierto < P()->ncampos && q.fn == a_pieza) opc_t = P()->campos[abierto].opcion;
            return;
        }
    if (ed.en) soltar_ed();
    foco_t = -1; sucio = true;
}
// Lo que manda la terminal: letras, teclas como `ESC [ 5 ~`, el mouse como `ESC [ < b ; c ; f M` y lo pegado entre marcas.
static size_t nentrada;        // lo que quedó sin entender: puede ser el comienzo de una tecla
static void entrada_t(void) {
    static char b[65536];
    size_t n = nentrada;
    static Uint32 desde;
    static bool pega;
    ssize_t k = read(0, b + n, sizeof b - 1 - n);
    if (k > 0) { n += k; desde = SDL_GetTicks(); }
    else if (k < 0 && errno != EAGAIN && errno != EINTR) { fuera = true; return; }
    b[n] = 0;
    size_t i = 0;
    while (i < n && !fuera) {
        char *s = b + i;
        size_t queda = n - i;
        if (pega) {
            char *fin = strstr(s, "\x1b[201~");
            size_t largo = fin ? (size_t)(fin - s) : queda > 8 ? queda - 8 : 0;
            while (!fin && largo && (s[largo] & 0xC0) == 0x80) largo--;
            if (!largo && !fin) break;
            char *d = strndup(s, largo);
            for (char *q = d; *q; q++) if (*q == '\r') *q = '\n';
            insertar(d);
            free(d);
            i += largo;
            if (fin) { i += 6; pega = false; }
            continue;
        }
        if (*s == 27) {
            if (queda == 1) { if (SDL_GetTicks() - desde < 40) break; tecla_t(SDLK_ESCAPE, "", false, false, false); i++; continue; }
            if (s[1] != '[' && s[1] != 'O') {
                if (s[1] == 27) { tecla_t(SDLK_ESCAPE, "", false, false, false); i++; continue; }
                char u[2] = {s[1], 0};
                tecla_t(0, u, false, true, false); i += 2; continue;
            }
            size_t j = 2;
            while (j < queda && (unsigned char)s[j] >= 0x20 && (unsigned char)s[j] < 0x40) j++;
            if (j == queda) { if (queda < 64 && SDL_GetTicks() - desde < 40) break; i = n; continue; }
            int a = 0, m = 0, z_ = 0;
            char fin = s[j];
            if (s[2] == '<') { if (sscanf(s + 3, "%d;%d;%d", &a, &m, &z_) == 3 && (fin == 'M' || fin == 'm')) raton_t(a, m - 1, z_ - 1, fin == 'M'); i += j + 1; continue; }
            sscanf(s + 2, "%d;%d", &a, &m);
            m = SDL_max(0, m - 1);
            int q = fin == 'A' ? SDLK_UP : fin == 'B' ? SDLK_DOWN : fin == 'C' ? SDLK_RIGHT : fin == 'D' ? SDLK_LEFT : fin == 'H' ? SDLK_HOME : fin == 'F' ? SDLK_END : fin == 'Z' ? SDLK_TAB :
                fin != '~' ? 0 : a == 1 || a == 7 ? SDLK_HOME : a == 4 || a == 8 ? SDLK_END : a == 3 ? SDLK_DELETE : a == 5 ? SDLK_PAGEUP : a == 6 ? SDLK_PAGEDOWN : 0;
            if (fin == '~' && a == 200) pega = true;
            else if (q) tecla_t(q, "", false, m & 2, fin == 'Z' || m & 1);
            i += j + 1;
            continue;
        }
        if ((unsigned char)*s < 32 || *s == 127) {
            if (*s == '\r' || *s == '\n') tecla_t(SDLK_RETURN, "", false, false, false);
            else if (*s == '\t') tecla_t(SDLK_TAB, "", false, false, false);
            else if (*s == 127 || *s == 8) tecla_t(SDLK_BACKSPACE, "", false, false, false);
            else { char u[2] = {*s + 96, 0}; tecla_t(0, u, true, false, false); }
            i++;
            continue;
        }
        size_t largo = (unsigned char)*s < 0x80 ? 1 : (unsigned char)*s >= 0xF0 ? 4 : (unsigned char)*s >= 0xE0 ? 3 : 2;
        if (largo > queda) break;
        char u[8] = "";
        memcpy(u, s, largo);
        tecla_t(0, u, false, false, false);
        i += largo;
    }
    memmove(b, b + i, n - i);
    nentrada = n - i;
}

static void soltar_terminal(void) {
    static const char FIN[] = "\x1b_Ga=d,d=A,q=2\x1b\\\x1b[?2004l\x1b[?1006l\x1b[?1000l\x1b[0m\x1b[?25h\x1b[?1049l\x1b[23;0t";
    if (!cruda) return;
    cruda = false;
    const char *s = con_fotos ? FIN : FIN + 16;
    if (write(1, s, strlen(s)) < 0) {}
    tcsetattr(0, TCSAFLUSH, &como_estaba);
}
static void senal_t(int s) { if (s == SIGWINCH) cambio_tamano = 1; else basta = 1; }
static void ajustes_t(void) { cfg[ESTILO] = !con_estilo_t; }

static int terminal(const char *url) {
    if (!isatty(0) || !isatty(1)) { fprintf(stderr, "tutufind: esto va en una terminal; para sacar solo el texto, usá: tutufind DIRECCIÓN\n"); return 1; }
    if (!setlocale(LC_CTYPE, "") || wcwidth(0x4E00) != 2) setlocale(LC_CTYPE, "C.UTF-8");
    const char *color_ = getenv("COLORTERM"), *term = getenv("TERM"), *img_ = getenv("TUTUFIND_FOTOS");
    colores = color_ && (strstr(color_, "truecolor") || strstr(color_, "24bit"));
    con_fotos = img_ ? !strcmp(img_, "sí") : !getenv("TMUX") && term && (strstr(term, "kitty") || strstr(term, "ghostty"));
    if (isatty(2)) { int nada = open("/dev/null", O_WRONLY); if (nada >= 0) { dup2(nada, 2); close(nada); } }  // un error suelto rompería el dibujo
    if (TTF_Init()) return 1;
    leer_config(); ajustes_t();
    if (cfg[IMAGENES]) modo_img = cfg[IMAGENES];
    leer_lista(&historial); leer_lista(&marcadores); leer_sitios(); wk_vaciar();
    tcgetattr(0, &como_estaba);
    struct termios c = como_estaba;
    cfmakeraw(&c);
    c.c_cc[VMIN] = 0; c.c_cc[VTIME] = 0;
    tcsetattr(0, TCSAFLUSH, &c);
    cruda = true;
    atexit(soltar_terminal);
    struct sigaction q = {.sa_handler = senal_t};
    sigaction(SIGWINCH, &q, 0); sigaction(SIGTERM, &q, 0); sigaction(SIGHUP, &q, 0); sigaction(SIGINT, &q, 0);
    static const char INICIO_[] = "\x1b[22;0t\x1b[?1049h\x1b[?1000h\x1b[?1006h\x1b[?2004h";
    sale(INICIO_, sizeof INICIO_ - 1);
    medir_t();
    char ruta[PATH_MAX];
    nueva(url && *url ? !access(url, R_OK) && realpath(url, ruta) ? ruta : url : 0, true);
    Uint32 mirado = 0;
    Visita *antes = 0;
    while (!fuera && !basta) {
        bool bajando = false;
        if (cambio_tamano) { cambio_tamano = 0; medir_t(); }
        for (int i = 0; i < ntabs; i++) {
            Pestana *p = tab[i];
            if (p->pid) { bajando = sucio = true; recibir(p); }
            atender_guion(p);
            if (p->reacomodar && SDL_GetTicks() >= p->reacomodar) { acomodar(p, true); sucio = true; }
            if (p->espera && (!faltan_hojas(p) || SDL_GetTicks() >= p->espera)) { p->espera = 0; if (i == act) sucio = true; }
            if (p->espera || p->reacomodar || (i == act && p->js && p->js->pid)) bajando = true;
        }
        if (trabajar()) bajando = true;
        if (atender_bajadas()) bajando = true;
        dormir();
        if (V() != antes) { antes = V(); foco_t = -1; if (empieza(V()->url, "http") && wk_sitio(V()->url)) copiar(aviso, sizeof aviso, "Este sitio necesita WebKit: con v se abre en la ventana."); }
        if (ed.en == INICIO && !es("tutu://inicio")) soltar_ed();
        if (SDL_GetTicks() - mirado > 500) {
            struct stat s;
            mirado = SDL_GetTicks();
            if (!stat(config, &s) && (s.st_mtim.tv_sec != leido.tv_sec || s.st_mtim.tv_nsec != leido.tv_nsec)) { leer_config(); ajustes_t(); }
            else if (tema_cambio()) elegir_tema();
        }
        if (sucio) { sucio = false; dibujar_t(); }
        struct pollfd f = {0, POLLIN, 0};
        int k = poll(&f, 1, sucio ? 1 : bajando ? 30 : nentrada ? 45 : 500);
        if (k > 0 && f.revents & (POLLHUP | POLLERR) && !(f.revents & POLLIN)) break;
        if (k > 0 || nentrada) entrada_t();
    }
    cerrar_bajadas();
    for (int i = 0; i < ntabs; i++) { frenar(tab[i]); soltar_pagina(tab[i]); }
    soltar_terminal();
    return 0;
}
