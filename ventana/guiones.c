// tutufind-guiones: corre el JavaScript de una página, con QuickJS y el DOM de dom.js. Lee mensajes de la ventana y le
// contesta con otros: una letra, el largo y el contenido. Está encerrado: ver encierro.h.

#define _GNU_SOURCE
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "encierro.h"
#include "quickjs.h"

#define MEMORIA (256u << 20)
#define SEGUNDOS 5             // de procesador, para lo que hace un toque, un reloj o un guion

__asm__(".section .rodata\ndom: .incbin \"dom.js\"\ndom_fin: .byte 0\n.previous");
extern const char dom[], dom_fin[];

static JSRuntime *rt;
static JSContext *ctx;
static double limite;

static double reloj(clockid_t cual) {
    struct timespec t;
    clock_gettime(cual, &t);
    return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}
static int cortar(JSContext *r, void *nada) { (void)r; (void)nada; return reloj(CLOCK_PROCESS_CPUTIME_ID) > limite; }
static void empezar(void) { limite = reloj(CLOCK_PROCESS_CPUTIME_ID) + SEGUNDOS * 1000; }

static void mandar(const char *p, size_t n) {
    while (n) {
        ssize_t k = write(1, p, n);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) _exit(0);
        p += k; n -= k;
    }
}
static JSValue decir(JSContext *c, JSValueConst yo, int n, JSValueConst *a) {
    (void)yo; (void)n;
    size_t cuanto;
    const char *que = JS_ToCString(c, a[0]), *s = JS_ToCStringLen(c, &cuanto, a[1]);
    if (que && s) {
        char cabeza[40];
        mandar(cabeza, snprintf(cabeza, sizeof cabeza, "%c %zu\n", que[0], cuanto));
        mandar(s, cuanto);
    }
    JS_FreeCString(c, que); JS_FreeCString(c, s);
    return JS_UNDEFINED;
}
static JSValue ahora(JSContext *c, JSValueConst yo, int n, JSValueConst *a) {
    (void)yo; (void)n; (void)a;
    return JS_NewFloat64(c, reloj(CLOCK_MONOTONIC));
}
static void olvidar(void) {  // un error de la página no frena lo demás
    JSValue e = JS_GetException(ctx);
    if (getenv("TUTUFIND_ERRORES")) {
        const char *s = JS_ToCString(ctx, e);
        if (s) dprintf(2, "%s\n", s);
        JS_FreeCString(ctx, s);
    }
    JS_FreeValue(ctx, e);
}
static bool pendientes(void) {  // las promesas; dice si hubo alguna
    JSContext *c;
    int k, cuantas = 0;
    for (; (k = JS_ExecutePendingJob(rt, &c)); cuantas++) if (k < 0) olvidar();
    return cuantas;
}
static JSValue correr(JSContext *c, JSValueConst yo, int n, JSValueConst *a) {
    (void)yo; (void)n;
    size_t cuanto;
    const char *s = JS_ToCStringLen(c, &cuanto, a[0]), *nombre = JS_ToCString(c, a[1]);
    if (s && nombre) {
        JSValue v = JS_Eval(c, s, cuanto, nombre, JS_ToBool(c, a[2]) ? JS_EVAL_TYPE_MODULE : JS_EVAL_TYPE_GLOBAL);
        if (JS_IsException(v)) olvidar();
        JS_FreeValue(c, v);
    }
    JS_FreeCString(c, s); JS_FreeCString(c, nombre);
    return JS_UNDEFINED;
}

int main(void) {
    tzset();
    // Se lee /etc/localtime antes de encerrarse. La memoria: la de los guiones, los mensajes y la pila.
    encerrar(MEMORIA + (256u << 20), 600);
    rt = JS_NewRuntime();
    ctx = rt ? JS_NewContext(rt) : 0;
    if (!ctx) return 1;
    JS_SetMemoryLimit(rt, MEMORIA);
    JS_SetMaxStackSize(rt, 1 << 20);
    JS_SetInterruptHandler(rt, cortar, 0);
    empezar();
    JSValue g = JS_GetGlobalObject(ctx);
    JS_SetPropertyStr(ctx, g, "__decir", JS_NewCFunction(ctx, decir, "decir", 2));
    JS_SetPropertyStr(ctx, g, "__correr", JS_NewCFunction(ctx, correr, "correr", 3));
    JS_SetPropertyStr(ctx, g, "__ahora", JS_NewCFunction(ctx, ahora, "ahora", 0));
    JSValue yo = JS_Eval(ctx, dom, dom_fin - dom, "dom.js", JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(yo)) { olvidar(); return 1; }
    JSValue oir = JS_GetPropertyStr(ctx, yo, "oir"), tic = JS_GetPropertyStr(ctx, yo, "tic");

    char *b = 0;
    size_t n = 0, cabe = 0;
    for (;;) {
        char *fin;
        size_t largo;
        while (n && (fin = memchr(b, '\n', n)) && (largo = strtoul(b + 1, 0, 10)) <= n - (fin + 1 - b)) {
            JSValue a[2] = {JS_NewStringLen(ctx, b, 1), JS_NewStringLen(ctx, fin + 1, largo)};
            empezar();
            JSValue v = JS_Call(ctx, oir, yo, 2, a);
            if (JS_IsException(v)) olvidar();
            JS_FreeValue(ctx, v); JS_FreeValue(ctx, a[0]); JS_FreeValue(ctx, a[1]);
            pendientes();
            n -= fin + 1 + largo - b;
            memmove(b, fin + 1 + largo, n);
        }
        empezar();
        JSValue v = JS_Call(ctx, tic, yo, 0, 0);
        int espera = 1000;
        if (JS_IsException(v)) olvidar(); else JS_ToInt32(ctx, &espera, v);
        JS_FreeValue(ctx, v);
        if (pendientes()) espera = 0;  // pudieron cambiar la página
        struct pollfd p = {0, POLLIN, 0};
        if (poll(&p, 1, espera) <= 0) continue;
        if (cabe - n < 65536 && !(b = realloc(b, cabe = cabe * 2 + 131072))) return 1;
        ssize_t k = read(0, b + n, cabe - n - 1);
        if (k <= 0) return 0;
        n += k;
    }
}
