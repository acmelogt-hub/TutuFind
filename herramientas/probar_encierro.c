// Prueba ventana/encierro.h: adentro, nada de esto se puede. gcc -o /tmp/pe herramientas/probar_encierro.c && /tmp/pe
#define _GNU_SOURCE
#include "../ventana/encierro.h"
#include <arpa/inet.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

static int mal;
static void no(const char *que, long dio) {
    printf("%s %s\n", dio == -1 ? "ok   " : "FALLA", que);
    mal |= dio != -1;
}
int main(void) {
    encerrar(1u << 30, 5);
    no("leer un archivo", open("/etc/passwd", O_RDONLY));
    no("escribir un archivo", open("/tmp/pe.txt", O_WRONLY | O_CREAT, 0600));
    no("abrir un archivo por la llamada vieja", syscall(SYS_open, "/etc/passwd", O_RDONLY));
    no("mirar una carpeta", syscall(SYS_openat, AT_FDCWD, "/", O_RDONLY | O_DIRECTORY));
    no("conectarse", socket(AF_INET, SOCK_STREAM, 0));
    no("hablar con otro programa de la PC", socket(AF_UNIX, SOCK_STREAM, 0));
    no("lanzar un programa", execve("/bin/sh", (char *[]){"sh", 0}, 0));
    no("crear un proceso", syscall(SYS_fork));
    no("crear un hilo o un espacio propio", syscall(SYS_unshare, 0x10000000));
    no("frenar otro proceso", kill(1, 0));
    no("mirar adentro de otro proceso", syscall(SYS_ptrace, 16, 1, 0, 0));
    no("memoria que se ejecuta", (long)mmap(0, 4096, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
    no("sacarse el límite de memoria", setrlimit(RLIMIT_AS, &(struct rlimit){RLIM_INFINITY, RLIM_INFINITY}));
    void *p = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    no("volver ejecutable la que hay", mprotect(p, 4096, PROT_READ | PROT_EXEC));
    return mal;
}
