// TutuFind: las páginas que el núcleo en Rattle no puede. Este programa corre WPE WebKit sin ventana propia: dibuja en
// una memoria compartida y la ventana de TutuFind la muestra. Un proceso para todas las pestañas; adentro, WebKit abre
// los suyos, encerrados. Ver «tutufind-webkit» en INTERFACES.md.
//
// Lo prudente, siempre: nada queda en el disco (cookies, contraseñas, caché) salvo que se arranque con --recordar, un
// archivo solo se baja a donde diga la ventana, que antes le pregunta al usuario, no hay cámara, micrófono, ubicación ni
// avisos, y una página de internet no llega a la red de la casa.

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <glib-unix.h>
#include <glib/gstdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <unistd.h>
#include <wpe/webkit.h>
#include <wpe/wpe-platform.h>

#define TOPE (256u << 20)      // de un cuadro: 8192×8192
#define PESTANAS 64            // como en ventana.c

typedef struct { WebKitWebView *web; WPEView *vista; } Pestana;
static Pestana tab[PESTANAS];
// Hasta dos pestañas a la vez, una por ranura. Cada una dibuja en su mitad de la memoria compartida.
typedef struct {
    int ve;                    // la que se ve, o -1
    guint8 *cuadro;
    bool espera;               // la ventana todavía no leyó el último cuadro
    bool entero;               // el próximo va completo
} Ranura;
static Ranura ranura[2] = {{.ve = -1}, {.ve = -1}};
static long memoria = 4096;    // hasta cuánta puede usar una página, en MB
static WPEDisplay *pantalla;
static WebKitNetworkSession *sesion;
static WebKitUserContentManager *contenido;
static WebKitSettings *ajustes;
static WebKitOptionMenu *opciones;
static GMainLoop *vuelta;
static GRegex *casera;
static int sale;

static void decir(char que, const char *formato, ...) G_GNUC_PRINTF(2, 3);
static void decir(char que, const char *formato, ...) {
    va_list v;
    va_start(v, formato);
    g_autofree char *s = g_strdup_vprintf(formato, v), *m = g_strdup_printf("%c %zu\n%s", que, strlen(s), s);
    va_end(v);
    for (size_t n = strlen(m), k = 0; k < n;) {
        ssize_t e = write(sale, m + k, n - k);
        if (e < 0 && errno != EINTR) exit(0);
        if (e > 0) k += e;
    }
}
static int cual(gpointer cosa) {  // de quién es: una vista o una página
    int i = 0;
    while (i < PESTANAS && (!cosa || (tab[i].web != cosa && (gpointer)tab[i].vista != cosa))) i++;
    return i;
}

static Ranura *en_ranura(int i) {  // dónde se ve esa pestaña, si se ve
    for (int k = 0; k < 2; k++) if (i >= 0 && i < PESTANAS && ranura[k].ve == i) return &ranura[k];
    return NULL;
}

// ---------------------------------------------------------------- la «pantalla»: cuadros, cursor, portapapeles

typedef struct { WPEView de; WPEBuffer *puesto, *nuevo; } Vista;
typedef struct { WPEViewClass de; } VistaClass;
G_DEFINE_TYPE(Vista, vista, WPE_TYPE_VIEW)

static void mostrar(Ranura *q, Vista *v, WPEBuffer *b, const WPERectangle *r, guint n) {
    int w = wpe_buffer_get_width(b), h = wpe_buffer_get_height(b), x0 = w, y0 = h, x1 = 0, y1 = 0;
    g_autoptr(GError) e = NULL;
    GBytes *bytes = wpe_buffer_import_to_pixels(b, &e);
    gsize largo = 0;
    const guint8 *p = bytes ? g_bytes_get_data(bytes, &largo) : NULL;
    if (!p || w < 1 || h < 1 || largo < (gsize)w * h * 4 || largo > TOPE) {
        g_printerr("tutufind-webkit: cuadro perdido: %s\n", e ? e->message : "tamaño");
        return;
    }
    WPERectangle todo = {0, 0, w, h};
    if (q->entero || !n) r = &todo, n = 1;
    q->entero = false;
    for (guint i = 0; i < n; i++) {
        int x = CLAMP(r[i].x, 0, w), y = CLAMP(r[i].y, 0, h), xf = CLAMP(r[i].x + r[i].width, x, w), yf = CLAMP(r[i].y + r[i].height, y, h);
        for (int f = y; f < yf; f++) memcpy(q->cuadro + ((gsize)f * w + x) * 4, p + ((gsize)f * w + x) * 4, (xf - x) * 4);
        x0 = MIN(x0, x); y0 = MIN(y0, y); x1 = MAX(x1, xf); y1 = MAX(y1, yf);
    }
    if (x1 <= x0 || y1 <= y0) x0 = y0 = 0, x1 = y1 = 1;
    q->espera = true;
    decir('c', "%d %d %d %d %d %d %d %d", (int)(q - ranura), cual(v), w, h, x0, y0, x1, y1);
}
static void listo(Vista *v) {  // el cuadro nuevo ya se vio: que WebKit haga otro
    if (!v->nuevo) return;
    if (v->puesto) { wpe_view_buffer_released(WPE_VIEW(v), v->puesto); g_object_unref(v->puesto); }
    v->puesto = g_steal_pointer(&v->nuevo);
    wpe_view_buffer_rendered(WPE_VIEW(v), v->puesto);
}
static gboolean listo_luego(gpointer v) { listo(v); return G_SOURCE_REMOVE; }
static gboolean vista_render(WPEView *vista, WPEBuffer *b, const WPERectangle *r, guint n, GError **e) {
    (void)e;
    Vista *v = (Vista *)vista;
    g_set_object(&v->nuevo, b);
    Ranura *q = en_ranura(cual(v));
    if (q && !q->espera) mostrar(q, v, b, r, n); else if (q) q->entero = true;
    if (!q || !q->espera) g_idle_add_full(G_PRIORITY_DEFAULT, listo_luego, g_object_ref(v), g_object_unref);
    return TRUE;
}
static void vista_cursor(WPEView *v, const char *nombre) { if (en_ranura(cual(v))) decir('g', "%d %s", cual(v), nombre); }
static void vista_dispose(GObject *o) {
    Vista *v = (Vista *)o;
    g_clear_object(&v->puesto); g_clear_object(&v->nuevo);
    G_OBJECT_CLASS(vista_parent_class)->dispose(o);
}
static void vista_init(Vista *v) { (void)v; }
static void vista_class_init(VistaClass *c) {
    G_OBJECT_CLASS(c)->dispose = vista_dispose;
    WPE_VIEW_CLASS(c)->render_buffer = vista_render;
    WPE_VIEW_CLASS(c)->set_cursor_from_name = vista_cursor;
}

