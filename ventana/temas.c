// ---------------------------------------------------------------- temas

// Un tema son cuatro colores; los demás salen de ellos. Tinta y Noche son los del diseño original, elegidos a mano.
typedef struct { Color fondo, tinta, gris, acento; } Tema;
static const Tema TEMAS[] = {
    {C(0xFFFFFF), C(0x141416), C(0x6B7080), C(0x2453C4)}, {C(0x0A1230), C(0xE8EBF4), C(0x8A93B8), C(0x5B82E8)},
    {C(0xF6EFDF), C(0x3A2A1C), C(0x83705A), C(0x8C4A1E)}, {C(0x050805), C(0x7CF29A), C(0x4C9A62), C(0x33D060)},
    {C(0x0C0702), C(0xFFC266), C(0xB07E38), C(0xFFA21F)}, {C(0xFFFFFF), C(0x000000), C(0x3A3A3A), C(0x0000C8)}};
static char tema_ruta[PATH_MAX];   // del tema propio en uso, para notar si cambia
static struct timespec tema_leido;

static Color mezcla(Color a, Color b, float f) {
    return (Color){a.r + (b.r - a.r) * f, a.g + (b.g - a.g) * f, a.b + (b.b - a.b) * f, 255};
}
static int luz(Color c) { return (c.r * 299 + c.g * 587 + c.b * 114) / 1000; }
static Paleta derivar(Tema q, bool fuerte) {  // `fuerte`: bordes y grises más marcados
    Color negro = {0, 0, 0, 255}, barra = q.acento;
    while (luz(barra) > 95) barra = mezcla(barra, negro, .08f);  // sobre la barra se escribe en blanco
    float m = fuerte ? 2.5f : 1;
    return (Paleta){.fondo = q.fondo, .barra = barra, .tinta = q.tinta, .gris = q.gris, .palido = mezcla(q.fondo, q.acento, .3f * SDL_min(m, 2)),
        .apagado = mezcla(q.fondo, q.acento, .5f), .linea = q.acento, .borde = fuerte ? q.tinta : mezcla(q.gris, q.fondo, .25f), .enlace = q.acento,
        .rojo = luz(q.fondo) < 128 ? C(0xE8385C) : C(0xC0143C), .cruz = q.gris, .campo = mezcla(q.fondo, q.tinta, .045f), .regla = mezcla(q.fondo, q.tinta, .12f * m),
        .elegido = mezcla(q.fondo, q.acento, .13f), .sobre = mezcla(barra, BLANCO, .1f), .codigo = mezcla(q.fondo, q.tinta, .05f),
        .pildora = mezcla(q.fondo, q.acento, .15f), .cuerpo = mezcla(q.tinta, q.fondo, fuerte ? 0 : .18f), .punto = 4};
}

// «nombre» es temas/nombre.tema, al lado de tutufind.conf. También vale una ruta entera.
static bool ruta_tema(char *d, size_t n, const char *v) {
    if (*v == '/') { snprintf(d, n, "%s", v); return true; }
    if (!*v || strchr(v, '/') || *v == '.') return false;
    return snprintf(d, n, "%.*stemas/%s.tema", (int)(strrchr(config, '/') + 1 - config), config, v) < (int)n;
}
static bool leer_tema(const char *v, Tema *q) {
    static const char *CLAVES[] = {"fondo", "tinta", "gris", "acento"};
    char r[PATH_MAX];
    int hay = 0;
    char *b = ruta_tema(r, sizeof r, v) ? leer_archivo(r, 0, 1 << 16) : 0, *resto = b, *linea;
    while (b && (linea = strsep(&resto, "\n"))) {
        char *valor = strchr(linea, '=');
        if (*recortar(linea) == '#' || !valor) continue;
        *valor++ = 0;
        valor = recortar(valor); linea = recortar(linea);
        for (int i = 0; i < 4; i++)
            if (!strcmp(linea, CLAVES[i]) && *valor == '#' && strspn(valor + 1, "0123456789abcdefABCDEF") == 6) {
                (&q->fondo)[i] = C((unsigned)strtoul(valor + 1, 0, 16));
                hay |= 1 << i;
            }
    }
    free(b);
    return hay == 15;
}
static bool vale_tema(const char *v) { Tema q; return leer_tema(v, &q); }

static Paleta paleta_de(int cual) {  // de los que vienen con TutuFind
    return cual == 0 ? TINTA : cual == 1 ? NOCHE : derivar(TEMAS[cual], cual == 5);
}
static bool es_de_dia(void) {
    time_t ya = time(0);
    struct tm h;
    return localtime_r(&ya, &h) && h.tm_hour >= hora_dia && h.tm_hour < hora_noche;
}
static void elegir_tema(void) {
    const char *nombre = cfg[MODO] == 6 ? es_de_dia() ? tema_dia : tema_noche : cfg[MODO] == 7 ? propio[MODO] : AJ[MODO].op[cfg[MODO]];
    struct stat s;
    Tema q;
    int i = 0;
    tema_ruta[0] = 0;
    while (i < N(TEMAS) && !igual(nombre, AJ[MODO].op[i])) i++;
    if (i < N(TEMAS)) t = paleta_de(i);
    else if (leer_tema(nombre, &q)) {
        t = derivar(q, false);
        ruta_tema(tema_ruta, sizeof tema_ruta, nombre);
        if (!stat(tema_ruta, &s)) tema_leido = s.st_mtim;
    } else {
        t = es_de_dia() || cfg[MODO] != 6 ? TINTA : NOCHE;
        snprintf(aviso, sizeof aviso, "No pude leer el tema «%.80s»: van fondo, tinta, gris y acento, como #C0143C.", nombre);
    }
    oscuro = luz(t.fondo) < 128;
    if (cfg[ROJO] == 3) t.rojo = C((unsigned)strtoul(propio[ROJO] + 1, 0, 16));
    sucio = true;
}
static bool tema_cambio(void) {  // el archivo del tema, o la hora
    static int antes = -1;
    int dia = es_de_dia();
    struct stat s;
    bool cambio = antes >= 0 && antes != dia && cfg[MODO] == 6;
    antes = dia;
    return cambio || (*tema_ruta && !stat(tema_ruta, &s) && (s.st_mtim.tv_sec != tema_leido.tv_sec || s.st_mtim.tv_nsec != tema_leido.tv_nsec));
}
