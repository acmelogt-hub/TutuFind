// TutuFind: la ventana. Dibuja lo que decide el núcleo en Rattle (bin/texto) y le pasa lo que baja curl.
//
// La página nunca llega acá como HTML: `texto --ventana` devuelve una línea por cosa a dibujar, con las direcciones de
// enlaces, imágenes y formularios ya validadas. Lo ajeno se abre en otros procesos (ver aparte.c y guiones.c), que se
// lanzan sin shell y con argumentos fijos: lo que se escribe en un formulario va por tuberías. Solo el usuario abre
// páginas tutu:// y cambia ajustes.

#define _GNU_SOURCE
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <limits.h>
#include <net/if.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "aparte.h"

#define LARGO 8192             // de una dirección o de lo que se escribe
#define TOPE 11000001          // lo que se lee de curl: uno más que el límite de `texto`
#define GLIFOS 0x2500          // como GLYPHS en src/layout.rt
#define HOJAS 64               // como SHEETS en src/style.rt
#define N(a) ((int)(sizeof(a) / sizeof *(a)))

typedef SDL_Color Color;
#define C(h) ((Color){(h) >> 16 & 255, (h) >> 8 & 255, (h) & 255, 255})

typedef struct {
    Color fondo, barra, tinta, gris, palido, apagado, linea, borde, enlace, rojo, cruz, campo, regla, elegido, sobre, codigo,
        pildora, cuerpo;
    int punto;
} Paleta;

static const Paleta TINTA = {C(0xFFFFFF), C(0x2453C4), C(0x141416), C(0x6B7080), C(0xB9C4E6), C(0x8F9BC2), C(0x2453C4),
    C(0x8A93A8), C(0x2453C4), C(0xC0143C), C(0x6B7080), C(0xF3F5FA), C(0xE3E6EE), C(0xEEF2FC), C(0x2F5ED0), C(0xF4F6FB),
    C(0xE3E8F6), C(0x4A4F5C), 4};
static const Paleta NOCHE = {C(0x0A1230), C(0x1D3A9A), C(0xE8EBF4), C(0x8A93B8), C(0x34447A), C(0x4A5C96), C(0x5B82E8),
    C(0x5B82E8), C(0x8FB0FF), C(0xC0143C), C(0x8F9BC2), C(0x131D45), C(0x22305F), C(0x1A2655), C(0x24357A), C(0x111A3E),
    C(0x1A2655), C(0xAEB4CC), 5};
static const Color BLANCO = {255, 255, 255, 255};
static Paleta t;
static bool oscuro;             // el tema es de letra clara sobre fondo oscuro
static bool al_reves;         // en Noche, los colores de una página clara se dan vuelta

static SDL_Window *win;
static SDL_Renderer *ren;
static float E = 1;            // píxeles reales por píxel de diseño
static int W, H;               // tamaño de lo que se está dibujando, en píxeles de diseño: la ventana, una barra o una página
static int mx, my;             // el mouse, medido desde el mismo lugar
static float EV = 1;           // lo mismo, pero de la ventana entera y sin agrandar
static int VW, VH, rmx, rmy;
static bool sucio = true, fuera = false;
static bool en_terminal;       // sin ventana: ver terminal.c
static bool con_estilo_t;      // en la terminal, usa el estilo del sitio
static const char *anchos_celda(void);
static int celdas_hasta(const char *s, int byte);
static Uint32 acomodado;       // cuántas veces se acomodó una página
static char aqui[PATH_MAX], config[PATH_MAX], datos[PATH_MAX];

static void copiar(char *d, size_t n, const char *s) { snprintf(d, n, "%s", s); }
static bool empieza(const char *s, const char *con) { return !strncmp(s, con, strlen(con)); }

static void *pedir(void *p, size_t n) {
    p = realloc(p, n ? n : 1);
    if (!p) { fprintf(stderr, "tutufind: no hay memoria\n"); exit(1); }
    return p;
}

#include "ajustes.c"
#include "temas.c"
#include "dibujo.c"
#include "pestanas.c"
#include "motor.c"
#include "paginas.c"
static void correr_a(Pestana *p, float y);
static void ir_a(const char *lugar);
static void a_pagina(int i);
static bool mouse_movido;
static int ir_a_ajuste = -1;   // al abrir los ajustes, por cuál empezar
#include "campos.c"
#include "sesion.c"
#include "buscar.c"
#include "bajadas.c"
#include "propias.c"
#include "disposicion.c"
#include "interfaz.c"
#include "ordenes.c"
#include "cuadro.c"
#include "entrada.c"
#include "terminal.c"

