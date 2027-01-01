#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

extern uint64_t KERNEL(const uint32_t *, size_t);

#define KERNEL_ID_(name) ID_##name
#define KERNEL_ID(name) KERNEL_ID_(name)
enum {
    ID_sum_u32,
    ID_count_nonzero_u32,
    ID_linear_search_zero_u32,
    kernel = KERNEL_ID(KERNEL)
};

enum { elements = 65536, calls = CALLS };

static _Noreturn void fail(const char *message)
{
    fprintf(stderr, "u32: %s\n", message);
    exit(EXIT_FAILURE);
}

static uint64_t reference(const uint32_t *values, size_t n)
{
    /* work backwards so the oracle does not depend on early exit */
    uint64_t result = kernel == ID_sum_u32 ? 0 : n;
    while (n > 0) {
        uint32_t value = values[--n];
        if (kernel == ID_sum_u32)
            result += value;
        else if (kernel == ID_count_nonzero_u32)
            result -= value == 0;
        else if (value == 0)
            result = n;
    }
    return result;
}

static void check_call(uint32_t *values, const uint32_t *original, size_t n, uint64_t expected)
{
    uint64_t result = KERNEL(values, n);
    if (memcmp(values, original, n * sizeof(*values)) != 0)
        fail("kernel modified input");
    if (result != expected)
        fail("incorrect kernel result");
}

static int next_token(void)
{
    int c;
    do {
        c = getchar();
    } while (isspace(c));
    if (ferror(stdin))
        fail("cannot read fixtures");
    return c;
}

static uint64_t decimal(uint64_t limit)
{
    int c = next_token();
    if (!isdigit(c))
        fail("expected unsigned decimal integer");

    uint64_t value = 0;
    do {
        unsigned digit = (unsigned)(c - '0');
        if (value > (limit - digit) / 10)
            fail("integer out of range");
        value = value * 10 + digit;
        c = getchar();
    } while (isdigit(c));
    if (ferror(stdin))
        fail("cannot read fixtures");
    if (c != EOF && !isspace(c))
        fail("invalid decimal separator");
    return value;
}

static void verify_fixtures(void)
{
    uint64_t count = decimal(UINT64_MAX);
    if (count == 0)
        fail("no fixtures");

    for (uint64_t i = 0; i < count; ++i) {
        size_t n = decimal(UINT32_MAX);
        /* keep a valid, aligned pointer even for an empty Rust slice */
        size_t capacity = n ? n : 1;
        uint32_t *values = malloc(2 * capacity * sizeof(*values));
        if (!values)
            fail("cannot allocate fixture");
        uint32_t *original = values + capacity;
        for (size_t j = 0; j < n; ++j)
            original[j] = (uint32_t)decimal(UINT32_MAX);
        uint64_t expected = decimal(UINT64_MAX);
        if (expected != reference(original, n))
            fail("fixture disagrees with reference");

        memcpy(values, original, n * sizeof(*values));
        check_call(values, original, n, expected);
        free(values);
    }
    if (next_token() != EOF)
        fail("trailing fixture data");
}

static void generate(uint32_t *values)
{
    /* one SplitMix64 output per element */
    uint64_t state = UINT64_C(0x0123456789abcdef);
    for (size_t i = 0; i < elements; ++i) {
        state += UINT64_C(0x9e3779b97f4a7c15);
        uint64_t x = state;
        x = (x ^ (x >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
        x = (x ^ (x >> 27)) * UINT64_C(0x94d049bb133111eb);
        x ^= x >> 31;

        uint32_t value = (uint32_t)(x >> 32);
        if (kernel == ID_count_nonzero_u32 && (x & 1) == 0)
            value = 0;
        if (kernel == ID_linear_search_zero_u32 && value == 0)
            value = 1;
        values[i] = value;
    }
    if (kernel == ID_linear_search_zero_u32)
        values[elements - 1] = 0;
}

static uint64_t now_ns(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0)
        fail("clock_gettime failed");
    return (uint64_t)t.tv_sec * UINT64_C(1000000000) + (uint64_t)t.tv_nsec;
}

static uint64_t sample(uint32_t *values, const uint32_t *original, uint64_t expected)
{
    check_call(values, original, elements, expected); /* warm-up */

    /* consume each opaque external call's result outside the timed interval */
    uint64_t results[calls];
    uint64_t start = now_ns();
    for (size_t i = 0; i < calls; ++i)
        results[i] = KERNEL(values, elements);
    uint64_t end = now_ns();

    if (end <= start)
        fail("nonpositive elapsed time");
    if (memcmp(values, original, elements * sizeof(*values)) != 0)
        fail("kernel modified input during batch");
    for (size_t i = 0; i < calls; ++i) {
        if (results[i] != expected)
            fail("incorrect result during batch");
    }
    return end - start;
}

int main(int argc, char **argv)
{
    if (argc != 2 || (strcmp(argv[1], "verify") && strcmp(argv[1], "sample"))) {
        fputs("usage: binary verify|sample\n", stderr);
        return 2;
    }
    int verify = strcmp(argv[1], "verify") == 0;
    if (verify)
        verify_fixtures();

    static uint32_t original[elements], values[elements];
    generate(original);
    uint64_t expected = reference(original, elements);
    memcpy(values, original, sizeof(values));
    check_call(values, original, elements, expected);

    int written;
    if (verify)
        written = puts("ok");
    else
        written = printf("%" PRIu64 "\n", sample(values, original, expected));
    if (written < 0 || fflush(stdout) == EOF)
        fail("cannot write result");
    return 0;
}
