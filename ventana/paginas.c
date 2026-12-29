static struct { Pestana *p; char s[400]; int n, cual; bool contando; } buscado;  // ver buscar.c
static struct { Pestana *p; int c0, b0, c1, b1; bool arrastra; } sel;  // el texto elegido: desde y hasta qué letra de qué cosa
static void buscar_de_nuevo(void);

// Le pide al núcleo la disposición de la visita actual. Con `todo`, es la misma página que antes.
static void acomodar_ahi(Pestana *p, bool todo) {
    Visita *v = &p->v[p->iv];
    Campo *antes = p->campos;
    acomodado++;
    char *crudo = p->crudo;    // ahí están los nombres de `antes`
    int nantes = p->ncampos;
    p->campos = 0; p->crudo = 0; p->ncampos = 0;
    soltar_cosas(p);
    p->codigo = p->estado = 0;
    p->reacomodar = 0;
    p->error[0] = 0;
    p->alto = 0;
    if (!todo || !p->titulo[0]) copiar(p->titulo, sizeof p->titulo, !strcmp(v->url, "tutu://inicio") || !strcmp(v->url, "tutu://blanco") ? "Nueva pestaña" :
        !strcmp(v->url, "tutu://ajustes") ? "Ajustes" : !strcmp(v->url, "tutu://historial") ? "Historial" :
        !strcmp(v->url, "tutu://marcadores") ? "Marcadores" : !strcmp(v->url, "tutu://descargas") ? "Descargas" : sin_esquema(v->url));
    if (v->wk) { p->firma = firma(p); return; }
    char w[64], *b = 0, *linea;
    unsigned char tam[1024], despues[1024];
    int hojas = 0, antes_hojas[HOJAS];
    memcpy(antes_hojas, p->orden_hojas, sizeof antes_hojas);
    if (!empieza(v->url, "tutu://")) {
        // El ancho del texto, la ventana, y si se usa el estilo de la página y es de noche.
        snprintf(w, sizeof w, "%d %d %d %d", (int)columna(), W, SDL_max(1, H - 104), (!cfg[ESTILO] && !p->lectura) + oscuro * 2);
        medidas(p, tam);
        size_t nc = 4 * GLIFOS * 2 + sizeof tam + 4 * HOJAS;
        char *cabeza = pedir(0, nc), *hecha = 0;
        memcpy(cabeza, anchos(), 4 * GLIFOS * 2);
        memcpy(cabeza + 4 * GLIFOS * 2, tam, sizeof tam);
        unsigned char *largo = memset(cabeza + 4 * GLIFOS * 2 + sizeof tam, 0, 4 * HOJAS);
        for (int i = 0; i < HOJAS; i++) {
            Hoja *h = p->orden_hojas[i] < 0 ? 0 : &p->hojas[p->orden_hojas[i]];
            if (!h || !h->css) continue;
            static const char PAREJA[] = "\n*{font-size:17px!important;letter-spacing:0!important}";  // en la terminal, todo mide lo mismo
            size_t mas = en_terminal ? sizeof PAREJA - 1 : 0, nh = h->n + mas;
            largo = (unsigned char *)cabeza + 4 * GLIFOS * 2 + sizeof tam;
            largo[i * 4] = nh; largo[i * 4 + 1] = nh >> 8; largo[i * 4 + 2] = nh >> 16;
            cabeza = pedir(cabeza, nc + nh);
            memcpy(cabeza + nc, h->css, h->n);
            memcpy(cabeza + nc + h->n, PAREJA, mas);
            nc += nh;
        }
        const char *html = v->datos;
        size_t n = v->n;
        int cola = p->js && p->js->html ? asprintf(&hecha, "\n%s\n0 200 text/html", v->url) : 0;
        if (cola > 0) html = p->js->html, n = p->js->nhtml; else cola = 0;
        b = p->crudo = nucleo((char *[]){"--ventana", w, 0}, cabeza, nc, html, n, hecha ? hecha : "", cola);
        if (!b) copiar(p->error, sizeof p->error, "el núcleo no pudo leer la página");
        free(cabeza); free(hecha);
        memset(p->orden, -1, sizeof p->orden);
        memset(p->orden_hojas, -1, sizeof p->orden_hojas);
    }
    int cabe = 0;
    bool con_titulo = false;
    while (b && *b && (linea = strsep(&b, "\n"))) {
        char *s = linea[0] && linea[1] ? linea + 2 : "";
        Cosa c = {.que = linea[0]};
        Campo *campo = p->ncampos ? &p->campos[p->ncampos - 1] : 0;
        int k = 0;
        switch (linea[0]) {
        case 's': sscanf(s, "%d %d", &p->codigo, &p->estado); continue;
        case 'e': copiar(p->error, sizeof p->error, s); continue;
        case 'n':
            s = recortar(s);
            if (!con_titulo && *s) { copiar(p->titulo, sizeof p->titulo, s); con_titulo = true; }
            continue;
        case 'u':
            if (strcmp(v->url, s)) { free(v->url); v->url = strdup(s); if (!con_titulo) copiar(p->titulo, sizeof p->titulo, sin_esquema(s)); }
            continue;
        case 'l':
            if (!(p->ne & 255)) p->enlaces = pedir(p->enlaces, (p->ne + 256) * sizeof *p->enlaces);
            p->enlaces[p->ne++] = s;
            continue;
        case 'h': if (hojas < HOJAS) p->orden_hojas[hojas++] = ubicar_hoja(p, s); continue;
        case 'z': sscanf(s, "%d %d", &p->lienzo, &k); p->ancha = k; continue;
        case 'b': {
            Bloque q;
            if (sscanf(s, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d", &q.x, &q.y, &q.w, &q.h, &q.fondo, &q.radio, &q.borde[0][0], &q.borde[0][1],
                &q.borde[1][0], &q.borde[1][1], &q.borde[2][0], &q.borde[2][1], &q.borde[3][0], &q.borde[3][1]) < 14) continue;
            if (!(p->nb & 255)) p->bloques = pedir(p->bloques, (p->nb + 256) * sizeof *p->bloques);
            p->bloques[p->nb++] = q;
            p->alto = SDL_max(p->alto, q.y + q.h);
            continue;
        }
        case 'm':
            p->forms = pedir(p->forms, (p->nforms + 1) * sizeof *p->forms);
            p->forms[p->nforms++] = (Formulario){*s == '1', *s ? s + 2 : s};
            continue;
        case 'N': if (campo) campo->nombre = s; continue;
        case 'V':
            for (char *q; (q = strstr(s, "\u2028"));) { *q = '\n'; memmove(q + 1, q + 3, strlen(q + 3) + 1); }
            if (campo) campo->valor = strdup(s);
            continue;
        case 'o':
            if (!campo) continue;
            if (!(campo->nop & (campo->nop - 1))) campo->op = pedir(campo->op, SDL_max(1, campo->nop * 2) * sizeof *campo->op);
            if (*s == '1') campo->opcion = campo->nop;
            campo->op[campo->nop++] = (Opcion){*s ? s + 2 : s, ""};
            continue;
        case 'P': if (campo) *(campo->nop ? &campo->op[campo->nop - 1].rotulo : &campo->rotulo) = s; continue;
        case 't':
            if (sscanf(s, "%d %d %d %d %d %d %d %d%n", &c.letra, &c.tam, &c.estilo, &c.color, &c.enlace, &c.elem, &c.x, &c.y, &k) < 8 || !s[k]) continue;
            c.s = s + k + 1;
            break;
        case 'i':
            if (sscanf(s, "%d %d %d %d %d %d %d%n", &c.k, &c.enlace, &c.elem, &c.x, &c.y, &c.w, &c.h, &k) < 7 || !s[k]) continue;
            c.s = s + k + 1;
            ubicar_imagen(p, c.k, c.s);
            if (!c.w || c.k >= N(p->orden)) continue;
            c.k = p->orden[c.k];
            break;
        case 'f': {
            Campo n = {.nombre = "", .rotulo = ""};
            int marcas;
            if (sscanf(s, "%c %d %d %d %d %d %d %d", &n.tipo, &marcas, &n.form, &n.elem, &c.x, &c.y, &c.w, &c.h) < 8) continue;
            n.marcado = marcas & 1; n.apagado = marcas & 2;
            if (!(p->ncampos & 63)) p->campos = pedir(p->campos, (p->ncampos + 64) * sizeof *p->campos);
            c.k = p->ncampos;
            p->campos[p->ncampos++] = n;
            if (n.tipo == 'h') continue;
            break;
        }
        case 'g': sscanf(s, "%d %d %d", &c.x, &c.y, &c.k); break;
        case 'r': sscanf(s, "%d %d %d %d", &c.x, &c.y, &c.w, &c.k); break;
        default: continue;
        }
        if (p->nc == cabe) p->cosas = pedir(p->cosas, (cabe = cabe * 2 + 256) * sizeof *p->cosas);
        p->cosas[p->nc++] = c;
        p->alto = SDL_max(p->alto, c.y + c.h);
    }
    conservar_campos(p, antes, nantes, todo);
    for (int i = 0; i < nantes; i++) { free(antes[i].valor); free(antes[i].op); }
    free(antes); free(crudo);
    p->firma = firma(p);
    if (p->crudo) medidas(p, despues);
    if (p->crudo && (memcmp(tam, despues, sizeof tam) || (memcmp(antes_hojas, p->orden_hojas, sizeof antes_hojas) && !faltan_hojas(p))))
        p->reacomodar = SDL_GetTicks() + 1;  // cambió el orden de las imágenes o de las hojas
    Sitio *suyo = sitio_de(v->url, false);
    bool puede = wk_prendido() && !wk.falta && !cfg[JAVASCRIPT] && !(suyo && suyo->motor == 'n') && !p->lectura && !v->fija && !v->envio && empieza(v->url, "http");
    if (puede && wk_sitio(v->url)) p->a_webkit = true;
    if (p->error[0] || p->nc || empieza(v->url, "tutu://")) { p->vacia = 0; return; }
    if (puede && p->estado < 400) {  // vacía: si sigue así cuando termine de armarse, que pruebe WebKit
        if (!p->vacia) p->vacia = SDL_GetTicks() + (p->js ? 1500 : 1);
        return;
    }
    if (p->estado >= 400) snprintf(p->error, sizeof p->error, "el sitio respondió con el error %d", p->estado);
    else if (!p->js || p->js->html) copiar(p->error, sizeof p->error, p->js ? "la página quedó vacía: su JavaScript necesita algo que TutuFind no tiene" :
        cfg[JAVASCRIPT] ? "la página no tiene texto que mostrar con el JavaScript apagado" : "la página no tiene texto que mostrar");
}
static void acomodar(Pestana *p, bool todo) {  // con las medidas del lugar que ocupa
    Lugar_ l = entrar_en(p);
    acomodar_ahi(p, todo);
    salir(l);
    if (p == buscado.p) buscar_de_nuevo();
    if (sel.p == p) sel.p = 0;
}