static void medir(void) {
    int w, h, rw, rh;
    SDL_GetWindowSize(win, &w, &h);
    SDL_GetRendererOutputSize(ren, &rw, &rh);
    float e = (float)rw / w;
    if (e != EV) { EV = E = e; soltar_dibujo(); }
    VW = W = w; VH = H = h;
    caja = (Caja){0, 0, w, h};
    sucio = true;
}

static void carpeta(char *d, const char *variable, const char *si_no) {  // la crea si falta
    const char *base = getenv(variable), *casa = getenv("HOME");
    char b[PATH_MAX - 16];
    if (base && *base == '/') copiar(b, sizeof b, base); else snprintf(b, sizeof b, "%s/%s", casa ? casa : "/tmp", si_no);
    snprintf(d, PATH_MAX, "%s/tutufind", b);
    for (char *s = d + 1; *s; s++) if (*s == '/') { *s = 0; mkdir(d, 0700); *s = '/'; }
    mkdir(d, 0700);
}

static bool hay_placa(void) {  // TUTUFIND_PLACA=no o sí decide por ella
    const char *dicho = getenv("TUTUFIND_PLACA");
    if (dicho && *dicho) return strcmp(dicho, "no");
    DIR *d = opendir("/dev/dri");
    bool hay = false;
    for (struct dirent *e; d && !hay && (e = readdir(d));) {
        char r[300];
        snprintf(r, sizeof r, "/dev/dri/%s", e->d_name);
        hay = empieza(e->d_name, "renderD") && !access(r, R_OK | W_OK);
    }
    if (d) closedir(d);
    return hay;
}

