/* Standalone arm64 macOS guest benchmark for HV_HOT_LOOPS.
   Use the same binary for both settings. No Henge APIs or timing hooks. */
#include <mach/mach_time.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Deliberate register assignments. Both RGB loops perform the same three
   indexed reads and three packed writes. Only one uses reserved registers. */
typedef void (*Loop)(const uint8_t *, uint8_t *, size_t);
extern void rgb(const uint8_t *, uint8_t *, size_t);
extern void control(const uint8_t *, uint8_t *, size_t);
extern void copy_bytes(const uint8_t *, uint8_t *, size_t);
extern void copy_tails(const uint8_t *, uint8_t *, size_t);
#define RGB(name, dest, count) \
    ".p2align 5\n_" #name ":\n" \
    "mov " dest ", x1\nmov " count ", w2\n" \
    "mov x9, #0\nmov x10, #2\nmov x11, #1\nmov x13, #4\n" \
    "1: ldrb w16, [x0, x10]\nldrb w17, [x0, x11]\nldrb w8, [x0, x9]\n" \
    "strb w16, [" dest "]\nstrb w17, [" dest ", #1]\nstrb w8, [" dest ", #2]\n" \
    "add x0, x0, x13\nadd " dest ", " dest ", #3\n" \
    "sub " count ", " count ", #1\ncmp " count ", #0\nb.gt 1b\nret\n"
__asm__(".text\n"
    RGB(rgb, "x6", "w15")
    RGB(control, "x4", "w5")
    ".p2align 5\n_copy_bytes:\n"
    "1: ldrb w6, [x0], #1\nstrb w6, [x1], #1\nsubs x2, x2, #1\nb.ne 1b\nret\n"
    /* Repeat counts 1 through 7, as seen in the guest's short tails.
       One cycle copies exactly 28 bytes. */
    ".p2align 5\n_copy_tails:\n"
    "mov x3, #1\nmov x5, #1\n1: mov x4, x3\n"
    "2: ldrb w6, [x0], #1\nstrb w6, [x1], #1\nsubs x4, x4, #1\nb.ne 2b\n"
    "sub x2, x2, x3\nadd x3, x3, #1\ncmp x3, #8\ncsel x3, x3, x5, lo\ncbnz x2, 1b\nret\n");

static double ms(void) {
    static mach_timebase_info_data_t tb;
    if (!tb.denom) mach_timebase_info(&tb);
    return mach_absolute_time() * (double)tb.numer / tb.denom / 1e6;
}

static int compare(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

int main(void) {
    enum { pixels = 1024 * 1024, bytes = pixels * 4, rounds = 5 };
    uint8_t *in = aligned_alloc(16384, bytes * 3);
    if (!in) return 1;
    uint8_t *out = in + bytes, *expected = in + bytes * 2;
    uint32_t seed = 913;
    for (size_t i = 0; i < bytes; i++) {
        seed = seed * 1664525u + 1013904223u;
        in[i] = seed >> 24;
    }
    for (size_t i = 0; i < pixels; i++)
        for (size_t c = 0; c < 3; c++) expected[3 * i + c] = in[4 * i + 2 - c];
    const struct { const char *name; Loop fn; int passes, n, length; const uint8_t *want; } cases[] = {
        {"RGB", rgb, 12, pixels, pixels * 3, expected},
        {"Control", control, 12, pixels, pixels * 3, expected},
        {"Copy", copy_bytes, 6, bytes, bytes, in},
        {"Tails", copy_tails, 6, bytes / 28 * 28, bytes / 28 * 28, in}
    };
    enum { count = sizeof cases / sizeof *cases };
    double times[count][rounds];
    puts("Henge hot loops | median of 5 runs | lower is faster");
    for (int r = -1; r < rounds; r++) {
        for (int i = 0; i < count; i++) {
            int k = r % 2 ? count - 1 - i : i;
            memset(out, 0, bytes);
            double start = ms();
            for (int j = 0; j < cases[k].passes; j++) cases[k].fn(in, out, cases[k].n);
            double elapsed = ms() - start;
            if (memcmp(out, cases[k].want, cases[k].length)) {
                fprintf(stderr, "%s output mismatch on round %d\n", cases[k].name, r);
                free(in);
                return 1;
            }
            if (r >= 0) times[k][r] = elapsed;
        }
    }
    for (int k = 0; k < count; k++) {
        qsort(times[k], rounds, sizeof(double), compare);
        printf("%-8s %8.2f ms\n", cases[k].name, times[k][rounds / 2]);
    }
    puts("PASS | all outputs match");
    free(in);
    return 0;
}
