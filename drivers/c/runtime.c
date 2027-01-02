#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { max_count = 256, max_width = 65536, guard = 16 };

struct row {
    const Element *values;
    size_t length;
    uint8_t *out;
};

void pli_batch(const struct row *rows, size_t count, uint64_t *results);

static _Noreturn void fail(const char *message)
{
    fprintf(stderr, "driver: %s\n", message);
    exit(EXIT_FAILURE);
}

static void read_exact(FILE *file, void *data, size_t bytes)
{
    if (fread(data, 1, bytes, file) != bytes)
        fail("cannot read data");
}

static void expect_eof(FILE *file)
{
    if (fgetc(file) != EOF || ferror(file))
        fail("expected end of file");
}

static void send_event(FILE *events, FILE *replies, int event)
{
    if (fputc(event, events) == EOF || fflush(events) == EOF || fgetc(replies) != 'G')
        fail("event exchange failed");
}

int main(int argc, char **argv)
{
    if (argc != 2)
        fail("expected one mode");
    if (strcmp(argv[1], "resolution") == 0)
        return printf("%ld\n", resolution_ns()) < 0 || fflush(stdout) == EOF;
    if (strcmp(argv[1], "clock") == 0) {
        for (size_t i = 0; i < 1024; ++i) {
            uint64_t start = now_ns();
            uint64_t end = now_ns();
            if (end < start || printf("%" PRIu64 "\n", end - start) < 0)
                fail("clock probe failed");
        }
        return fflush(stdout) == EOF;
    }
    int sample = strcmp(argv[1], "sample") == 0;
    int counters = strcmp(argv[1], "counters") == 0;
    int control = strcmp(argv[1], "control") == 0;
    int warm = sample || counters || control;
    if (!warm && strcmp(argv[1], "verify") && strcmp(argv[1], "end-to-end"))
        fail("unknown mode");

    /* the host and wire are both little-endian */
    uint32_t count, width, lengths[max_count];
    read_exact(stdin, &count, sizeof(count));
    read_exact(stdin, &width, sizeof(width));
    if (!count || count > max_count || !width || width > max_width)
        fail("invalid dimensions");
    read_exact(stdin, lengths, count * sizeof(*lengths));

    size_t bytes = count * width * sizeof(Element);
    Element *values = malloc(bytes);
    Element *original = malloc(bytes);
    if (!values || !original)
        fail("cannot allocate input");
    read_exact(stdin, values, bytes);
    expect_eof(stdin);
    memcpy(original, values, bytes);

    size_t stride = width + 2 * guard;
    size_t payload_bytes = count * stride;
    uint8_t *payload = NULL, *expected = NULL;
    if (OUTPUT) {
        payload = malloc(payload_bytes);
        expected = malloc(payload_bytes);
        if (!payload || !expected)
            fail("cannot allocate payload");
        FILE *file = fopen("payload.expected", "rb");
        if (!file)
            fail("cannot open payload.expected");
        read_exact(file, expected, payload_bytes);
        expect_eof(file);
        if (fclose(file) != 0)
            fail("cannot close payload.expected");
    }

    struct row rows[max_count];
    for (size_t i = 0; i < count; ++i) {
        if (lengths[i] > width)
            fail("invalid row length");
        rows[i] = (struct row){values + i * width, lengths[i],
                              OUTPUT ? payload + i * stride + guard : NULL};
        for (size_t j = lengths[i]; j < width; ++j) {
            if (rows[i].values[j] != 0)
                fail("nonzero padding");
        }
    }

    uint64_t warmup[max_count], results[max_count], elapsed = 0;
    int passes = warm ? 2 : 1;
    for (int pass = 0; pass < passes; ++pass) {
        if (OUTPUT) {
            memset(payload, 0xA5, payload_bytes);
            for (size_t i = 0; i < count; ++i)
                memset(rows[i].out, 0, rows[i].length);
        }

        if (warm && pass == 0) {
            pli_batch(rows, count, warmup);
        } else if (sample) {
            uint64_t start = now_ns();
            pli_batch(rows, count, results);
            uint64_t end = now_ns();
            if (end <= start)
                fail("nonpositive elapsed time");
            elapsed = end - start;
        } else if (counters || control) {
            FILE *events = fopen("events", "wb");
            FILE *replies = fopen("replies", "rb");
            if (!events || !replies)
                fail("cannot open events or replies");
            send_event(events, replies, 'R');
            if (!control)
                pli_batch(rows, count, results);
            send_event(events, replies, 'D');
            if (fclose(events) != 0 || fclose(replies) != 0)
                fail("cannot close events or replies");
            if (control)
                break;
        } else {
            pli_batch(rows, count, results);
        }

        if (memcmp(values, original, bytes) != 0)
            fail("batch modified input");
        if (OUTPUT && memcmp(payload, expected, payload_bytes) != 0)
            fail("output differs from payload.expected");
    }
    if (warm && !control && memcmp(warmup, results, count * sizeof(*results)) != 0)
        fail("warmup results differ");
    free(expected);
    free(payload);
    free(original);
    free(values);

    const uint64_t *answers = control ? warmup : results;
    for (size_t i = 0; i < count; ++i) {
        if (printf("%" PRIu64 "\n", answers[i]) < 0)
            fail("cannot write result");
    }
    if (fflush(stdout) == EOF)
        fail("cannot flush results");
    if (sample && fprintf(stderr, "%" PRIu64 "\n", elapsed) < 0)
        return EXIT_FAILURE;
    return 0;
}
