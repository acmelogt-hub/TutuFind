// Los otros dos oficios de tutufind-ventana, cada uno en un proceso aparte: `--bajar` habla con la red y `--imagen`
// convierte un archivo de imagen en puntos de color.

#define _GNU_SOURCE
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <arpa/inet.h>
#include <curl/curl.h>
#include <dlfcn.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "aparte.h"
#include "encierro.h"

static char *entrada(size_t *n, size_t tope) {
    char *b = malloc(tope + 1);
    ssize_t k;
    *n = 0;
    while (b && *n < tope && ((k = read(0, b + *n, tope - *n)) > 0 || (k < 0 && errno == EINTR))) if (k > 0) *n += k;
    if (!b) exit(1);
    b[*n] = 0;
    return b;
}

// ---------------------------------------------------------------- --bajar

static bool restringido, con_proxy;
static size_t queda = MAX_BAJADA;
static bool a_un_archivo;     // para guardar: sin límite de tamaño, y dice antes cuánto pesa
static CURL *pedido_;
static __typeof__(curl_easy_getinfo) *informe;

// Todo lo que no es una dirección pública de internet: esta PC, la red de la casa y lo reservado.
static bool privada(const struct sockaddr *s) {
    const unsigned char *b;
    if (s->sa_family == AF_INET6) {
        b = ((const struct sockaddr_in6 *)s)->sin6_addr.s6_addr;
        static const unsigned char MAPA[12] = {[10] = 255, [11] = 255};
        if (memcmp(b, MAPA, 12)) return (b[0] & 0xE0) != 0x20 || (b[0] == 0x20 && b[1] == 2) || (b[0] == 0x20 && b[1] == 1 && b[2] < 2);
        b += 12;
    } else if (s->sa_family == AF_INET) b = (const unsigned char *)&((const struct sockaddr_in *)s)->sin_addr;
    else return true;
    return b[0] == 0 || b[0] == 10 || b[0] == 127 || b[0] >= 224 || (b[0] == 100 && b[1] >= 64 && b[1] < 128) ||
        (b[0] == 169 && b[1] == 254) || (b[0] == 172 && b[1] >= 16 && b[1] < 32) || (b[0] == 192 && b[1] == 168) ||
        (b[0] == 192 && b[1] == 0 && b[2] == 0) || (b[0] == 198 && (b[1] == 18 || b[1] == 19));
}
static curl_socket_t enchufe(void *nada, curlsocktype uso, struct curl_sockaddr *d) {
    (void)nada; (void)uso;
    if (restringido && !con_proxy && privada(&d->addr)) return CURL_SOCKET_BAD;  // se mira en cada conexión y redirección
    return socket(d->family, d->socktype | SOCK_CLOEXEC, d->protocol);
}
static size_t recibido(char *p, size_t uno, size_t n, void *nada) {
    (void)nada;
    if (a_un_archivo) {
        static bool dicho;
        curl_off_t largo = 0;
        if (!dicho && !(informe)(pedido_, CURLINFO_CONTENT_LENGTH_DOWNLOAD_T, &largo)) dprintf(3, "%lld\n", (long long)largo);
        dicho = true;
        return fwrite(p, uno, n, stdout);
    }
    if (n * uno > queda) { queda = 0; return 0; }
    queda -= n * uno;
    return fwrite(p, uno, n, stdout);
}

