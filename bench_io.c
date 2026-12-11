/* bench_io.c - compare file-copy performance: read/write, fread/fwrite, mmap, sendfile
 * Usage: ./bench_io [trials] [bufsize]   Output: CSV on stdout (method,size_mb,trial,seconds) */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <sys/mman.h>
#include <sys/sendfile.h>
#include <sys/stat.h>

static size_t BUF = 4096;

static double now(void) {
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}
static void die(const char *m) { perror(m); exit(1); }

static void make_file(const char *path, size_t bytes) {
    FILE *f = fopen(path, "wb"); if (!f) die("make_file");
    char *b = malloc(1 << 20); for (int i = 0; i < (1 << 20); i++) b[i] = rand();
    for (size_t w = 0; w < bytes; w += 1 << 20) fwrite(b, 1, 1 << 20, f);
    fclose(f); free(b);
}
static void copy_rw(const char *s, const char *d, size_t n) {
    int in = open(s, O_RDONLY), out = open(d, O_WRONLY|O_CREAT|O_TRUNC, 0644);
    if (in < 0 || out < 0) die("open");
    char *b = malloc(BUF); ssize_t r;
    while ((r = read(in, b, BUF)) > 0) if (write(out, b, r) != r) die("write");
    free(b); close(in); close(out);
}
static void copy_stdio(const char *s, const char *d, size_t n) {
    FILE *in = fopen(s, "rb"), *out = fopen(d, "wb"); if (!in || !out) die("fopen");
    char *b = malloc(BUF); size_t r;
    while ((r = fread(b, 1, BUF, in)) > 0) fwrite(b, 1, r, out);
    free(b); fclose(in); fclose(out);
}
static void copy_mmap(const char *s, const char *d, size_t n) {
    int in = open(s, O_RDONLY), out = open(d, O_RDWR|O_CREAT|O_TRUNC, 0644);
    if (in < 0 || out < 0) die("open");
    if (ftruncate(out, n) != 0) die("ftruncate");
    void *a = mmap(NULL, n, PROT_READ, MAP_PRIVATE, in, 0);
    void *b = mmap(NULL, n, PROT_WRITE, MAP_SHARED, out, 0);
    if (a == MAP_FAILED || b == MAP_FAILED) die("mmap");
    memcpy(b, a, n); msync(b, n, MS_SYNC);
    munmap(a, n); munmap(b, n); close(in); close(out);
}
static void copy_sendfile(const char *s, const char *d, size_t n) {
    int in = open(s, O_RDONLY), out = open(d, O_WRONLY|O_CREAT|O_TRUNC, 0644);
    if (in < 0 || out < 0) die("open");
    off_t off = 0; size_t left = n;
    while (left > 0) { ssize_t r = sendfile(out, in, &off, left); if (r <= 0) die("sendfile"); left -= r; }
    close(in); close(out);
}

int main(int argc, char **argv) {
    int trials = argc > 1 ? atoi(argv[1]) : 10;
    if (argc > 2) BUF = atoi(argv[2]);
    size_t sizes_mb[] = {1, 10, 100};
    struct { const char *name; void (*fn)(const char*, const char*, size_t); } m[] = {
        {"read_write", copy_rw}, {"fread_fwrite", copy_stdio}, {"mmap", copy_mmap}, {"sendfile", copy_sendfile}};
    printf("method,size_mb,trial,seconds\n");
    for (int s = 0; s < 3; s++) {
        size_t n = sizes_mb[s] << 20;
        make_file("bench_src.dat", n);
        for (int k = 0; k < 4; k++) {
            m[k].fn("bench_src.dat", "bench_dst.dat", n);   /* warm-up, not recorded */
            for (int t = 1; t <= trials; t++) {
                double t0 = now(); m[k].fn("bench_src.dat", "bench_dst.dat", n); double t1 = now();
                printf("%s,%zu,%d,%.6f\n", m[k].name, sizes_mb[s], t, t1 - t0);
                fflush(stdout);
            }
        }
        unlink("bench_src.dat"); unlink("bench_dst.dat");
    }
    return 0;
}
