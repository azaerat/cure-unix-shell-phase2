/* bench_proc.c - compare process creation: fork+exec, vfork+exec, posix_spawn
 * Parent memory footprint is grown before timing.
 * Usage: ./bench_proc [trials]   Output: CSV (method,parent_mb,trial,seconds) */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <spawn.h>
#include <time.h>
#include <sys/wait.h>

extern char **environ;
static const char *PROG = "/bin/true";

static double now(void) {
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}
static void run_fork(void) {
    pid_t p = fork();
    if (p == 0) { char *a[] = {(char*)PROG, NULL}; execv(PROG, a); _exit(127); }
    waitpid(p, NULL, 0);
}
static void run_vfork(void) {
    pid_t p = vfork();
    if (p == 0) { char *a[] = {(char*)PROG, NULL}; execv(PROG, a); _exit(127); }
    waitpid(p, NULL, 0);
}
static void run_spawn(void) {
    pid_t p; char *a[] = {(char*)PROG, NULL};
    if (posix_spawn(&p, PROG, NULL, NULL, a, environ) != 0) { perror("posix_spawn"); exit(1); }
    waitpid(p, NULL, 0);
}

int main(int argc, char **argv) {
    int trials = argc > 1 ? atoi(argv[1]) : 200;
    size_t mbs[] = {1, 64, 256, 512};
    struct { const char *name; void (*fn)(void); } m[] = {
        {"fork_exec", run_fork}, {"vfork_exec", run_vfork}, {"posix_spawn", run_spawn}};
    printf("method,parent_mb,trial,seconds\n");
    for (int s = 0; s < 4; s++) {
        char *mem = malloc(mbs[s] << 20);
        if (!mem) { fprintf(stderr, "skip %zu MB (malloc failed)\n", mbs[s]); continue; }
        memset(mem, 1, mbs[s] << 20);              /* touch pages so they really count */
        for (int k = 0; k < 3; k++) {
            m[k].fn();                              /* warm-up */
            for (int t = 1; t <= trials; t++) {
                double t0 = now(); m[k].fn(); double t1 = now();
                printf("%s,%zu,%d,%.6f\n", m[k].name, mbs[s], t, t1 - t0);
            }
        }
        free(mem);
    }
    return 0;
}