int main(int argc, char **argv) {
    if (argc == 3 && !strcmp(argv[1], "--bajar")) return bajar(argv[2]);
    if (argc == 2 && !strcmp(argv[1], "--imagen")) return imagen();
    ssize_t k = readlink("/proc/self/exe", yo, sizeof yo - 1);
    if (k < 0) return 1;
    yo[k] = 0;
    copiar(aqui, sizeof aqui, yo);
    *strrchr(aqui, '/') = 0;
    signal(SIGPIPE, SIG_IGN);
    carpeta(datos, "XDG_DATA_HOME", ".local/share");
    carpeta(config, "XDG_CONFIG_HOME", ".config");
    strncat(config, "/tutufind.conf", sizeof config - strlen(config) - 1);
    if (access(config, F_OK)) crear_config();
    const char *nombre = strrchr(argv[0], '/');
    bool pedida = argc > 1 && !strcmp(argv[1], "--terminal");
    if (pedida || !strcmp(nombre ? nombre + 1 : argv[0], "tutufind-terminal")) {
        en_terminal = true;
        return terminal(argc > 1 + pedida ? argv[1 + pedida] : 0);
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
    SDL_SetHint("SDL_APP_ID", "tutufind");
    setenv("SDL_VIDEO_WAYLAND_WMCLASS", "tutufind", 0);
    setenv("SDL_VIDEO_X11_WMCLASS", "tutufind", 0);
    if (getenv("WAYLAND_DISPLAY")) setenv("SDL_VIDEODRIVER", "wayland,x11", 0);
    if (!hay_placa()) {  // sin placa, SDL emularía OpenGL: son 130 MB más, y no va más rápido
        SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
        SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
    }
    if (SDL_Init(SDL_INIT_VIDEO) || TTF_Init() || !(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) { fprintf(stderr, "tutufind: %s\n", SDL_GetError()); return 1; }
    win = SDL_CreateWindow("TutuFind", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1440, 900, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (win) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_TARGETTEXTURE);
    if (!ren) { fprintf(stderr, "tutufind: %s\n", SDL_GetError()); return 1; }
    SDL_SetWindowMinimumSize(win, 480, 360);
    SDL_Surface *ic = IMG_Load(recurso("icono-40@2x.png"));
    if (ic) { SDL_SetWindowIcon(win, ic); SDL_FreeSurface(ic); }
    SDL_Surface *c = SDL_CreateRGBSurfaceWithFormat(0, 128, 128, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int y = 0; y < 128; y++)
        for (int x = 0; x < 128; x++) {
            float d = 63.5f - SDL_sqrtf((x - 63.5f) * (x - 63.5f) + (y - 63.5f) * (y - 63.5f));
            ((Uint32 *)((char *)c->pixels + y * c->pitch))[x] = (Uint32)(255 * SDL_clamp(d / 2, 0, 1)) << 24 | 0xFFFFFF;
        }
    circulo = SDL_CreateTextureFromSurface(ren, c);
    SDL_SetTextureBlendMode(circulo, SDL_BLENDMODE_BLEND);
    SDL_FreeSurface(c);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    leer_config();
    leer_lista(&historial); leer_lista(&marcadores);
    leer_sitios();
    wk_vaciar();
    medir();
    char ruta[PATH_MAX];  // un archivo del disco, o una dirección
    bool volvieron = recuperar_sesion();
    if (argc > 1 || !volvieron) nueva(argc > 1 ? !access(argv[1], R_OK) && realpath(argv[1], ruta) ? ruta : argv[1] : 0, true);
    SDL_StartTextInput();

    Uint32 mirado = 0, cuadro = 0;
    while (!fuera) {
        bool bajando = false, cae = !cfg[CAE] && (es("tutu://inicio") && cfg[NUEVA] != 1) && SDL_GetWindowFlags(win) & SDL_WINDOW_INPUT_FOCUS;
        for (int i = 0; i < ntabs; i++) if (tab[i]->pid) { bajando = true; recibir(tab[i]); }
        for (int i = 0; i < ntabs; i++) {
            Pestana *p = tab[i];
            atender_guion(p);
            if (p->reacomodar && SDL_GetTicks() >= p->reacomodar) { acomodar(p, true); sucio = true; }
            if (p->espera && (!faltan_hojas(p) || SDL_GetTicks() >= p->espera)) { p->espera = 0; if (i == act) sucio = true; }
            if (p->espera || p->reacomodar || (i == act && p->js && p->js->pid)) bajando = true;
        }
        if (trabajar()) bajando = true;
        if (wk_atender()) bajando = true;
        if (atender_bajadas()) bajando = true;
        dormir();
        guardar_sesion(false);
        borrar_aviso_viejo();
        bool anima = asomar();
        for (int k = 0; k < 2; k++) anima |= wk.v[k].cuadro && SDL_GetTicks() - wk.v[k].cuadro < 500 && wk_se_ve(en_lado(k));
        if (bajando && cfg[ROJO] == 1 && P()->pid) sucio = true;
        if (cae && SDL_GetTicks() % 5000 / 120 != cuadro) { if (SDL_GetTicks() % 5000 < 720) sucio = true; cuadro = SDL_GetTicks() % 5000 / 120; }
        if (SDL_GetTicks() - mirado > 500) {  // el archivo de ajustes cambió por fuera
            struct stat s;
            mirado = SDL_GetTicks();
            if (!stat(config, &s) && (s.st_mtim.tv_sec != leido.tv_sec || s.st_mtim.tv_nsec != leido.tv_nsec)) { leer_config(); soltar_dibujo(); }
            else if (tema_cambio()) elegir_tema();
        }
        if (sucio) { sucio = false; dibujar(); mover_mouse(rmx, rmy); }
        SDL_Event e;
        if (!SDL_WaitEventTimeout(&e, sucio ? 1 : anima ? 4 : bajando ? 20 : cae ? 60 : 500)) continue;
        do switch (e.type) {
            case SDL_QUIT: fuera = true; break;
            case SDL_WINDOWEVENT: if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) medir(); if (e.window.event == SDL_WINDOWEVENT_LEAVE) mover_mouse(-1, -1); sucio = true; break;
            case SDL_RENDER_TARGETS_RESET: case SDL_RENDER_DEVICE_RESET: soltar_dibujo(); sucio = true; break;
            case SDL_MOUSEMOTION: mover_mouse(e.motion.x, e.motion.y); break;
            case SDL_MOUSEBUTTONDOWN:
                mover_mouse(e.button.x, e.button.y);
                if (e.button.button == SDL_BUTTON_X1) moverse(-1); else if (e.button.button == SDL_BUTTON_X2) moverse(1); else tocar(e.button.button);
                break;
            case SDL_MOUSEBUTTONUP:
                if (arrastra) soltar_arrastre();
                sel.arrastra = false;
                if (e.button.button > 3 || !(wk.botones >> (e.button.button - 1) & 1)) break;
                wk_raton(wk.apretada, 's', e.button.button, 0, 0);
                if (!(wk.botones &= ~(1 << (e.button.button - 1)))) wk.apretada = 0;
                break;
            case SDL_MOUSEWHEEL:
                rueda(e.wheel.preciseX, e.wheel.preciseY);
                break;
            case SDL_TEXTINPUT: if (!(SDL_GetModState() & (KMOD_CTRL | KMOD_LALT)) && !wk_texto(e.text.text)) insertar(e.text.text); break;
            case SDL_KEYDOWN: if (!wk_tecla(e.key.keysym, true)) tecla(e.key.keysym); break;
            case SDL_DROPFILE: soltaron(e.drop.file); SDL_free(e.drop.file); break;
            case SDL_KEYUP: wk_tecla(e.key.keysym, false); break;
        } while (!fuera && SDL_PollEvent(&e));
    }
    guardar_sesion(true);
    cerrar_bajadas();
    for (int i = 0; i < ntabs; i++) { frenar(tab[i]); soltar_pagina(tab[i]); }
    if (wk.pid) kill(wk.pid, SIGTERM);
    SDL_Quit();
    return 0;
}