static bool hay_red(void) {
    struct ifaddrs *a, *i;
    bool hay = false;
    if (getifaddrs(&a)) return true;
    for (i = a; i; i = i->ifa_next)
        hay |= i->ifa_addr && (i->ifa_addr->sa_family == AF_INET || i->ifa_addr->sa_family == AF_INET6) &&
               i->ifa_flags & IFF_RUNNING && !(i->ifa_flags & IFF_LOOPBACK);
    freeifaddrs(a);
    return hay;
}

static void sitio(char *d, size_t n, const char *url) {  // solo el nombre del sitio
    const char *s = sin_esquema(url);
    snprintf(d, SDL_min(n, strcspn(s, "/?#:") + 1), "%s", s);
}
static int distancia(const char *a, const char *b) {  // de Levenshtein, para nombres cortos
    int f[128], n = strlen(b);
    if (n > 127 || strlen(a) > 127) return 99;
    for (int j = 0; j <= n; j++) f[j] = j;
    for (int i = 1; *a; a++, i++)
        for (int j = 1, diag = i - 1, arriba = f[0] = i; j <= n; j++) {
            (void)arriba;
            int v = SDL_min(SDL_min(f[j], f[j - 1]) + 1, diag + (*a != b[j - 1]));
            diag = f[j]; f[j] = v;
        }
    return f[n];
}