typedef struct { WPEToplevel de; } Marco;
typedef struct { WPEToplevelClass de; } MarcoClass;
G_DEFINE_TYPE(Marco, marco, WPE_TYPE_TOPLEVEL)
static gboolean marco_completa(WPEToplevel *m, gboolean si) {  // la ventana contesta con `s`
    for (int k = 0; k < 2; k++)
        if (ranura[k].ve >= 0 && wpe_view_get_toplevel(tab[ranura[k].ve].vista) == m) decir('s', "%d %d", ranura[k].ve, si);
    return TRUE;
}
static void marco_init(Marco *m) { (void)m; }
static void marco_class_init(MarcoClass *c) { WPE_TOPLEVEL_CLASS(c)->set_fullscreen = marco_completa; }

typedef struct { WPEClipboard de; } Papeles;
typedef struct { WPEClipboardClass de; } PapelesClass;
G_DEFINE_TYPE(Papeles, papeles, WPE_TYPE_CLIPBOARD)
static bool pegando;
static void papeles_changed(WPEClipboard *p, GPtrArray *f, gboolean de_aca, WPEClipboardContent *c) {
    WPE_CLIPBOARD_CLASS(papeles_parent_class)->changed(p, f, de_aca, c);
    const char *s = c && !pegando ? wpe_clipboard_content_get_text(c) : NULL;
    if (s) decir('t', "%s", s);
}
static void papeles_init(Papeles *p) { (void)p; }
static void papeles_class_init(PapelesClass *c) { WPE_CLIPBOARD_CLASS(c)->changed = papeles_changed; }

typedef struct { WPEDisplay de; WPEClipboard *papeles; } Pantalla;
typedef struct { WPEDisplayClass de; } PantallaClass;
G_DEFINE_TYPE(Pantalla, pantalla, WPE_TYPE_DISPLAY)
static gboolean pantalla_connect(WPEDisplay *d, GError **e) { (void)d; (void)e; return TRUE; }
static WPEView *pantalla_view(WPEDisplay *d) { return g_object_new(vista_get_type(), "display", d, NULL); }
static WPEToplevel *pantalla_toplevel(WPEDisplay *d, guint n) { return g_object_new(marco_get_type(), "display", d, "max-views", n, NULL); }
static WPEClipboard *pantalla_papeles(WPEDisplay *d) {
    Pantalla *p = (Pantalla *)d;
    if (!p->papeles) p->papeles = g_object_new(papeles_get_type(), "display", d, NULL);
    return p->papeles;
}
static void pantalla_init(Pantalla *p) { (void)p; }
static void pantalla_class_init(PantallaClass *c) {
    WPE_DISPLAY_CLASS(c)->connect = pantalla_connect;
    WPE_DISPLAY_CLASS(c)->create_view = pantalla_view;
    WPE_DISPLAY_CLASS(c)->create_toplevel = pantalla_toplevel;
    WPE_DISPLAY_CLASS(c)->get_clipboard = pantalla_papeles;
}

// ---------------------------------------------------------------- lo que una página puede y lo que no

// Direcciones de esta PC o de la red de la casa. Un nombre de internet que apunte a una de ellas no se detecta.
#define N "[0-9]+"
#define SITIO "^[a-z]+://([^/?#]*@)?"
#define FIN "[:/]"
static const char *CASERAS[] = {
    "127\\." N "\\." N "\\." N, "10\\." N "\\." N "\\." N, "192\\.168\\." N "\\." N, "169\\.254\\." N "\\." N, "0\\." N "\\." N "\\." N,
    "172\\.1[6-9]\\." N "\\." N, "172\\.2[0-9]\\." N "\\." N, "172\\.3[01]\\." N "\\." N,
    "100\\.6[4-9]\\." N "\\." N, "100\\.[7-9][0-9]\\." N "\\." N, "100\\.1[01][0-9]\\." N "\\." N, "100\\.12[0-7]\\." N "\\." N,
    "\\[[^/]*\\]", "[^/?#:.]+\\.?", "[^/?#:]*\\.localhost\\.?", "[^/?#:]*\\.local\\.?", "[^/?#:]*\\.lan\\.?", "[^/?#:]*\\.home\\.arpa\\.?", "[^/?#:]*\\.internal\\.?"};
static bool es_casera(const char *url) { return url && g_regex_match(casera, url, 0, NULL); }

