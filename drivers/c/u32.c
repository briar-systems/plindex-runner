#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifdef INTEROP
extern uint64_t KERNEL(const uint32_t *, size_t);
#else
#include "impl.c"
#endif

enum { max_count = 256, max_width = 65536 };

struct row {
    const uint32_t *values;
    size_t length;
};

/* keep the batch boundary opaque, not the kernel */
__attribute__((noinline, noipa))
void pli_batch(const struct row *rows, size_t count, uint64_t *results)
{
    for (size_t i = 0; i < count; ++i)
        results[i] = KERNEL(rows[i].values, rows[i].length);
}

static _Noreturn void fail(const char *message)
{
    fprintf(stderr, "u32: %s\n", message);
    exit(EXIT_FAILURE);
}

static void read_words(uint32_t *words, size_t count)
{
    /* Linux x86-64 has the wire byte order */
    if (fread(words, sizeof(*words), count, stdin) != count)
        fail("cannot read input");
}

static uint64_t now_ns(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0)
        fail("clock_gettime failed");
    return (uint64_t)t.tv_sec * UINT64_C(1000000000) + (uint64_t)t.tv_nsec;
}

static void perf_command(int control, int ack, const char *command)
{
    size_t length = strlen(command);
    /* perf writes a single acknowledgement including the trailing NUL */
    char reply[sizeof("ack\n")];
    if (write(control, command, length) != (ssize_t)length ||
        read(ack, reply, sizeof(reply)) != (ssize_t)sizeof(reply) ||
        memcmp(reply, "ack\n", sizeof(reply)) != 0)
        fail("perf control failed");
}

int main(int argc, char **argv)
{
    if (argc != 2)
        fail("expected one mode");
    int sample = strcmp(argv[1], "sample") == 0;
    int counters = strcmp(argv[1], "counters") == 0;
    if (!sample && !counters && strcmp(argv[1], "verify") && strcmp(argv[1], "end-to-end"))
        fail("unknown mode");

    uint32_t count, width, lengths[max_count];
    read_words(&count, 1);
    read_words(&width, 1);
    if (!count || count > max_count || !width || width > max_width)
        fail("invalid dimensions");
    read_words(lengths, count);

    size_t bytes = count * width * sizeof(uint32_t);
    uint32_t *values = malloc(bytes);
    uint32_t *original = malloc(bytes);
    if (!values || !original)
        fail("cannot allocate input");
    read_words(values, count * width);
    if (getchar() != EOF || ferror(stdin))
        fail("expected end of input");
    memcpy(original, values, bytes);

    struct row rows[max_count];
    for (size_t i = 0; i < count; ++i) {
        if (lengths[i] > width)
            fail("invalid row length");
        rows[i] = (struct row){values + i * width, lengths[i]};
        for (size_t j = lengths[i]; j < width; ++j) {
            if (rows[i].values[j] != 0)
                fail("nonzero padding");
        }
    }

    uint64_t warmup[max_count], results[max_count], elapsed = 0;
    if (sample || counters) {
        pli_batch(rows, count, warmup);
        if (memcmp(values, original, bytes) != 0)
            fail("kernel modified input during warmup");
    }

    if (sample) {
        uint64_t start = now_ns();
        pli_batch(rows, count, results);
        uint64_t end = now_ns();
        if (end <= start)
            fail("nonpositive elapsed time");
        elapsed = end - start;
    } else if (counters) {
        int control = open("control", O_RDWR);
        int ack = open("ack", O_RDWR);
        if (control < 0 || ack < 0)
            fail("cannot open perf FIFOs");
        perf_command(control, ack, "enable\n");
        pli_batch(rows, count, results);
        perf_command(control, ack, "disable\n");
        close(control);
        close(ack);
    } else {
        pli_batch(rows, count, results);
    }

    if (memcmp(values, original, bytes) != 0)
        fail("kernel modified input");
    if ((sample || counters) && memcmp(warmup, results, count * sizeof(*results)) != 0)
        fail("warmup results differ");
    free(original);
    free(values);

    for (size_t i = 0; i < count; ++i) {
        if (printf("%" PRIu64 "\n", results[i]) < 0)
            fail("cannot write result");
    }
    if (fflush(stdout) == EOF)
        fail("cannot flush results");
    if (sample && fprintf(stderr, "%" PRIu64 "\n", elapsed) < 0)
        return EXIT_FAILURE;
    return 0;
}