static void dejar_campo(void) {  // su página se entera del cambio
    if (ed.en == CAMPO && ed.tocado && ed.arg < P()->ncampos) decir_de(P(), 'b', P()->campos[ed.arg].elem, "");
}
static void soltar_ed(void) { dejar_campo(); ed.en = NADA; ed.s[0] = 0; ed.cur = 0; ed.todo = ed.tocado = false; fila = 0; sucio = true; }
static void escribir_en(int donde, int arg, const char *s) {
    dejar_campo();
    copiar(ed.s, sizeof ed.s, s);
    ed.en = donde; ed.arg = arg; ed.cur = strlen(ed.s); ed.todo = *ed.s; ed.tocado = false;
    fila = 0; quiso[0] = no_esta[0] = 0; sucio = true;
}

static void soltar_visita(Visita *v) { free(v->url); free(v->datos); *v = (Visita){0}; }

// Una página llegó: pasa a ser la visita actual, y borra las de «adelante».
static void arrancar_guion(Pestana *p);
static void llegar(Pestana *p, char *url, char *b, size_t n, int modo, bool casera) {
    free(p->volver); p->volver = 0;
    soltar_pagina(p);
    if (modo == IR || p->iv < 0) {
        while (p->nv > p->iv + 1) soltar_visita(&p->v[--p->nv]);
        if (p->nv == N(p->v)) { soltar_visita(p->v); memmove(p->v, p->v + 1, --p->nv * sizeof *p->v); }
        p->iv = p->nv++;
        p->v[p->iv] = (Visita){0};
    }
    Visita *v = &p->v[p->iv];
    free(v->url); free(v->datos);
    v->url = url; v->datos = b; v->n = n; v->casera = casera;
    v->wk = p->por_wk; v->fija = p->fija; v->envio = p->envio;
    p->por_wk = p->fija = p->envio = p->a_webkit = p->dormida = p->escrito = false;
    p->vacia = 0;
    arrancar_guion(p);
    acomodar(p, false);
    if (!p->error[0] && !v->wk && !empieza(v->url, "tutu://")) anotar(&historial, v->url, p->titulo);
    if (p == P()) {
        quiso[0] = no_esta[0] = 0;
        if (ed.en != AJUSTE && ed.en != PALETA && !ed.tocado) soltar_ed();
        if (!strcmp(v->url, "tutu://inicio")) escribir_en(INICIO, 0, "");
        if (!strcmp(v->url, "tutu://blanco")) escribir_en(DIRECCION, 0, "");
    }
    sucio = true;
}