// Un filtro de WebKit se compila en el disco. Queda en memoria enseguida, y ahí se borra lo escrito.
typedef struct { GMainLoop *espera; char *dir; bool bien, anuncios; int vuelta; } Filtro;
static int vuelta_anuncios;  // si el ajuste cambió mientras se armaba un filtro, ese ya no va
static WebKitUserContentFilter *anuncios;
static void filtro_listo(GObject *o, GAsyncResult *r, gpointer d) {
    Filtro *q = d;
    g_autoptr(GError) e = NULL;
    WebKitUserContentFilter *f = webkit_user_content_filter_store_save_finish(WEBKIT_USER_CONTENT_FILTER_STORE(o), r, &e);
    if (!f) g_printerr("tutufind-webkit: %s\n", e->message);
    else if (q->anuncios && q->vuelta != vuelta_anuncios) webkit_user_content_filter_unref(f);
    else {
        if (q->anuncios && anuncios) { webkit_user_content_manager_remove_filter(contenido, anuncios); webkit_user_content_filter_unref(anuncios); }
        webkit_user_content_manager_add_filter(contenido, f);
        if (q->anuncios) anuncios = f; else webkit_user_content_filter_unref(f);
        q->bien = true;
    }
    g_autoptr(GDir) dir = g_dir_open(q->dir, 0, NULL);
    for (const char *n; dir && (n = g_dir_read_name(dir));) { g_autofree char *ruta = g_build_filename(q->dir, n, NULL); g_unlink(ruta); }
    g_rmdir(q->dir);
    g_free(q->dir);
    if (q->espera) g_main_loop_quit(q->espera); else g_free(q);
}
static bool compilar(const char *nombre, GString *json, bool esperar) {  // sin `esperar`, siempre dice que sí
    Filtro *q = g_new0(Filtro, 1);
    q->dir = g_dir_make_tmp("tutufind-XXXXXX", NULL);
    q->anuncios = !strcmp(nombre, "anuncios");
    q->vuelta = vuelta_anuncios;
    if (!q->dir) { g_free(q); return false; }
    if (esperar) q->espera = g_main_loop_new(NULL, FALSE);
    g_autoptr(WebKitUserContentFilterStore) store = webkit_user_content_filter_store_new(q->dir);
    g_autoptr(GBytes) b = g_bytes_new(json->str, json->len);
    webkit_user_content_filter_store_save(store, nombre, b, NULL, filtro_listo, q);
    if (!esperar) return true;
    g_main_loop_run(q->espera);
    g_main_loop_unref(q->espera);
    bool bien = q->bien;
    g_free(q);
    return bien;
}
static char *en_json(const char *regex) {  // cada barra invertida, dos veces
    g_auto(GStrv) partes = g_strsplit(regex, "\\", -1);
    return g_strjoinv("\\\\", partes);
}
static void poner_filtro(void) {
    GString *una = g_string_new(NULL), *lista = g_string_new(NULL), *json = g_string_new("[");
    for (guint i = 0; i < G_N_ELEMENTS(CASERAS); i++) {
        g_autofree char *s = g_strconcat(SITIO, CASERAS[i], FIN, NULL), *j = en_json(s);
        g_string_append_printf(una, "%s%s", i ? "|" : "", s);
        g_string_append_printf(lista, "%s\"%s\"", i ? "," : "", j);
    }
    for (guint i = 0; i < G_N_ELEMENTS(CASERAS); i++) {
        g_autofree char *s = g_strconcat(SITIO, CASERAS[i], FIN, NULL), *j = en_json(s);
        g_string_append_printf(json, "%s{\"trigger\":{\"url-filter\":\"%s\",\"unless-top-url\":[%s]},\"action\":{\"type\":\"block\"}}", i ? "," : "", j, lista->str);
    }
    g_string_append_c(json, ']');
    casera = g_regex_new(una->str, G_REGEX_CASELESS, 0, NULL);
    if (!casera || !compilar("casa", json, true)) exit(1);  // sin el filtro no se abre nada
    g_string_free(una, TRUE); g_string_free(lista, TRUE); g_string_free(json, TRUE);
}

// Publicidad y rastreo: una lista de sitios (recursos/bloqueo.txt) a los que otra página no les pide nada.
static char *lista_anuncios;   // la ruta de la lista
static char *de_sitio(char *sitio) {  // «sitio y lo que cuelga de él», o nada si no es un nombre
    sitio = g_strstrip(sitio);
    if (!*sitio || !strchr(sitio, '.') || strspn(sitio, "abcdefghijklmnopqrstuvwxyz0123456789.-") != strlen(sitio)) return NULL;
    g_auto(GStrv) partes = g_strsplit(sitio, ".", -1);
    g_autofree char *con = g_strjoinv("\\\\.", partes);
    return g_strconcat("^[a-z]+://([^/]+\\\\.)?", con, FIN, NULL);
}
static void poner_anuncios(bool si, const char *menos, bool esperar) {  // `menos`: los sitios donde el usuario no bloquea
    g_autofree char *b = NULL;
    vuelta_anuncios++;
    if (!si || !lista_anuncios || !g_file_get_contents(lista_anuncios, &b, NULL, NULL)) {
        if (anuncios) { webkit_user_content_manager_remove_filter(contenido, anuncios); g_clear_pointer(&anuncios, webkit_user_content_filter_unref); }
        return;
    }
    GString *json = g_string_new("["), *salvo = g_string_new(NULL);
    g_auto(GStrv) sin = g_strsplit(menos, " ", -1), renglones = g_strsplit(b, "\n", -1);
    for (int i = 0; sin[i]; i++) {
        g_autofree char *d = de_sitio(sin[i]);
        if (d) g_string_append_printf(salvo, "%s\"%s\"", salvo->len ? "," : ",\"unless-top-url\":[", d);
    }
    if (salvo->len) g_string_append_c(salvo, ']');
    for (int i = 0; renglones[i]; i++) {
        g_autofree char *d = de_sitio(renglones[i]);
        if (d) g_string_append_printf(json, "%s{\"trigger\":{\"url-filter\":\"%s\",\"load-type\":[\"third-party\"]%s},\"action\":{\"type\":\"block\"}}", json->len > 1 ? "," : "", d, salvo->str);
    }
    g_string_append_c(json, ']');
    if (json->len > 2) compilar("anuncios", json, esperar);
    g_string_free(json, TRUE); g_string_free(salvo, TRUE);
}