// La entrada: el largo de las cookies y las cookies, `url = "…"` como lo escribe `texto`, y si hay algo que mandar, su
// tipo en una línea y el resto. La salida: la página y dos líneas más, como las del curl de bin/tutufind.
int bajar(const char *clase) {
    void *lib = dlopen("libcurl.so.4", RTLD_NOW);  // así no importa cómo armó su libcurl cada distribución
    if (!lib) return 1;
#define TRAER(f) __typeof__(curl_##f) *c_##f = (__typeof__(curl_##f) *)dlsym(lib, "curl_" #f); if (!c_##f) return 1
    TRAER(easy_init); TRAER(easy_setopt); TRAER(easy_perform); TRAER(easy_getinfo); TRAER(slist_append); TRAER(global_init);
#undef curl_easy_setopt
#undef curl_easy_getinfo
#define PON(o, v) c_easy_setopt(c, CURLOPT_##o, v)
    size_t n;
    char *b = entrada(&n, 2 * MAX_BAJADA), *resto;
    size_t galletas = strtoul(b, &resto, 10);
    if (*resto++ != '\n' || galletas > (size_t)(b + n - resto)) return 1;
    char *pedido = resto + galletas, *fin = strchr(pedido, '\n'), *cuerpo = 0;
    if (strncmp(pedido, "url = \"", 7) || !fin || fin[-1] != '"') return 1;
    fin[-1] = 0;
    char *tipo = fin + 1, *url = pedido + 7;
    if (*tipo) {
        if (!(cuerpo = strchr(tipo, '\n'))) return 1;
        *cuerpo++ = 0;
    }
    pedido[0] = 0;  // cierra las cookies
    restringido = strchr(clase, 'r');
    bool recurso = strchr(clase, 'i');
    a_un_archivo = strchr(clase, 'd');
    static const char *PROXY[] = {"http_proxy", "https_proxy", "HTTPS_PROXY", "all_proxy", "ALL_PROXY"};
    const char *sin = getenv("no_proxy");
    for (int i = 0; i < 5; i++) con_proxy |= getenv(PROXY[i]) && !(sin && !strcmp(sin, "*"));

    c_global_init(CURL_GLOBAL_DEFAULT);
    CURL *c = c_easy_init();
    struct curl_slist *cabeza = c_slist_append(0, "Expect:");
    if (recurso) cabeza = c_slist_append(cabeza, "Accept: image/png,image/jpeg,image/webp,image/gif,image/svg+xml");
    long seguros = cuerpo && !strncmp(url, "https:", 6) ? CURLPROTO_HTTPS : CURLPROTO_HTTP | CURLPROTO_HTTPS;
    PON(URL, url); PON(FOLLOWLOCATION, 1L); PON(MAXREDIRS, 10L); PON(CONNECTTIMEOUT, 10L); PON(TIMEOUT, 30L); PON(NOSIGNAL, 1L);
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
    PON(PROTOCOLS, (long)(CURLPROTO_HTTP | CURLPROTO_HTTPS)); PON(REDIR_PROTOCOLS, seguros);
    PON(MAXFILESIZE, (long)MAX_BAJADA); PON(WRITEFUNCTION, recibido); PON(OPENSOCKETFUNCTION, enchufe);
    PON(USERAGENT, "Mozilla/5.0 (X11; Linux x86_64) TutuFind/6");
    PON(FAILONERROR, (long)(recurso || a_un_archivo));
    if (a_un_archivo) {  // tarda lo que tarde, mientras avance
        PON(TIMEOUT, 0L); PON(MAXFILESIZE, 0L); PON(LOW_SPEED_LIMIT, 10L); PON(LOW_SPEED_TIME, 60L);
        pedido_ = c; informe = c_easy_getinfo;
    }
    if (getenv("CURL_CA_BUNDLE")) PON(CAINFO, getenv("CURL_CA_BUNDLE"));
    PON(COOKIEFILE, "");
    for (char *g; galletas && (g = strsep(&resto, "\n"));) if (*g) PON(COOKIELIST, g);
    if (cuerpo) {
        char t[200];
        snprintf(t, sizeof t, "Content-Type: %s", tipo);
        cabeza = c_slist_append(cabeza, t);
        PON(POSTFIELDSIZE, (long)(b + n - cuerpo)); PON(POSTFIELDS, cuerpo);
    }
    PON(HTTPHEADER, cabeza);
    int codigo = c_easy_perform(c);
    if (codigo == CURLE_WRITE_ERROR && !queda) codigo = CURLE_FILESIZE_EXCEEDED;
    if (a_un_archivo) return fflush(stdout) || codigo;
    if (recurso) return codigo != 0;
    char *final = 0, *suyo = 0, *ip = 0;
    long estado = 0;
    struct curl_slist *lista = 0;
    c_easy_getinfo(c, CURLINFO_EFFECTIVE_URL, &final); c_easy_getinfo(c, CURLINFO_CONTENT_TYPE, &suyo);
    c_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &estado); c_easy_getinfo(c, CURLINFO_PRIMARY_IP, &ip);
    c_easy_getinfo(c, CURLINFO_COOKIELIST, &lista);
    printf("\n%s\n%d %03ld %s", final ? final : url, codigo, estado, suyo ? suyo : "");
    size_t van = 0;  // las cookies vuelven por otra tubería, y nunca más de lo que le entra
    for (; lista && (van += strlen(lista->data) + 1) <= MAX_COOKIES; lista = lista->next) dprintf(3, "%s\n", lista->data);
    if (fflush(stdout)) return 1;
    struct sockaddr_in a4 = {.sin_family = AF_INET};
    struct sockaddr_in6 a6 = {.sin6_family = AF_INET6};
    if (con_proxy || !ip) return 0;
    if (inet_pton(AF_INET, ip, &a4.sin_addr) == 1) return privada((struct sockaddr *)&a4) ? ES_PRIVADA : 0;
    return inet_pton(AF_INET6, ip, &a6.sin6_addr) == 1 && privada((struct sockaddr *)&a6) ? ES_PRIVADA : 0;
}