static bool es_un_archivo(Pestana *p, const char *url, char **b, size_t *n);  // en bajadas.c
static void terminar(Pestana *p) {  // curl cerró su salida
    char *b = p->baja, *url = p->pide;
    size_t n = p->nbaja;
    int como = 0;
    waitpid(p->pid, &como, 0);
    leer_cookies(p->fdc, p->sent);
    close(p->fd); close(p->fdc);
    free(p->sent);
    p->pid = 0; p->pide = p->baja = p->sent = 0; p->nbaja = 0;
    b = pedir(b, n + 1);
    b[n] = 0;
    // Un sitio que no existe y se parece a uno conocido: queda la página anterior y se propone el otro.
    char *fin = n < TOPE ? strrchr(b, '\n') : 0;
    if (fin && atoi(fin + 1) == 6 && p == P() && hay_red()) {
        char malo[256], otro[256];
        sitio(malo, sizeof malo, url);
        for (int k = 0; k < 2 && !quiso[0]; k++) {
            Lista *l = k ? &historial : &marcadores;
            for (int i = l->n - 1; i >= 0 && !quiso[0]; i--) {
                sitio(otro, sizeof otro, l->l[i].url);
                int d = distancia(malo, otro);
                if (d == 1 || d == 2) {
                    escribir_en(DIRECCION, 0, sin_esquema(url));
                    copiar(quiso, sizeof quiso, otro); copiar(no_esta, sizeof no_esta, malo);
                    ed.todo = false;
                }
            }
        }
        if (quiso[0]) { free(b); free(url); sucio = true; return; }
    }
    if (es_un_archivo(p, url, &b, &n)) { p->envio = p->fija = false; free(b); free(url); sucio = true; return; }
    llegar(p, url, b, n, p->modo, WIFEXITED(como) && WEXITSTATUS(como) == ES_PRIVADA);
}

// Baja una página. `pedido` es de `texto`. Con `ajena`, la pidió otra página: no llega a la red de la casa desde afuera.
static void pedir_pagina(Pestana *p, const char *pedido, int modo, bool ajena, bool con_cookies) {
    size_t largo = strlen(pedido), linea = strcspn(pedido, "\n");
    frenar(p);
    if (linea < 9 || linea >= LARGO) return;
    p->sent = strdup(con_cookies && cookies ? cookies : "");
    if ((p->pid = descargar(ajena && !p->v[p->iv].casera ? "r" : "p", pedido, largo, p->sent, &p->fd, &p->fdc)) < 0) {
        p->pid = 0; free(p->sent); p->sent = 0;
        return;
    }
    fcntl(p->fd, F_SETFL, O_NONBLOCK);
    p->pide = strndup(pedido + 7, linea - 8);  // de `url = "…"`
    p->modo = modo;
    p->envio = pedido[linea] && pedido[linea + 1];
    p->desde = SDL_GetTicks();
    if (p == P() && ed.en == DIRECCION) soltar_ed();
    sucio = true;
}

static const char *busca_en;    // para la próxima búsqueda, otro buscador
static void abrir(Pestana *p, const char *dir, int modo, bool es_busqueda) {
    const char *donde = busca_en ? busca_en : buscador;
    busca_en = 0;
    char *local = 0, url[LARGO + 16];
    size_t n = 0;
    bool fija = p->fija;
    frenar(p);
    p->fija = false;
    if (p == P()) quiso[0] = no_esta[0] = 0;
    if (empieza(dir, "tutu://")) { llegar(p, strdup(dir), 0, 0, modo, false); return; }
    if (dir[0] == '/' || empieza(dir, "file:///")) {
        const char *ruta = dir[0] == '/' ? dir : dir + 7;
        static const char FIN[] = "\n\n0 200 text/html";
        snprintf(url, sizeof url, "file://%s", ruta);
        if ((local = leer_archivo(ruta, &n, TOPE))) {
            local = pedir(local, n + sizeof FIN);
            memcpy(local + n, FIN, sizeof FIN);
            llegar(p, strdup(url), local, n + sizeof FIN - 1, modo, false);
        } else llegar(p, strdup(url), strdup("\n\n37 0 "), 7, modo, false);
        return;
    }
    char *pedido = nucleo(es_busqueda ? (char *[]){"--buscar", (char *)donde, (char *)dir} : (char *[]){"--direccion", (char *)dir, 0}, "", 0, "", 0, "", 0);
    if (!pedido || strlen(pedido) >= LARGO) {
        copiar(aviso, sizeof aviso, "La dirección no es válida: va como ejemplo.com o https://ejemplo.com/pagina");
        free(pedido);
        sucio = true;
        return;
    }
    snprintf(url, sizeof url, "%.*s", (int)strcspn(pedido, "\n") - 8, pedido + 7);
    if (!fija && wk_prendido() && !wk.falta && !cfg[JAVASCRIPT] && wk_sitio(url)) wk_abrir(p, url, modo);
    else pedir_pagina(p, pedido, modo, false, true);
    if (p->pid) p->fija = fija;
    free(pedido);
}

static void recibir(Pestana *p) {
    static char b[65536];
    ssize_t k;
    while (p->pid && ((k = read(p->fd, b, sizeof b)) > 0 || (k < 0 && errno == EINTR))) {
        if (k < 0) continue;
        k = SDL_min((size_t)k, TOPE - p->nbaja);
        p->baja = pedir(p->baja, p->nbaja + k + 1);
        memcpy(p->baja + p->nbaja, b, k);
        p->nbaja += k;
        if (p->nbaja == TOPE) { kill(p->pid, SIGKILL); break; }
    }
    if (p->nbaja == TOPE || k == 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) terminar(p);
}

// ---- formularios