static gboolean politica(WebKitWebView *w, WebKitPolicyDecision *d, WebKitPolicyDecisionType tipo, gpointer nada) {
    (void)nada;
    if (tipo == WEBKIT_POLICY_DECISION_TYPE_RESPONSE) {
        if (webkit_response_policy_decision_is_mime_type_supported(WEBKIT_RESPONSE_POLICY_DECISION(d))) return FALSE;
        WebKitResponsePolicyDecision *r = WEBKIT_RESPONSE_POLICY_DECISION(d);
        WebKitURIResponse *q = webkit_response_policy_decision_get_response(r);
        const char *clase = webkit_uri_response_get_mime_type(q);
        bool principal = webkit_response_policy_decision_is_main_frame_main_resource(r);
        if (principal) {
            if (webkit_uri_response_get_status_code(q) >= 400 || !clase || !*clase)
                decir('e', "%d %s\nel sitio no contestó con una página (error %u)", cual(w), webkit_uri_response_get_uri(q), webkit_uri_response_get_status_code(q));
            else { webkit_policy_decision_download(d); return TRUE; }
        }
        webkit_policy_decision_ignore(d);
        return TRUE;
    }
    WebKitNavigationAction *a = webkit_navigation_policy_decision_get_navigation_action(WEBKIT_NAVIGATION_POLICY_DECISION(d));
    const char *url = webkit_uri_request_get_uri(webkit_navigation_action_get_request(a));
    bool toco = webkit_navigation_action_is_user_gesture(a), web = g_str_has_prefix(url, "http://") || g_str_has_prefix(url, "https://");
    if (tipo == WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION) {  // una ventana nueva es otra pestaña, si la pidió el usuario
        if (toco && web) decir('n', "%s", url);
        webkit_policy_decision_ignore(d);
        return TRUE;
    }
    if (web && webkit_navigation_action_get_navigation_type(a) == WEBKIT_NAVIGATION_TYPE_LINK_CLICKED &&
        (webkit_navigation_action_get_mouse_button(a) == WPE_BUTTON_MIDDLE || webkit_navigation_action_get_modifiers(a) & WPE_MODIFIER_KEYBOARD_CONTROL)) {
        decir('n', "%s", url);
        webkit_policy_decision_ignore(d);
        return TRUE;
    }
    bool propia = web || g_str_has_prefix(url, "about:") || g_str_has_prefix(url, "blob:") || g_str_has_prefix(url, "data:");
    bool de_afuera = !toco && es_casera(url) && webkit_web_view_get_uri(w) && !es_casera(webkit_web_view_get_uri(w)) &&
        webkit_navigation_action_get_navigation_type(a) != WEBKIT_NAVIGATION_TYPE_BACK_FORWARD && !g_object_get_data(G_OBJECT(w), "pedida");
    if (propia && !de_afuera) return FALSE;
    webkit_policy_decision_ignore(d);
    return TRUE;
}
static gboolean permiso(WebKitWebView *w, WebKitPermissionRequest *p, gpointer nada) {
    (void)w; (void)nada;
    decir('a', WEBKIT_IS_USER_MEDIA_PERMISSION_REQUEST(p) ? "La página pidió la cámara o el micrófono. No se los di." :
        WEBKIT_IS_GEOLOCATION_PERMISSION_REQUEST(p) ? "La página pidió tu ubicación. No se la di." : "La página pidió un permiso. No se lo di.");
    webkit_permission_request_deny(p);
    return TRUE;
}
static gboolean dialogo(WebKitWebView *w, WebKitScriptDialog *d, gpointer nada) {
    (void)w; (void)nada;
    WebKitScriptDialogType t = webkit_script_dialog_get_dialog_type(d);
    if (t == WEBKIT_SCRIPT_DIALOG_BEFORE_UNLOAD_CONFIRM) webkit_script_dialog_confirm_set_confirmed(d, TRUE);
    else decir('a', t == WEBKIT_SCRIPT_DIALOG_ALERT ? "La página dice: %s" : "La página preguntó «%s». Le contesté que no.", webkit_script_dialog_get_message(d));
    return TRUE;
}

// Un archivo para bajar: la ventana le pregunta al usuario y contesta dónde va. Mientras tanto WebKit espera.
static GHashTable *bajadas;    // por número
static void bajada_dice(WebKitDownload *d, int como, const char *que) {
    int id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(d), "id"));
    decir('p', "%d %" G_GUINT64_FORMAT " %d\n%s", id, webkit_download_get_received_data_length(d), como, que);
}
static void bajada_avanza(WebKitDownload *d, guint64 n, gpointer nada) {
    (void)n; (void)nada;
    gint64 ya = g_get_monotonic_time(), *antes = g_object_get_data(G_OBJECT(d), "antes");
    if (antes && ya - *antes < 200000) return;
    if (!antes) g_object_set_data_full(G_OBJECT(d), "antes", antes = g_new(gint64, 1), g_free);
    *antes = ya;
    bajada_dice(d, 0, "");
}
static void bajada_falla(WebKitDownload *d, GError *e, gpointer nada) {
    (void)nada;
    g_object_set_data(G_OBJECT(d), "falla", d);
    bajada_dice(d, 2, e->message);
}
static void bajada_termina(WebKitDownload *d, gpointer nada) {  // llega siempre, también después de una falla
    (void)nada;
    if (!g_object_get_data(G_OBJECT(d), "falla")) bajada_dice(d, 1, "");
    g_hash_table_remove(bajadas, g_object_get_data(G_OBJECT(d), "id"));
}
static gboolean bajada_donde(WebKitDownload *d, const char *nombre, gpointer nada) {
    (void)nada;
    WebKitURIResponse *r = webkit_download_get_response(d);
    g_autofree char *n = g_strdelimit(g_strdup(nombre ? nombre : ""), "\n\r\t", ' ');
    decir('d', "%d %" G_GUINT64_FORMAT "\n%s\n%s", GPOINTER_TO_INT(g_object_get_data(G_OBJECT(d), "id")),
        r ? webkit_uri_response_get_content_length(r) : 0, n, r ? webkit_uri_response_get_uri(r) : "");
    return TRUE;
}
static void descarga(WebKitNetworkSession *s, WebKitDownload *d, gpointer nada) {
    (void)s; (void)nada;
    static int ultimo;
    if (g_hash_table_size(bajadas) >= 20) { webkit_download_cancel(d); return; }
    g_object_set_data(G_OBJECT(d), "id", GINT_TO_POINTER(++ultimo));
    g_hash_table_insert(bajadas, GINT_TO_POINTER(ultimo), g_object_ref(d));
    g_signal_connect(d, "decide-destination", G_CALLBACK(bajada_donde), NULL);
    g_signal_connect(d, "received-data", G_CALLBACK(bajada_avanza), NULL);
    g_signal_connect(d, "failed", G_CALLBACK(bajada_falla), NULL);
    g_signal_connect(d, "finished", G_CALLBACK(bajada_termina), NULL);
}
static gboolean subida(WebKitWebView *w, WebKitFileChooserRequest *r, gpointer nada) {
    (void)w; (void)nada;
    webkit_file_chooser_request_cancel(r);
    decir('a', "La página pidió un archivo tuyo, y TutuFind todavía no sube archivos.");
    return TRUE;
}
static gboolean clave(WebKitWebView *w, WebKitAuthenticationRequest *r, gpointer nada) {
    (void)w; (void)nada;
    webkit_authentication_request_cancel(r);
    decir('a', "El sitio pidió usuario y contraseña con un cuadro del navegador, y TutuFind no lo tiene.");
    return TRUE;
}
static gboolean si(void) { return TRUE; }  // no hay menú propio ni avisos