// ---------------------------------------------------------------- --imagen

// Lee un archivo y escribe su ancho y alto, los de la copia que manda, y los puntos de la copia, en RGBA.
int imagen(void) {
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG | IMG_INIT_WEBP);  // carga las bibliotecas antes de encerrarse
    encerrar(1500u << 20, 10);
    size_t n;
    char *b = entrada(&n, MAX_BAJADA);
    SDL_RWops *f = SDL_RWFromConstMem(b, n);
    if (!f) return 1;
    SDL_Surface *u = IMG_isPNG(f) ? IMG_LoadPNG_RW(f) : IMG_isJPG(f) ? IMG_LoadJPG_RW(f) : IMG_isWEBP(f) ? IMG_LoadWEBP_RW(f) :
        IMG_isGIF(f) ? IMG_LoadGIF_RW(f) : IMG_isSVG(f) ? IMG_LoadSVG_RW(f) : 0;
    SDL_Surface *s = u ? SDL_ConvertSurfaceFormat(u, SDL_PIXELFORMAT_RGBA32, 0) : 0;
    if (!s || s->w < 1 || s->h < 1 || s->w > 65535 || s->h > 65535) return 1;
    int paso = 1;  // la copia es un número entero de veces más chica: cada punto promedia un cuadrado
    while (s->w / paso > MAX_ANCHO || s->h / paso > MAX_ALTO) paso++;
    int w = SDL_max(1, s->w / paso), h = SDL_max(1, s->h / paso);
    fwrite((Uint32[]){s->w, s->h, w, h}, 4, 4, stdout);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            Uint32 suma[4] = {0}, cuantos = 0;
            for (int j = y * paso; j < SDL_min(s->h, (y + 1) * paso); j++)
                for (int i = x * paso; i < SDL_min(s->w, (x + 1) * paso); i++, cuantos++) {
                    Uint8 *p = (Uint8 *)s->pixels + j * s->pitch + i * 4;
                    for (int k = 0; k < 3; k++) suma[k] += p[k] * p[3];
                    suma[3] += p[3];
                }
            for (int k = 0; k < 3; k++) putchar(suma[3] ? suma[k] / suma[3] : 0);
            putchar(suma[3] / cuantos);
        }
    return fflush(stdout) != 0;
}