static void a_mandar(void);
static struct { Pestana *p; char *pedido; bool propio; } por_mandar;

static void mandar_formulario(Pestana *p, int form, Campo *boton) {
    char *b = 0, *pedido;
    size_t n = 0;
    bool clave = false, hay = false;
    if (form < 1 || form > p->nforms) { copiar(aviso, sizeof aviso, "Este campo no pertenece a un formulario que se pueda mandar."); return; }
    Formulario *f = &p->forms[form - 1];
    FILE *m = open_memstream(&b, &n);
    if (!m) return;
    fprintf(m, "%c%s", f->post ? 'P' : 'G', f->url);
    for (int i = 0; i < p->ncampos; i++) {
        Campo *k = &p->campos[i];
        if (k->form != form || k->apagado || k->tipo == 'b' || (k->tipo == 's' && k != boton) || (strchr("cr", k->tipo) && !k->marcado)) continue;
        clave |= k->tipo == 'p' && *valor_de(k);
        if (*k->nombre) { fprintf(m, "%c%s%c%s", 0, k->nombre, 0, valor_de(k)); hay = true; }
    }
    if (!hay) fputc(0, m);
    fclose(m);
    if (clave && !f->post) copiar(aviso, sizeof aviso, "No lo mandé: este formulario pondría tu contraseña a la vista, en la dirección.");
    else if ((pedido = nucleo((char *[]){"--formulario", 0, 0}, b, n, "", 0, "", 0))) {
        free(por_mandar.pedido);
        por_mandar.p = p; por_mandar.pedido = pedido; por_mandar.propio = mismo_origen(f->url, V()->url);
        if (empieza(f->url, "https://")) a_mandar();
        else {
            copiar(pregunta.s, sizeof pregunta.s, "Este envío viaja sin cifrar: otros en la red podrían leerlo.");
            preguntar("Mandar igual", a_mandar, 0, false);
        }
    }
    free(b);
    sucio = true;
}
static void a_mandar(void) {
    if (por_mandar.p == P() && por_mandar.pedido) pedir_pagina(P(), por_mandar.pedido, IR, true, por_mandar.propio);
    free(por_mandar.pedido); por_mandar.pedido = 0;
}

// ---- los trabajos, y lo que dice el JavaScript

static void arrancar_guion(Pestana *p) {
    Visita *v = &p->v[p->iv];
    char prog[PATH_MAX + 24];
    if (cfg[JAVASCRIPT] || !v->datos || !strcasestr(v->datos, "<script")) return;
    char *html = nucleo((char *[]){"--decodificar", 0, 0}, v->datos, v->n, "", 0, "", 0);
    if (!html) return;
    struct Guion *g = p->js = pedir(0, sizeof *g);
    *g = (struct Guion){0};
    snprintf(prog, sizeof prog, "%s/tutufind-guiones", aqui);
    g->pid = lanzar((char *[]){prog, 0}, &g->entra, &g->sale, -1, 0, true);
    if (g->pid < 0) { g->pid = 0; callar(p); free(html); return; }
    fcntl(g->entra, F_SETFL, O_NONBLOCK); fcntl(g->sale, F_SETFL, O_NONBLOCK);
    // La dirección final, que todavía no pasó por el núcleo: está en la anteúltima línea.
    char *fin = strrchr(v->datos, '\n'), *url = fin;
    while (url && url > v->datos && url[-1] != '\n') url--;
    decir(p, 'u', url ? url : "", url ? fin - url : 0);
    decir(p, 'h', html, strlen(html));
    free(html);
}

static void tomar_nuevo(Pestana *p) {  // la página que dio el guion pasa a verse
    struct Guion *g = p->js;
    if (!g->nuevo) return;
    Uint32 antes = SDL_GetTicks();
    free(g->html);
    g->html = g->nuevo; g->nhtml = g->nnuevo; g->nuevo = 0;
    acomodar(p, g->oidos != g->dichos);  // si no leyó lo último que se escribió, eso manda
    g->proximo = SDL_GetTicks() + SDL_max(50, (SDL_GetTicks() - antes) * 4);
    sucio = true;
}

static char *resolver(Pestana *p, const char *url) {
    return nucleo((char *[]){"--enlace", 0, 0}, p->v[p->iv].url, strlen(p->v[p->iv].url), "\n", 1, url, strlen(url));
}
static char a_donde[LARGO];
static void a_irse(void) { char s[LARGO]; copiar(s, sizeof s, a_donde); abrir(P(), s, IR, false); }