static gboolean fallo(WebKitWebView *w, WebKitLoadEvent en, const char *url, GError *e, gpointer nada) {
    (void)en; (void)nada;
    if (g_error_matches(e, WEBKIT_NETWORK_ERROR, WEBKIT_NETWORK_ERROR_CANCELLED) || g_error_matches(e, WEBKIT_POLICY_ERROR, WEBKIT_POLICY_ERROR_FRAME_LOAD_INTERRUPTED_BY_POLICY_CHANGE)) return TRUE;
    decir('e', "%d %s\n%s", cual(w), url, e->message);
    return TRUE;
}
static gboolean fallo_tls(WebKitWebView *w, const char *url, GTlsCertificate *c, GTlsCertificateFlags f, gpointer nada) {
    (void)c; (void)f; (void)nada;
    decir('e', "%d %s\nel sitio no pudo probar quién es: su certificado no vale", cual(w), url);
    return TRUE;
}
// Una página que se come la memoria se corta, aunque esté trabada: hasta `memoria`, o un tercio de la que tiene la PC.
static bool gorda;
static long del_proceso(int pid, const char *archivo, const char *que) {  // un número de /proc/PID/archivo
    g_autofree char *ruta = g_strdup_printf("/proc/%d/%s", pid, archivo), *s = NULL;
    const char *t = g_file_get_contents(ruta, &s, NULL, NULL) ? strstr(s, que) : NULL;
    return t ? atol(t + strlen(que)) : 0;
}
static gboolean pesar(gpointer nada) {
    (void)nada;
    long tope = MIN(memoria << 10, sysconf(_SC_PHYS_PAGES) / 3 * (sysconf(_SC_PAGESIZE) / 1024));  // en KB
    g_autoptr(GDir) d = g_dir_open("/proc", 0, NULL);
    for (const char *n; d && (n = g_dir_read_name(d));) {
        int pid = atoi(n), padre = pid;
        if (pid < 2 || del_proceso(pid, "status", "RssAnon:") < tope) continue;
        g_autofree char *ruta = g_strdup_printf("/proc/%d/comm", pid), *nombre = NULL;
        if (!g_file_get_contents(ruta, &nombre, NULL, NULL) || strcmp(nombre, "WPEWebProcess\n")) continue;
        for (int i = 0; i < 4 && padre > 1 && padre != getpid(); i++) padre = del_proceso(padre, "status", "PPid:");
        if (padre == getpid()) { gorda = true; kill(pid, SIGKILL); }
    }
    return G_SOURCE_CONTINUE;
}

static void murio(WebKitWebView *w, WebKitWebProcessTerminationReason r, gpointer nada) {
    (void)nada;
    decir('e', "%d %s\n%s", cual(w), webkit_web_view_get_uri(w) ? webkit_web_view_get_uri(w) : "", gorda || r == WEBKIT_WEB_PROCESS_EXCEEDED_MEMORY_LIMIT ? "la página usó demasiada memoria" : "WebKit se cerró con esta página");
    gorda = false;
}
static void estado(WebKitWebView *w) {
    const char *url = webkit_web_view_get_uri(w), *t = webkit_web_view_get_title(w);
    if (webkit_web_view_is_loading(w)) g_object_set_data(G_OBJECT(w), "pedida", NULL);
    g_autofree char *titulo = g_strdelimit(g_strdup(t ? t : ""), "\n\r\t", ' ');
    decir('u', "%d %d %d %d\n%s\n%s", cual(w), webkit_web_view_can_go_back(w), webkit_web_view_can_go_forward(w), webkit_web_view_is_loading(w), url ? url : "", titulo);
}

static void apunta(WebKitWebView *w, WebKitHitTestResult *r, guint m, gpointer nada) {  // a dónde lleva el enlace bajo el mouse
    (void)m; (void)nada;
    static char *antes;
    const char *url = webkit_hit_test_result_context_is_link(r) ? webkit_hit_test_result_get_link_uri(r) : "";
    if (en_ranura(cual(w)) && g_strcmp0(antes, url)) { g_free(antes); antes = g_strdup(url); decir('h', "%d %s", cual(w), url); }
}
static void suena(WebKitWebView *w) { decir('w', "%d %d", cual(w), webkit_web_view_is_playing_audio(w)); }
static void contadas(WebKitFindController *f, guint n, gpointer nada) { (void)nada; decir('b', "%d %u", cual(webkit_find_controller_get_web_view(f)), n); }
static void no_hay(WebKitFindController *f, gpointer nada) { contadas(f, 0, nada); }

// El menú del botón derecho lo dibuja la ventana: acá va qué hay debajo, con lo que esté seleccionado.
static double ultimo_x, ultimo_y;
static void menu_con(GObject *o, GAsyncResult *r, gpointer d) {
    g_autofree char *cabeza = d, *s = NULL;
    g_autoptr(JSCValue) v = webkit_web_view_evaluate_javascript_finish(WEBKIT_WEB_VIEW(o), r, NULL);
    if (v && jsc_value_is_string(v)) s = jsc_value_to_string(v);
    if (cual(o) < PESTANAS) decir('M', "%s\n%s", cabeza, s ? s : "");
}
static gboolean menu(WebKitWebView *w, WebKitContextMenu *m, WebKitHitTestResult *h, gpointer nada) {
    (void)m; (void)nada;
    if (!en_ranura(cual(w))) return TRUE;
    char *cabeza = g_strdup_printf("%d %g %g %d\n%s\n%s", cual(w), ultimo_x, ultimo_y, webkit_hit_test_result_context_is_editable(h),
        webkit_hit_test_result_context_is_link(h) ? webkit_hit_test_result_get_link_uri(h) : "",
        webkit_hit_test_result_context_is_image(h) ? webkit_hit_test_result_get_image_uri(h) : "");
    webkit_web_view_evaluate_javascript(w, "String(getSelection()).slice(0,1000)", -1, "tutufind", NULL, NULL, menu_con, cabeza);
    return TRUE;
}

