// Lo que lee contenido ajeno (imágenes, JavaScript) corre en un proceso aparte que, desde acá, solo puede leer su
// entrada, escribir su salida, pedir memoria y mirar la hora: ni archivos, ni red, ni procesos.

#include <errno.h>
#include <linux/audit.h>
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <stddef.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/syscall.h>

static void encerrar(size_t memoria, int segundos_de_cpu) {
#define DE(campo) BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, campo))
#define VALE(n) BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, __NR_##n, 0, 1), BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ALLOW)
#define NO BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ERRNO | EPERM)
    struct sock_filter reglas[] = {
        DE(arch), BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, AUDIT_ARCH_X86_64, 1, 0), BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_KILL_PROCESS),
        DE(nr), VALE(read), VALE(readv), VALE(write), VALE(writev), VALE(poll), VALE(brk), VALE(munmap), VALE(mremap), VALE(madvise),
        VALE(futex), VALE(clock_gettime), VALE(gettimeofday), VALE(getrandom), VALE(rt_sigreturn), VALE(exit), VALE(exit_group),
        BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, __NR_mmap, 2, 0), BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, __NR_mprotect, 1, 0), NO,
        DE(args[2]), BPF_JUMP(BPF_JMP | BPF_JSET | BPF_K, PROT_EXEC, 0, 1), NO,  // nada de memoria que se pueda ejecutar
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ALLOW),
    };
    struct sock_fprog filtro = {sizeof reglas / sizeof *reglas, reglas};
    if (setrlimit(RLIMIT_AS, &(struct rlimit){memoria, memoria}) || setrlimit(RLIMIT_CPU, &(struct rlimit){segundos_de_cpu, segundos_de_cpu}) ||
        setrlimit(RLIMIT_CORE, &(struct rlimit){0, 0}) || prctl(PR_SET_DUMPABLE, 0) || prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) ||
        prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &filtro))
        _Exit(1);  // sin encierro no se abre nada ajeno
}