static void oir(Pestana *p, char que, char *s, size_t n) {  // `s` termina en 0
    struct Guion *g = p->js;
    char *resto = memchr(s, '\n', n);
    bool toco = g->toque && SDL_GetTicks() - g->toque < 3000;  // solo el usuario se va de una página
    if (que == 'p' && resto && atoi(s) > 1) {  // con 1 todavía no leyó la página: está en blanco
        free(g->nuevo);
        g->oidos = atoi(s);
        g->nnuevo = s + n - ++resto;
        g->nuevo = pedir(0, g->nnuevo + 1);
        memcpy(g->nuevo, resto, g->nnuevo + 1);
    } else if (que == 'a') {
        snprintf(aviso, sizeof aviso, "La página dice: %.300s", s);
        for (char *q = aviso; *q; q++) if ((unsigned char)*q < 32) *q = ' ';
        sucio = true;
    } else if (que == 'i') {
        char *pedido = resolver(p, s);
        if (pedido && toco) pedir_pagina(p, pedido, IR, false, true);
        else if (pedido && p == P() && strlen(pedido) < LARGO) {
            snprintf(a_donde, sizeof a_donde, "%.*s", (int)strlen(pedido) - 9, pedido + 7);
            snprintf(pregunta.s, sizeof pregunta.s, "Esta página te quiere llevar a %.200s", a_donde);
            preguntar("Ir", a_irse, 0, false);
            sucio = true;
        }
        free(pedido);
    } else if (que == 'e') {
        tomar_nuevo(p);
        int elem = atoi(s), boton = resto ? atoi(resto + 1) : 0;
        for (int i = 0; i < p->ncampos; i++)
            if (p->campos[i].elem == elem && toco && p == P()) {
                Campo *k = 0;
                for (int j = 0; j < p->ncampos; j++) if (boton && p->campos[j].elem == boton) k = &p->campos[j];
                mandar_formulario(p, p->campos[i].form, k);
                break;
            }
    } else if (que == 's' && resto) {  // `NÚMERO TIPO`, la dirección, y si manda algo, su tipo y el resto
        int id = atoi(s);
        char *url = resto + 1, *mas = strchr(url, '\n'), clase = resto[-1], falla[32], *pedido;
        if (mas) *mas++ = 0;
        pedido = g->pedidos++ < 1000 ? resolver(p, url) : 0;
        bool propio = pedido && mismo_origen(pedido + 7, p->v[p->iv].url);
        if (!pedido || (clase == 'f' && !propio) || (clase == 'g' && empieza(p->v[p->iv].url, "https") && !empieza(pedido + 7, "https"))) {
            snprintf(falla, sizeof falla, "%d 0 \n", id);
            decir(p, 'r', falla, strlen(falla));
            free(pedido);
            return;
        }
        size_t largo = strlen(pedido), cuerpo = mas ? s + n - mas : 0;
        pedido = pedir(pedido, largo + cuerpo + 1);
        if (mas) memcpy(pedido + largo, mas, cuerpo);
        encargar(p, clase == 'f' ? 'f' : 'g', id, pedido, largo + cuerpo);
    }
}

static void atender_guion(Pestana *p) {
    struct Guion *g = p->js;
    ssize_t k;
    if (!g) return;
    while (g->pid && g->nva && (k = write(g->entra, g->va, g->nva)) > 0) { memmove(g->va, g->va + k, g->nva -= k); }
    while (g->pid) {
        g->viene = pedir(g->viene, g->nviene + 65537);
        k = read(g->sale, g->viene + g->nviene, 65536);
        if (k < 0 && errno == EINTR) continue;
        if (k < 0 && errno == EAGAIN) break;
        if (k <= 0 || g->nviene > 3 * MAX_BAJADA) {  // terminó: queda la página como está
            kill(g->pid, SIGKILL);
            waitpid(g->pid, 0, 0);
            close(g->entra); close(g->sale);
            g->pid = 0;
            if (!g->html && !g->nuevo) { callar(p); acomodar(p, true); sucio = true; return; }
            break;
        }
        g->nviene += k;
        char *fin;
        size_t n;
        while ((fin = memchr(g->viene, '\n', SDL_min(g->nviene, 32))) && (n = strtoul(g->viene + 1, 0, 10)) <= g->nviene - (fin + 1 - g->viene)) {
            char *s = pedir(0, n + 1), que = g->viene[0];
            memcpy(s, fin + 1, n);
            s[n] = 0;
            g->nviene -= fin + 1 + n - g->viene;
            memmove(g->viene, fin + 1 + n, g->nviene);
            oir(p, que, s, n);
            free(s);
            if (p->js != g) return;
        }
    }
    if (g->nuevo && SDL_GetTicks() >= g->proximo) tomar_nuevo(p);
}