static void opciones_cerradas(WebKitOptionMenu *m, gpointer nada) { (void)nada; if (m == opciones) { g_clear_object(&opciones); decir('q', "."); } }
static gboolean opciones_abrir(WebKitWebView *w, WebKitOptionMenu *m, WebKitRectangle *r, gpointer nada) {
    (void)nada;
    if (!en_ranura(cual(w))) return FALSE;
    GString *s = g_string_new(NULL);
    int elegida = 0, n = webkit_option_menu_get_n_items(m);
    for (int i = 0; i < n; i++) {
        WebKitOptionMenuItem *o = webkit_option_menu_get_item(m, i);
        g_autofree char *rotulo = g_strdelimit(g_strdup(webkit_option_menu_item_get_label(o)), "\n\r\t", ' ');
        if (webkit_option_menu_item_is_selected(o)) elegida = i;
        g_string_append_printf(s, "\n%c%s", webkit_option_menu_item_is_group_label(o) ? 'g' : webkit_option_menu_item_is_enabled(o) ? 's' : 'n', rotulo);
    }
    g_set_object(&opciones, m);
    g_signal_connect(m, "close", G_CALLBACK(opciones_cerradas), NULL);
    decir('o', "%d %d %d %d %d %d%s", cual(w), r->x, r->y, r->width, r->height, elegida, s->str);
    g_string_free(s, TRUE);
    return TRUE;
}

// ---------------------------------------------------------------- lo que pide la ventana

static Pestana *pestana(int i) {  // la crea si falta
    if (i < 0 || i >= PESTANAS) return NULL;
    Pestana *p = &tab[i];
    if (p->web) return p;
    p->web = g_object_ref_sink(g_object_new(WEBKIT_TYPE_WEB_VIEW, "display", pantalla, "network-session", sesion, "user-content-manager", contenido, "settings", ajustes, NULL));
    p->vista = webkit_web_view_get_wpe_view(p->web);
    if (!wpe_view_get_toplevel(p->vista)) {
        WPEToplevel *m = wpe_display_create_toplevel(pantalla, 1);
        wpe_view_set_toplevel(p->vista, m);
        g_object_unref(m);
    }
    wpe_view_set_visible(p->vista, FALSE);
    static const struct { const char *que; GCallback f; } OYE[] = {
        {"decide-policy", G_CALLBACK(politica)}, {"permission-request", G_CALLBACK(permiso)}, {"script-dialog", G_CALLBACK(dialogo)},
        {"run-file-chooser", G_CALLBACK(subida)}, {"authenticate", G_CALLBACK(clave)}, {"load-failed", G_CALLBACK(fallo)},
        {"load-failed-with-tls-errors", G_CALLBACK(fallo_tls)}, {"web-process-terminated", G_CALLBACK(murio)},
        {"mouse-target-changed", G_CALLBACK(apunta)}, {"show-option-menu", G_CALLBACK(opciones_abrir)}, {"notify::uri", G_CALLBACK(estado)}, {"notify::title", G_CALLBACK(estado)},
        {"notify::is-loading", G_CALLBACK(estado)}, {"notify::is-playing-audio", G_CALLBACK(suena)}, {"context-menu", G_CALLBACK(menu)}, {"show-notification", G_CALLBACK(si)}};
    for (guint k = 0; k < G_N_ELEMENTS(OYE); k++) g_signal_connect(p->web, OYE[k].que, OYE[k].f, NULL);
    WebKitFindController *f = webkit_web_view_get_find_controller(p->web);
    g_signal_connect(f, "counted-matches", G_CALLBACK(contadas), NULL);
    g_signal_connect(f, "failed-to-find-text", G_CALLBACK(no_hay), NULL);
    return p;
}
static void cerrar(int i) {
    Pestana *p = i >= 0 && i < PESTANAS ? &tab[i] : NULL;
    if (!p || !p->web) return;
    Ranura *q = en_ranura(i);
    if (q) { q->ve = -1; q->espera = false; }
    g_signal_handlers_disconnect_matched(p->web, G_SIGNAL_MATCH_DATA, 0, 0, NULL, NULL, NULL);
    webkit_web_view_try_close(p->web);
    g_object_unref(p->web);
    *p = (Pestana){0};
}
static void tapar(Ranura *q) {
    if (q->ve >= 0) { WPEView *v = tab[q->ve].vista; wpe_view_focus_out(v); wpe_view_set_visible(v, FALSE); listo((Vista *)v); }
    q->ve = -1; q->espera = false; q->entero = true;
    if (opciones) webkit_option_menu_close(opciones);
}
static void ver(int k, int i, int w, int h, double e) {
    if (k < 0 || k > 1) return;
    Ranura *q = &ranura[k], *otra = &ranura[!k];
    if (i >= 0 && otra->ve == i) tapar(otra);  // cambió de lado
    if (q->ve != i) tapar(q);
    Pestana *p = pestana(i);
    if (!p || w < 1 || h < 1 || e <= 0 || w * e * h * e * 4 > TOPE) return;
    WPEToplevel *m = wpe_view_get_toplevel(p->vista);
    if (wpe_toplevel_get_scale(m) != e) wpe_toplevel_scale_changed(m, e);
    wpe_toplevel_resized(m, w, h);
    wpe_view_resized(p->vista, w, h);
    if (q->ve == i) return;
    q->ve = i;
    wpe_view_set_visible(p->vista, TRUE);
    wpe_view_map(p->vista);
    Vista *v = (Vista *)p->vista;
    if (v->puesto) mostrar(q, v, v->puesto, NULL, 0);  // lo último que se vio, mientras llega lo nuevo
}

