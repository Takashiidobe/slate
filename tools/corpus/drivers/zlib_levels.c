#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "zlib.h"

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

#define CHUNK 4096
#define OUT_CHUNK 1024

struct config {
    int level;
    int strategy;
    int window_bits;
    int mem_level;
};

static const struct config configs[] = {
    {0, Z_DEFAULT_STRATEGY, 15, 8},
    {1, Z_DEFAULT_STRATEGY, 15, 8},
    {2, Z_DEFAULT_STRATEGY, 15, 8},
    {4, Z_DEFAULT_STRATEGY, 15, 8},
    {6, Z_DEFAULT_STRATEGY, 15, 8},
    {9, Z_DEFAULT_STRATEGY, 15, 8},
    {6, Z_FILTERED, 15, 8},
    {6, Z_HUFFMAN_ONLY, 15, 8},
    {6, Z_RLE, 15, 8},
    {6, Z_FIXED, 15, 8},
    {9, Z_FILTERED, 15, 8},
    {6, Z_DEFAULT_STRATEGY, -15, 8},
    {6, Z_DEFAULT_STRATEGY, 9, 8},
    {6, Z_DEFAULT_STRATEGY, 15, 1},
    {9, Z_DEFAULT_STRATEGY, 10, 9},
    {1, Z_RLE, -9, 2},
};

static unsigned char *read_all(size_t *length) {
    size_t capacity = 1 << 16;
    size_t used = 0;
    unsigned char *data = malloc(capacity);
    size_t got;
    if (data == NULL)
        return NULL;
    while ((got = fread(data + used, 1, capacity - used, stdin)) > 0) {
        used += got;
        if (used == capacity) {
            unsigned char *grown = realloc(data, capacity * 2);
            if (grown == NULL) {
                free(data);
                return NULL;
            }
            data = grown;
            capacity *= 2;
        }
    }
    *length = used;
    return data;
}

static int append(unsigned char **buffer, size_t *used, size_t *capacity, const unsigned char *data, size_t length) {
    if (length == 0)
        return 1;
    if (*used + length > *capacity) {
        size_t wanted = *capacity ? *capacity : OUT_CHUNK;
        unsigned char *grown;
        while (wanted < *used + length)
            wanted *= 2;
        grown = realloc(*buffer, wanted);
        if (grown == NULL)
            return 0;
        *buffer = grown;
        *capacity = wanted;
    }
    memcpy(*buffer + *used, data, length);
    *used += length;
    return 1;
}

static int compress_with(const struct config *config, const unsigned char *input, size_t length,
                         unsigned char **output, size_t *output_length) {
    z_stream stream;
    unsigned char out[OUT_CHUNK];
    size_t offset = 0;
    size_t capacity = 0;
    int status;
    memset(&stream, 0, sizeof stream);
    *output = NULL;
    *output_length = 0;
    if (deflateInit2(&stream, config->level, Z_DEFLATED, config->window_bits, config->mem_level,
                     config->strategy) != Z_OK)
        return 0;
    do {
        size_t take = length - offset < CHUNK ? length - offset : CHUNK;
        int flush = offset + take == length ? Z_FINISH : Z_NO_FLUSH;
        stream.next_in = (unsigned char *)input + offset;
        stream.avail_in = (unsigned)take;
        offset += take;
        do {
            stream.next_out = out;
            stream.avail_out = OUT_CHUNK;
            status = deflate(&stream, flush);
            if (status == Z_STREAM_ERROR) {
                deflateEnd(&stream);
                return 0;
            }
            if (!append(output, output_length, &capacity, out, OUT_CHUNK - stream.avail_out)) {
                deflateEnd(&stream);
                return 0;
            }
        } while (stream.avail_out == 0);
    } while (offset < length || status != Z_STREAM_END);
    deflateEnd(&stream);
    return 1;
}

static int inflate_with(const struct config *config, const unsigned char *input, size_t length,
                        unsigned char **output, size_t *output_length) {
    z_stream stream;
    unsigned char out[OUT_CHUNK];
    size_t capacity = 0;
    int status;
    memset(&stream, 0, sizeof stream);
    *output = NULL;
    *output_length = 0;
    if (inflateInit2(&stream, config->window_bits) != Z_OK)
        return 0;
    stream.next_in = (unsigned char *)input;
    stream.avail_in = (unsigned)length;
    do {
        stream.next_out = out;
        stream.avail_out = OUT_CHUNK;
        status = inflate(&stream, Z_NO_FLUSH);
        if (status != Z_OK && status != Z_STREAM_END) {
            inflateEnd(&stream);
            return 0;
        }
        if (!append(output, output_length, &capacity, out, OUT_CHUNK - stream.avail_out)) {
            inflateEnd(&stream);
            return 0;
        }
    } while (status != Z_STREAM_END);
    inflateEnd(&stream);
    return 1;
}

int main(void) {
    size_t length;
    unsigned char *input;
    size_t index;
    int failed = 0;
#if defined(_WIN32)
    _setmode(_fileno(stdin), _O_BINARY);
#endif
    input = read_all(&length);
    if (input == NULL)
        return 2;
    for (index = 0; index < sizeof configs / sizeof configs[0]; index++) {
        const struct config *config = &configs[index];
        unsigned char *compressed;
        unsigned char *restored;
        size_t compressed_length;
        size_t restored_length;
        int round_trip;
        if (!compress_with(config, input, length, &compressed, &compressed_length)) {
            printf("level=%d strategy=%d bits=%d mem=%d: deflate failed\n", config->level, config->strategy,
                   config->window_bits, config->mem_level);
            failed = 1;
            continue;
        }
        round_trip = inflate_with(config, compressed, compressed_length, &restored, &restored_length) &&
                     restored_length == length && (length == 0 || memcmp(restored, input, length) == 0);
        printf("level=%d strategy=%d bits=%d mem=%d: %lu bytes adler=%08lx crc=%08lx %s\n", config->level,
               config->strategy, config->window_bits, config->mem_level, (unsigned long)compressed_length,
               adler32(1L, compressed, (uInt)compressed_length), crc32(0L, compressed, (uInt)compressed_length),
               round_trip ? "ok" : "MISMATCH");
        failed |= !round_trip;
        free(compressed);
        free(restored);
    }
    free(input);
    return failed;
}