static void terminar_trabajo(Trabajo *t_) {
    Pestana *p = t_->p;
    if (t_->que == 'i') {
        Imagen *m = &p->img[t_->id];
        Uint32 d[4] = {0};
        if (t_->n >= 16) memcpy(d, t_->b, 16);
        m->es = PERDIDA;
        if (en_terminal && d[2] && d[3] && d[2] <= MAX_ANCHO && d[3] <= MAX_ALTO && d[0] < 65536 && d[1] < 65536 && t_->n == 16 + (size_t)d[2] * d[3] * 4 && (p->puntos += t_->n) < 128u << 20) {
            memmove(t_->b, t_->b + 16, t_->n - 16);
            m->puntos = (unsigned char *)t_->b; t_->b = 0;
            m->pw = d[2]; m->ph = d[3]; m->w = d[0]; m->h = d[1]; m->es = LISTA;
        } else
        if (d[2] && d[3] && d[2] <= MAX_ANCHO && d[3] <= MAX_ALTO && d[0] < 65536 && d[1] < 65536 && t_->n == 16 + (size_t)d[2] * d[3] * 4 &&
            (p->puntos += t_->n) < 256u << 20 && (m->t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, d[2], d[3]))) {
            SDL_UpdateTexture(m->t, 0, t_->b + 16, d[2] * 4);
            SDL_SetTextureBlendMode(m->t, SDL_BLENDMODE_BLEND);
            m->w = d[0]; m->h = d[1]; m->es = LISTA;
        }
        if (!p->reacomodar) p->reacomodar = SDL_GetTicks() + 150;  // varias juntas
    } else if (t_->que == 'h') {
        char *b = t_->b = pedir(t_->b, t_->n + 1), *fin, *url;
        int codigo = 1, estado = 0, k = 0;
        Hoja *h = &p->hojas[t_->id];
        b[t_->n] = 0;
        h->lista = true;
        if ((fin = memrchr(b, '\n', t_->n)) && (url = memrchr(b, '\n', fin - b))) {
            sscanf(fin + 1, "%d %d %n", &codigo, &estado, &k);
            if (!codigo && estado == 200 && url - b < 4 << 20 && (!k || !fin[1 + k] || !strncasecmp(fin + 1 + k, "text/css", 8))) {
                h->css = b; h->n = url - b;
                t_->b = 0;
            }
        }
        if (!faltan_hojas(p)) p->reacomodar = SDL_GetTicks() + 1;
    } else {                   // la respuesta termina como la de una página: dirección, y códigos
        char *b = pedir(t_->b, t_->n + 1), *fin, *url, cabeza[300];
        b[t_->n] = 0;
        t_->b = b;
        int codigo = 1, estado = 0, k = 0;
        size_t n = 0;
        if ((fin = memrchr(b, '\n', t_->n)) && (url = memrchr(b, '\n', fin - b))) {
            *fin = 0;
            n = url - b;
            sscanf(fin + 1, "%d %d %n", &codigo, &estado, &k);
            if (codigo || (t_->que == 'f' && !mismo_origen(url + 1, p->v[p->iv].url))) n = estado = 0;
        }
        snprintf(cabeza, sizeof cabeza, "%d %d %.200s\n", t_->id, estado, k ? fin + 1 + k : "");
        size_t c = strlen(cabeza);
        b = pedir(0, c + n);
        memcpy(b, cabeza, c); memcpy(b + c, t_->b, n);
        decir(p, 'r', b, c + n);
        free(b);
    }
    sucio = true;
}

static bool trabajar(void) {  // dice si hay algo en marcha
    int activos = 0;
    for (Trabajo *t_ = trabajos, *sigue; t_; t_ = sigue) {
        sigue = t_->sigue;
        if (!t_->baja) {
            if (activos == 6) continue;
            char clase[3] = {t_->que == 'i' ? 'i' : 's', t_->p->v[t_->p->iv].casera ? 0 : 'r', 0};
            t_->sent = strdup(t_->propio && cookies ? cookies : "");
            t_->baja = descargar(clase, t_->pedido, t_->largo, t_->sent, &t_->fd, &t_->fdc);
            if (t_->baja < 0) { t_->baja = 0; soltar_trabajo(t_); continue; }
            if (t_->que == 'i') {
                int puntos;
                t_->abre = lanzar((char *[]){yo, "--imagen", 0}, 0, &puntos, t_->fd, 0, true);
                if (t_->abre < 0) { t_->abre = 0; t_->fd = open("/dev/null", O_RDONLY); } else t_->fd = puntos;
            }
            fcntl(t_->fd, F_SETFL, O_NONBLOCK);
        }
        activos++;
        for (;;) {
            t_->b = pedir(t_->b, t_->n + 65536);
            ssize_t k = read(t_->fd, t_->b + t_->n, 65536);
            if (k < 0 && errno == EINTR) continue;
            if (k < 0 && errno == EAGAIN) break;
            if (k > 0 && t_->n < 4u * MAX_ANCHO * MAX_ALTO + 65536) { t_->n += k; continue; }
            if (t_->que == 'f' && t_->propio) leer_cookies(t_->fdc, t_->sent);
            terminar_trabajo(t_);
            soltar_trabajo(t_);
            break;
        }
    }
    return activos;
}