static WPEModifiers modos(int m) {  // 1 Ctrl, 2 Mayúsculas, 4 Alt, 8 Super; 16, 32 y 64, los botones
    return (m & 1 ? WPE_MODIFIER_KEYBOARD_CONTROL : 0) | (m & 2 ? WPE_MODIFIER_KEYBOARD_SHIFT : 0) | (m & 4 ? WPE_MODIFIER_KEYBOARD_ALT : 0) |
        (m & 8 ? WPE_MODIFIER_KEYBOARD_META : 0) | (m & 16 ? WPE_MODIFIER_POINTER_BUTTON1 : 0) | (m & 32 ? WPE_MODIFIER_POINTER_BUTTON2 : 0) | (m & 64 ? WPE_MODIFIER_POINTER_BUTTON3 : 0);
}
static void raton(const char *s) {
    static double ax, ay;
    char que;
    double x, y, dx, dy;
    int boton, m, i;
    if (sscanf(s, "%d %c %lf %lf %d %d %lf %lf", &i, &que, &x, &y, &boton, &m, &dx, &dy) < 8 || !en_ranura(i)) return;
    WPEView *v = tab[i].vista;
    guint32 t = g_get_monotonic_time() / 1000;
    WPEEvent *e = que == 'r' ? wpe_event_scroll_new(v, WPE_INPUT_SOURCE_MOUSE, t, modos(m), dx, dy, FALSE, FALSE, x, y) :
        que == 'b' || que == 's' ? wpe_event_pointer_button_new(que == 'b' ? WPE_EVENT_POINTER_DOWN : WPE_EVENT_POINTER_UP, v, WPE_INPUT_SOURCE_MOUSE, t, modos(m), boton, x, y,
            que == 'b' ? wpe_view_compute_press_count(v, x, y, boton, t) : 0) :
        wpe_event_pointer_move_new(que == 'f' ? WPE_EVENT_POINTER_LEAVE : WPE_EVENT_POINTER_MOVE, v, WPE_INPUT_SOURCE_MOUSE, t, modos(m), x, y, x - ax, y - ay);
    ultimo_x = ax = x; ultimo_y = ay = y;
    wpe_view_event(v, e);
    wpe_event_unref(e);
}
static void tecla(const char *s) {
    int baja, codigo, m, i;
    guint simbolo;
    if (sscanf(s, "%d %d %u %d %d", &i, &baja, &simbolo, &codigo, &m) < 5 || !en_ranura(i)) return;
    guint k = simbolo & 1u << 31 ? simbolo & ~(1u << 31) : wpe_unicode_to_keyval(simbolo);
    WPEEvent *e = wpe_event_keyboard_new(baja ? WPE_EVENT_KEYBOARD_KEY_DOWN : WPE_EVENT_KEYBOARD_KEY_UP, tab[i].vista, WPE_INPUT_SOURCE_KEYBOARD,
        g_get_monotonic_time() / 1000, modos(m), codigo, k);
    wpe_view_event(tab[i].vista, e);
    wpe_event_unref(e);
}

static void hacer(char que, char *s) {
    int i = 0, w = 0, h = 0, k = 0;
    double e = 1;
    switch (que) {
    case 'v': if (sscanf(s, "%d %d %d %d %lf", &k, &i, &w, &h, &e) == 5) ver(k, i, w, h, e); break;
    case 'a': {
        Pestana *p = sscanf(s, "%d %n", &i, &k) == 1 ? pestana(i) : NULL;
        if (!p || !(g_str_has_prefix(s + k, "http://") || g_str_has_prefix(s + k, "https://"))) break;
        g_object_set_data(G_OBJECT(p->web), "pedida", p);  // la escribió el usuario: puede ser de su red
        webkit_web_view_load_uri(p->web, s + k);
        break;
    }
    case 'z': {
        Pestana *p = sscanf(s, "%d %d", &i, &k) == 2 ? pestana(i) : NULL;
        if (!p) break;
        if (k < 0) webkit_web_view_go_back(p->web); else if (k == 1) webkit_web_view_go_forward(p->web);
        else if (!k) webkit_web_view_reload(p->web); else webkit_web_view_stop_loading(p->web);
        break;
    }
    case 'x': cerrar(atoi(s)); break;
    case 'm': raton(s); break;
    case 'k': tecla(s); break;
    case 'f': if (sscanf(s, "%d %d", &i, &k) == 2 && en_ranura(i)) { if (k) wpe_view_focus_in(tab[i].vista); else wpe_view_focus_out(tab[i].vista); } break;
    case 'b': {                // buscar en la página
        int n = 0;
        if (sscanf(s, "%d %d%n", &i, &k, &n) < 2 || i < 0 || i >= PESTANAS || !tab[i].web) break;
        WebKitFindController *f = webkit_web_view_get_find_controller(tab[i].web);
        const guint32 como = WEBKIT_FIND_OPTIONS_CASE_INSENSITIVE | WEBKIT_FIND_OPTIONS_WRAP_AROUND;
        s += n + (s[n] == ' ');
        if (!*s) webkit_find_controller_search_finish(f);
        else if (k > 0) webkit_find_controller_search_next(f);
        else if (k < 0) webkit_find_controller_search_previous(f);
        else { webkit_find_controller_search(f, s, como, 1000); webkit_find_controller_count_matches(f, s, como, 1000); }
        break;
    }
    case 'e': if (sscanf(s, "%d %lf", &i, &e) == 2 && i >= 0 && i < PESTANAS && tab[i].web && e >= .2 && e <= 6) webkit_web_view_set_zoom_level(tab[i].web, e); break;
    case 'q': if (sscanf(s, "%d %d", &i, &k) == 2 && i >= 0 && i < PESTANAS && tab[i].web) webkit_web_view_set_is_muted(tab[i].web, k); break;
    case 'd': {                // a dónde va un archivo; sin ruta, no se baja
        WebKitDownload *d = sscanf(s, "%d %n", &i, &k) == 1 ? g_hash_table_lookup(bajadas, GINT_TO_POINTER(i)) : NULL;
        if (!d) break;
        if (s[k] == '/') webkit_download_set_destination(d, s + k); else webkit_download_cancel(d);
        break;
    }
    case 'i': if (sscanf(s, "%d %n", &i, &k) == 1 && i >= 0 && i < PESTANAS && tab[i].web && *(s + k)) g_object_unref(webkit_web_view_download_uri(tab[i].web, s + k)); break;
    case 'n': poner_anuncios(*s == '1', *s ? s + 1 : "", false); break;
    case 'E': {
        static const char *PUEDE[] = {"Copy", "Cut", "Paste", "SelectAll"};
        if (sscanf(s, "%d %n", &i, &k) != 1 || i < 0 || i >= PESTANAS || !tab[i].web) break;
        for (guint j = 0; j < G_N_ELEMENTS(PUEDE); j++) if (!strcmp(s + k, PUEDE[j])) webkit_web_view_execute_editing_command(tab[i].web, PUEDE[j]);
        break;
    }
    case 'p': {
        WPEClipboardContent *c = wpe_clipboard_content_new();
        wpe_clipboard_content_set_text(c, s);
        pegando = true;
        wpe_clipboard_set_content(wpe_display_get_clipboard(pantalla), c);
        pegando = false;
        wpe_clipboard_content_unref(c);
        break;
    }
    case 'o':
        if (!opciones) break;
        if ((k = atoi(s)) >= 0) webkit_option_menu_activate_item(opciones, k);
        if (opciones) webkit_option_menu_close(opciones);
        break;
    case 'l':
        if ((k = atoi(s)) < 0 || k > 1) break;
        Ranura *q = &ranura[k];
        q->espera = false;
        if (q->ve < 0) break;
        Vista *v = (Vista *)tab[q->ve].vista;
        if (q->entero && v->nuevo) mostrar(q, v, v->nuevo, NULL, 0); else listo(v);
        break;
    case 's':
        if (sscanf(s, "%d %d", &i, &k) == 2 && en_ranura(i)) {
            WPEToplevel *m = wpe_view_get_toplevel(tab[i].vista);
            int t = wpe_toplevel_get_state(m);
            wpe_toplevel_state_changed(m, k ? t | WPE_TOPLEVEL_STATE_FULLSCREEN : t & ~WPE_TOPLEVEL_STATE_FULLSCREEN);
        }
        break;
    case 'c':
        webkit_settings_set_enable_javascript(ajustes, s[0] == '1');
        webkit_settings_set_auto_load_images(ajustes, s[1] == '1');
        wpe_settings_set_boolean(wpe_display_get_settings(pantalla), WPE_SETTING_DARK_MODE, s[2] == '1', WPE_SETTINGS_SOURCE_APPLICATION, NULL);
        break;
    }
}
static gboolean leer(gint fd, GIOCondition c, gpointer nada) {
    (void)c; (void)nada;
    static GString *b;
    if (!b) b = g_string_new(NULL);
    char t[65536], *fin;
    ssize_t k = read(fd, t, sizeof t);
    if (k < 0 && errno == EINTR) return G_SOURCE_CONTINUE;
    if (k <= 0) { g_main_loop_quit(vuelta); return G_SOURCE_REMOVE; }  // la ventana se cerró
    g_string_append_len(b, t, k);
    gsize n;
    while (b->len > 2 && (fin = memchr(b->str, '\n', b->len)) && (n = strtoul(b->str + 1, NULL, 10)) <= b->len - (fin + 1 - b->str)) {
        char que = b->str[0];
        g_autofree char *s = g_strndup(fin + 1, n);
        g_string_erase(b, 0, fin + 1 - b->str + n);
        hacer(que, s);
    }
    return G_SOURCE_CONTINUE;
}