static void ver(int i) {
    soltar_ed();
    nzonas = 0;
    i = SDL_clamp(i, 0, ntabs - 1);
    if (tab[i] == otra) { otra = P(); act_der = !act_der; }  // ya está a la vista: pasa a ser la que se usa
    act = i;
    abierto = -1; sel.p = 0;
    if (!pregunta.firme) despreguntar();
    quiso[0] = no_esta[0] = 0;
    P()->vista = SDL_GetTicks();
    if (P()->dormida) despertar(P());
    if (P()->iv >= 0 && es("tutu://inicio")) escribir_en(INICIO, 0, "");
}
static void nueva(const char *url, bool ver_ya) {
    int num = 0;
    if (ntabs == N(tab)) return;
    while (wk_de(num)) num++;
    Pestana *p = tab[ntabs++] = pedir(0, sizeof *p);
    *p = (Pestana){.iv = -1, .num = num};
    soltar_ed();
    if (ver_ya) { act = ntabs - 1; sel.p = 0; }
    const char *casa = cfg[NUEVA] == 2 ? "tutu://blanco" : "tutu://inicio";
    llegar(p, strdup(casa), 0, 0, IR, false);
    if (url || cfg[NUEVA] == 3) abrir(p, url ? url : propio[NUEVA], REPETIR, false);
}
static void nueva_vacia(int nada) { (void)nada; menu = false; nueva(0, true); }
static void olvidar_pestana(Pestana *p);  // en sesion.c: para poder reabrirla
static void cerrar(int i) {
    Pestana *p = tab[i];
    olvidar_pestana(p);
    if (p == otra) otra = 0;
    else if (i == act && otra) {  // queda la de al lado
        for (int j = 0; j < ntabs; j++) if (tab[j] == otra) act = j;
        otra = 0;
    }
    frenar(p);
    wk_decir('x', "%d", p->num);
    soltar_ed();
    soltar_pagina(p);
    while (p->nv) soltar_visita(&p->v[--p->nv]);
    soltar_cosas(p);
    if (buscado.p == p) { buscado.p = 0; buscado.s[0] = 0; buscado.n = buscado.cual = 0; }
    if (sel.p == p) sel.p = 0, sel.arrastra = false;
    free(p->volver);
    free(p->img); free(p);
    memmove(tab + i, tab + i + 1, (--ntabs - i) * sizeof *tab);
    if (!ntabs) { fuera = true; return; }
    ver(act > i ? act - 1 : act);
}
static void moverse(int d) {  // atrás o adelante, sin volver a bajar la página
    Pestana *p = P();
    frenar(p);
    if (V()->wk && (d < 0 ? p->wk_atras : p->wk_adelante)) { wk_decir('z', "%d %d", p->num, d); return; }
    if (p->iv + d < 0 || p->iv + d >= p->nv) return;
    soltar_pagina(p);
    p->iv += d;
    arrancar_guion(p);
    acomodar(p, false);
    if (V()->wk && wk_prendido()) { char *u = strdup(V()->url); wk_decir('x', "%d", p->num); wk_abrir(p, u, REPETIR); free(u); }
    else if (V()->wk) copiar(p->error, sizeof p->error, "WebKit está apagado en tus ajustes");
    ver(act);
}
static void recargar(int nada) {
    (void)nada;
    Pestana *p = P();
    if (p->pid) { frenar(p); return; }
    if (wk_se_ve(p) && wk.pid) { wk_decir('z', "%d %d", p->num, p->wk_carga ? 9 : 0); return; }
    char *u = strdup(V()->url);
    if (V()->wk && wk_prendido()) wk_abrir(p, u, REPETIR);
    else { p->fija = V()->fija; abrir(p, u, REPETIR, false); }
    free(u);
}
static void ir_a(const char *lugar) {  // una página propia: en esta pestaña si está vacía, o en otra
    menu = false;
    if (empieza(V()->url, "tutu://")) { if (!es(lugar)) abrir(P(), lugar, IR, false); }
    else nueva(lugar, true);
}
static void marcar(int nada) {
    (void)nada;
    menu = false;
    if (empieza(V()->url, "tutu://") || P()->error[0]) return;
    int i = buscar_lugar(&marcadores, V()->url);
    if (i >= 0) { sacar_lugar(&marcadores, i); guardar_lista(&marcadores); } else anotar(&marcadores, V()->url, P()->titulo);
    copiar(aviso, sizeof aviso, i >= 0 ? "Saqué esta página de Marcadores." : "Guardé esta página en Marcadores.");
    sucio = true;
}
static void cambiar_modo(int nada) { (void)nada; elegir(MODO, oscuro ? 0 : 1); }

// Una dirección tiene un punto o dos puntos y ningún espacio. Lo demás se busca.
static bool parece_direccion(const char *s) {
    return empieza(s, "/") || empieza(s, "file:///") || empieza(s, "localhost") || (!strchr(s, ' ') && (strchr(s, '.') || strstr(s, "://")));
}
// «w gato» busca gato donde diga «buscar.w». Devuelve cuál es, o -1, y qué se busca.
static int atajo_de(const char *s, const char **que) {
    size_t k = strcspn(s, " ");
    *que = s + k + strspn(s + k, " ");
    for (int i = 0; i < natajos && **que; i++) if (strlen(atajos[i].clave) == k && !strncmp(s, atajos[i].clave, k)) return i;
    return -1;
}
static bool busqueda_corta(const char *s) {
    const char *que;
    int i = atajo_de(s, &que);
    if (i < 0) return false;
    busca_en = atajos[i].valor;
    abrir(P(), que, IR, true);
    return true;
}
static void ir_o_buscar(const char *escrito) {
    char s[LARGO];
    copiar(s, sizeof s, escrito);
    char *limpio = recortar(s);
    if (empieza(limpio, "tutu://")) {
        static const char *propias[] = {"tutu://inicio", "tutu://ajustes", "tutu://historial", "tutu://marcadores", "tutu://descargas"};
        for (int i = 0; i < N(propias); i++) if (!strcmp(limpio, propias[i])) { abrir(P(), propias[i], IR, false); return; }
    }
    if (busqueda_corta(limpio)) return;
    if (*limpio) abrir(P(), limpio, IR, !parece_direccion(limpio));
}