// tutufind-webkit [--recordar DATOS CACHÉ] [--memoria MB] [--anuncios LISTA SITIOS]
int main(int argc, char **argv) {
    const char *datos = NULL, *cache = NULL, *menos = "";
    static const char *NO[] = {"WEBKIT_DISABLE_SANDBOX_THIS_IS_DANGEROUS", "WEBKIT_INSPECTOR_SERVER", "WEBKIT_INSPECTOR_HTTP_SERVER", "WEBKIT_INJECTED_BUNDLE_PATH", "WEBKIT_EXEC_PATH"};
#ifndef PRUEBA
    for (guint i = 0; i < G_N_ELEMENTS(NO); i++) unsetenv(NO[i]);
#else
    (void)NO;
#endif
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--recordar") && i + 2 < argc) datos = argv[++i], cache = argv[++i];
        else if (!strcmp(argv[i], "--memoria") && i + 1 < argc) { memoria = atol(argv[++i]); memoria = CLAMP(memoria, 256, 65536); }
        else if (!strcmp(argv[i], "--anuncios") && i + 2 < argc) lista_anuncios = argv[++i], menos = argv[++i];
    }
    setenv("GIO_USE_VFS", "local", 1);  // si no, GIO anota en el disco de dónde salió cada archivo bajado
    prctl(PR_SET_PDEATHSIG, SIGTERM);
    sale = fcntl(1, F_DUPFD_CLOEXEC, 10);  // por la salida solo hablamos nosotros
    dup2(2, 1);
    int fd = memfd_create("tutufind", MFD_CLOEXEC);
    if (sale < 0 || fd < 0 || ftruncate(fd, 2l * TOPE) || (ranura[0].cuadro = mmap(NULL, 2l * TOPE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0)) == MAP_FAILED) return 1;
    ranura[1].cuadro = ranura[0].cuadro + TOPE;
    bajadas = g_hash_table_new_full(NULL, NULL, NULL, g_object_unref);

    vuelta = g_main_loop_new(NULL, FALSE);
    pantalla = g_object_new(pantalla_get_type(), NULL);
    if (!wpe_display_connect(pantalla, NULL)) return 1;
    wpe_display_set_primary(pantalla);
    wpe_display_set_available_input_devices(pantalla, WPE_AVAILABLE_INPUT_DEVICE_MOUSE | WPE_AVAILABLE_INPUT_DEVICE_KEYBOARD);
    sesion = datos ? webkit_network_session_new(datos, cache) : webkit_network_session_new_ephemeral();
    if (datos) {
        g_autofree char *galletas = g_build_filename(datos, "cookies.sqlite", NULL);
        webkit_cookie_manager_set_persistent_storage(webkit_network_session_get_cookie_manager(sesion), galletas, WEBKIT_COOKIE_PERSISTENT_STORAGE_SQLITE);
    }
    webkit_network_session_set_persistent_credential_storage_enabled(sesion, FALSE);
    webkit_network_session_set_itp_enabled(sesion, TRUE);
    webkit_cookie_manager_set_accept_policy(webkit_network_session_get_cookie_manager(sesion), WEBKIT_COOKIE_POLICY_ACCEPT_NO_THIRD_PARTY);
    g_signal_connect(sesion, "download-started", G_CALLBACK(descarga), NULL);
    contenido = webkit_user_content_manager_new();
    ajustes = webkit_settings_new();
    g_object_set(ajustes, "enable-webrtc", FALSE, "enable-media-stream", FALSE, "enable-smooth-scrolling", TRUE, NULL);
    poner_filtro();
    poner_anuncios(strcmp(menos, "-"), menos, true);  // «-»: apagado
    decir('m', "/proc/%d/fd/%d", getpid(), fd);
    g_timeout_add_seconds(1, pesar, NULL);
    g_unix_fd_add(0, G_IO_IN | G_IO_HUP, leer, NULL);
    g_main_loop_run(vuelta);
    for (int i = 0; i < PESTANAS; i++) cerrar(i);
    return 0;
}
