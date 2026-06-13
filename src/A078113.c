#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <gmp.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif

#define PROGRAM_NAME "A078113"
#define BACKEND_NAME "gmp"
#define SCHEMA_VERSION 1u
#define DEFAULT_MAX_STEPS 512u
#define MIN_MAX_STEPS 4u
#define MAX_MAX_STEPS 1000000u
/*
 * The six-step tail certificate uses the project-verified bound with constant
 * 10.  The reproducible proof artifact is src/a078113_tail_bound.py; it
 * records the validation line:
 * six_step_tail_bound=OK block_steps=6 constant=10.
 */
#define TAIL_BOUND_CONSTANT 10u
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

typedef enum {
    STATUS_HIT = 0,
    STATUS_MISS = 1,
    STATUS_UNRESOLVED = 2
} status_t;

typedef enum {
    METHOD_NONE = 0,
    METHOD_TWO_CYCLE = 1,
    METHOD_TAIL_BOUND = 2
} cert_method_t;

typedef struct {
    uint64_t n;
    status_t status;
    cert_method_t method;
    unsigned steps;
    unsigned max_bits;
} classification_t;

typedef struct {
    mpz_t w1, w2, w3, p;
    mpz_t w_k_minus_2, w_k_minus_1, w_k, next_w;
    mpz_t left, right, temp, total, tail_inner, high;
    mpz_t floor_high, ceil_low;
} cert_context_t;

typedef struct {
    uint64_t start;
    uint64_t end;
    unsigned max_steps;
    uint64_t hit_count;
    uint64_t miss_count;
    uint64_t unresolved_count;
    unsigned max_observed_steps;
    unsigned max_observed_bits;
    double wall_seconds;
    char completed_at[32];
    char hits_sha256[65];
} segment_summary_t;

typedef struct {
    uint8_t data[64];
    uint32_t datalen;
    uint64_t bitlen;
    uint32_t state[8];
} sha256_ctx_t;

static const uint64_t selftest_hits_1_2000[] = {
    2, 6, 7, 15, 17, 33, 37, 69, 77, 141, 157, 285, 317, 573, 637, 1149, 1277
};

static const uint64_t selftest_post_bfile_hits[] = {
    9437181, 10485757, 18874365, 20971517
};

static const uint64_t selftest_tail_bound_misses[] = {
    3, 5, 9, 11, 12, 18, 19
};

static const uint32_t sha256_k[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

static const char *status_name(status_t status) {
    switch (status) {
    case STATUS_HIT:
        return "HIT";
    case STATUS_MISS:
        return "MISS";
    case STATUS_UNRESOLVED:
        return "UNRESOLVED";
    }
    return "UNKNOWN";
}

static const char *method_name(cert_method_t method) {
    switch (method) {
    case METHOD_NONE:
        return "none";
    case METHOD_TWO_CYCLE:
        return "two_cycle";
    case METHOD_TAIL_BOUND:
        return "tail_bound";
    }
    return "unknown";
}

static bool parse_u64(const char *text, uint64_t *out) {
    const unsigned char first = (const unsigned char)text[0];
    if (first == '\0' || first == '-' || first == '+' || isspace(first)) {
        return false;
    }

    char *end = NULL;
    errno = 0;
    unsigned long long value = strtoull(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0') {
        return false;
    }
    *out = (uint64_t)value;
    return true;
}

static bool parse_steps(const char *text, unsigned *out) {
    uint64_t value;
    if (!parse_u64(text, &value) || value < MIN_MAX_STEPS || value > MAX_MAX_STEPS) {
        return false;
    }
    *out = (unsigned)value;
    return true;
}

static bool file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0;
}

static int ensure_dir(const char *path) {
    if (mkdir(path, 0755) == 0) {
        return 0;
    }
    if (errno == EEXIST) {
        struct stat st;
        if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
            return 0;
        }
    }
    fprintf(stderr, "cannot create output directory %s: %s\n", path, strerror(errno));
    return 1;
}

static int ensure_dir_recursive(const char *path) {
    char tmp[4096];
    int written = snprintf(tmp, sizeof(tmp), "%s", path);
    if (written < 0 || (size_t)written >= sizeof(tmp)) {
        fprintf(stderr, "output directory path too long\n");
        return 1;
    }

    for (char *cursor = tmp + 1; *cursor != '\0'; ++cursor) {
        if (*cursor == '/') {
            *cursor = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
                fprintf(stderr, "cannot create parent directory %s: %s\n", tmp, strerror(errno));
                return 1;
            }
            *cursor = '/';
        }
    }
    return ensure_dir(path);
}

static int flush_and_sync(FILE *fp, const char *path) {
    if (fflush(fp) != 0) {
        fprintf(stderr, "cannot flush %s: %s\n", path, strerror(errno));
        return 1;
    }
    int fd = fileno(fp);
    if (fd < 0) {
        fprintf(stderr, "cannot get fd for %s: %s\n", path, strerror(errno));
        return 1;
    }
    if (fsync(fd) != 0) {
        fprintf(stderr, "cannot fsync %s: %s\n", path, strerror(errno));
        return 1;
    }
    return 0;
}

static int fsync_directory(const char *path) {
    int fd = open(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (fd < 0) {
        fprintf(stderr, "cannot open directory %s for fsync: %s\n", path, strerror(errno));
        return 1;
    }
    int rc = fsync(fd);
    int saved_errno = errno;
    if (close(fd) != 0 && rc == 0) {
        fprintf(stderr, "cannot close directory %s: %s\n", path, strerror(errno));
        return 1;
    }
    if (rc != 0) {
        fprintf(stderr, "cannot fsync directory %s: %s\n", path, strerror(saved_errno));
        return 1;
    }
    return 0;
}

static void unlink_if_exists(const char *path) {
    if (path != NULL && path[0] != '\0' && unlink(path) != 0 && errno != ENOENT) {
        fprintf(stderr, "warning: cannot remove temporary file %s: %s\n", path, strerror(errno));
    }
}

static int make_path(char *out, size_t out_size, const char *dir, const char *name) {
    size_t dir_len = strlen(dir);
    while (dir_len > 1 && dir[dir_len - 1] == '/') {
        --dir_len;
    }

    int written;
    if (dir_len == 1 && dir[0] == '/') {
        written = snprintf(out, out_size, "/%s", name);
    } else {
        written = snprintf(out, out_size, "%.*s/%s", (int)dir_len, dir, name);
    }
    if (written < 0 || (size_t)written >= out_size) {
        fprintf(stderr, "path too long for %s/%s\n", dir, name);
        return 1;
    }
    return 0;
}

static int make_segment_filename(char *out, size_t out_size, const char *prefix,
                                 uint64_t start, uint64_t end, const char *suffix) {
    int written = snprintf(out, out_size, "%s_%020" PRIu64 "_%020" PRIu64 "%s",
                           prefix, start, end, suffix);
    if (written < 0 || (size_t)written >= out_size) {
        fprintf(stderr, "segment filename too long\n");
        return 1;
    }
    return 0;
}

static double monotonic_seconds(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0.0;
    }
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1000000000.0;
}

static void utc_now(char out[32]) {
    time_t now = time(NULL);
    struct tm tm_utc;
    if (gmtime_r(&now, &tm_utc) == NULL) {
        snprintf(out, 32, "unknown");
        return;
    }
    strftime(out, 32, "%Y-%m-%dT%H:%M:%SZ", &tm_utc);
}

static void set_u64(mpz_t out, uint64_t value) {
    mpz_import(out, 1, -1, sizeof(value), 0, 0, &value);
}

static unsigned bit_length(const mpz_t value) {
    if (mpz_sgn(value) == 0) {
        return 0;
    }
    return (unsigned)mpz_sizeinbase(value, 2);
}

static void update_max_bits(unsigned *max_bits, const mpz_t value) {
    unsigned bits = bit_length(value);
    if (bits > *max_bits) {
        *max_bits = bits;
    }
}

static void cert_context_init(cert_context_t *ctx) {
    mpz_inits(ctx->w1, ctx->w2, ctx->w3, ctx->p,
              ctx->w_k_minus_2, ctx->w_k_minus_1, ctx->w_k, ctx->next_w,
              ctx->left, ctx->right, ctx->temp, ctx->total, ctx->tail_inner,
              ctx->high, ctx->floor_high, ctx->ceil_low, NULL);
}

static void cert_context_clear(cert_context_t *ctx) {
    mpz_clears(ctx->w1, ctx->w2, ctx->w3, ctx->p,
               ctx->w_k_minus_2, ctx->w_k_minus_1, ctx->w_k, ctx->next_w,
               ctx->left, ctx->right, ctx->temp, ctx->total, ctx->tail_inner,
               ctx->high, ctx->floor_high, ctx->ceil_low, NULL);
}

static classification_t classify_with_context(cert_context_t *ctx, uint64_t n, unsigned max_steps) {
    classification_t result = {
        .n = n,
        .status = STATUS_UNRESOLVED,
        .method = METHOD_NONE,
        .steps = max_steps,
        .max_bits = 0,
    };

    if (n == 0 || max_steps < MIN_MAX_STEPS) {
        return result;
    }

    mpz_set_ui(ctx->w1, 1);
    mpz_set_ui(ctx->w2, 2);
    set_u64(ctx->w3, n);
    mpz_mul_ui(ctx->w3, ctx->w3, 4);

    mpz_set_ui(ctx->p, 1);
    mpz_mul_2exp(ctx->p, ctx->p, 1);
    mpz_add(ctx->p, ctx->p, ctx->w2);
    mpz_mul_2exp(ctx->p, ctx->p, 1);
    mpz_add(ctx->p, ctx->p, ctx->w3);

    mpz_set(ctx->w_k_minus_2, ctx->w1);
    mpz_set(ctx->w_k_minus_1, ctx->w2);
    mpz_set(ctx->w_k, ctx->w3);

    update_max_bits(&result.max_bits, ctx->p);
    update_max_bits(&result.max_bits, ctx->w1);
    update_max_bits(&result.max_bits, ctx->w2);
    update_max_bits(&result.max_bits, ctx->w3);

    for (unsigned k = 4; k <= max_steps; ++k) {
        mpz_mul_2exp(ctx->left, ctx->w_k, 1);
        mpz_mul_2exp(ctx->right, ctx->w_k_minus_1, 1);
        mpz_mul_2exp(ctx->temp, ctx->w_k_minus_2, 2);
        mpz_add(ctx->right, ctx->right, ctx->temp);

        mpz_sub(ctx->next_w, ctx->left, ctx->right);
        mpz_abs(ctx->next_w, ctx->next_w);

        mpz_mul_2exp(ctx->p, ctx->p, 1);
        mpz_add(ctx->p, ctx->p, ctx->next_w);

        mpz_set(ctx->w_k_minus_2, ctx->w_k_minus_1);
        mpz_set(ctx->w_k_minus_1, ctx->w_k);
        mpz_set(ctx->w_k, ctx->next_w);

        update_max_bits(&result.max_bits, ctx->p);
        update_max_bits(&result.max_bits, ctx->w_k_minus_2);
        update_max_bits(&result.max_bits, ctx->w_k_minus_1);
        update_max_bits(&result.max_bits, ctx->w_k);

        mpz_mul_2exp(ctx->temp, ctx->w_k_minus_2, 1);
        if (mpz_cmp(ctx->w_k, ctx->temp) == 0) {
            mpz_mul_2exp(ctx->total, ctx->w_k_minus_1, 1);
            mpz_add(ctx->total, ctx->total, ctx->p);
            mpz_add(ctx->total, ctx->total, ctx->w_k);
            update_max_bits(&result.max_bits, ctx->total);
            result.status = mpz_divisible_2exp_p(ctx->total, k - 1) ? STATUS_HIT : STATUS_MISS;
            result.method = METHOD_TWO_CYCLE;
            result.steps = k;
            return result;
        }

        mpz_mul_2exp(ctx->tail_inner, ctx->w_k_minus_2, 2);
        mpz_mul_2exp(ctx->temp, ctx->w_k_minus_1, 1);
        mpz_add(ctx->tail_inner, ctx->tail_inner, ctx->temp);
        mpz_add(ctx->tail_inner, ctx->tail_inner, ctx->w_k);
        mpz_mul_ui(ctx->tail_inner, ctx->tail_inner, TAIL_BOUND_CONSTANT);
        mpz_add(ctx->high, ctx->p, ctx->tail_inner);
        update_max_bits(&result.max_bits, ctx->high);

        mpz_fdiv_q_2exp(ctx->floor_high, ctx->high, k - 1);
        mpz_cdiv_q_2exp(ctx->ceil_low, ctx->p, k - 1);
        if (mpz_cmp(ctx->floor_high, ctx->ceil_low) < 0) {
            result.status = STATUS_MISS;
            result.method = METHOD_TAIL_BOUND;
            result.steps = k;
            return result;
        }
    }

    return result;
}

static uint32_t rotr32(uint32_t x, uint32_t n) {
    n &= 31u;
    if (n == 0) {
        return x;
    }
    return (x >> n) | (x << (32u - n));
}

static void sha256_transform(sha256_ctx_t *ctx, const uint8_t data[64]) {
    uint32_t m[64];
    for (uint32_t i = 0; i < 16; ++i) {
        m[i] = ((uint32_t)data[i * 4] << 24) |
               ((uint32_t)data[i * 4 + 1] << 16) |
               ((uint32_t)data[i * 4 + 2] << 8) |
               ((uint32_t)data[i * 4 + 3]);
    }
    for (uint32_t i = 16; i < 64; ++i) {
        uint32_t s0 = rotr32(m[i - 15], 7) ^ rotr32(m[i - 15], 18) ^ (m[i - 15] >> 3);
        uint32_t s1 = rotr32(m[i - 2], 17) ^ rotr32(m[i - 2], 19) ^ (m[i - 2] >> 10);
        m[i] = m[i - 16] + s0 + m[i - 7] + s1;
    }

    uint32_t a = ctx->state[0];
    uint32_t b = ctx->state[1];
    uint32_t c = ctx->state[2];
    uint32_t d = ctx->state[3];
    uint32_t e = ctx->state[4];
    uint32_t f = ctx->state[5];
    uint32_t g = ctx->state[6];
    uint32_t h = ctx->state[7];

    for (uint32_t i = 0; i < 64; ++i) {
        uint32_t s1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t temp1 = h + s1 + ch + sha256_k[i] + m[i];
        uint32_t s0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = s0 + maj;

        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }

    ctx->state[0] += a;
    ctx->state[1] += b;
    ctx->state[2] += c;
    ctx->state[3] += d;
    ctx->state[4] += e;
    ctx->state[5] += f;
    ctx->state[6] += g;
    ctx->state[7] += h;
}

static void sha256_init(sha256_ctx_t *ctx) {
    ctx->datalen = 0;
    ctx->bitlen = 0;
    ctx->state[0] = 0x6a09e667u;
    ctx->state[1] = 0xbb67ae85u;
    ctx->state[2] = 0x3c6ef372u;
    ctx->state[3] = 0xa54ff53au;
    ctx->state[4] = 0x510e527fu;
    ctx->state[5] = 0x9b05688cu;
    ctx->state[6] = 0x1f83d9abu;
    ctx->state[7] = 0x5be0cd19u;
}

static void sha256_update(sha256_ctx_t *ctx, const uint8_t *data, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        ctx->data[ctx->datalen++] = data[i];
        if (ctx->datalen == 64) {
            sha256_transform(ctx, ctx->data);
            ctx->bitlen += 512;
            ctx->datalen = 0;
        }
    }
}

static void sha256_final(sha256_ctx_t *ctx, uint8_t hash[32]) {
    uint32_t i = ctx->datalen;

    if (ctx->datalen < 56) {
        ctx->data[i++] = 0x80;
        while (i < 56) {
            ctx->data[i++] = 0x00;
        }
    } else {
        ctx->data[i++] = 0x80;
        while (i < 64) {
            ctx->data[i++] = 0x00;
        }
        sha256_transform(ctx, ctx->data);
        memset(ctx->data, 0, 56);
    }

    ctx->bitlen += (uint64_t)ctx->datalen * 8u;
    ctx->data[63] = (uint8_t)(ctx->bitlen);
    ctx->data[62] = (uint8_t)(ctx->bitlen >> 8);
    ctx->data[61] = (uint8_t)(ctx->bitlen >> 16);
    ctx->data[60] = (uint8_t)(ctx->bitlen >> 24);
    ctx->data[59] = (uint8_t)(ctx->bitlen >> 32);
    ctx->data[58] = (uint8_t)(ctx->bitlen >> 40);
    ctx->data[57] = (uint8_t)(ctx->bitlen >> 48);
    ctx->data[56] = (uint8_t)(ctx->bitlen >> 56);
    sha256_transform(ctx, ctx->data);

    for (i = 0; i < 4; ++i) {
        hash[i] = (uint8_t)((ctx->state[0] >> (24 - i * 8)) & 0xff);
        hash[i + 4] = (uint8_t)((ctx->state[1] >> (24 - i * 8)) & 0xff);
        hash[i + 8] = (uint8_t)((ctx->state[2] >> (24 - i * 8)) & 0xff);
        hash[i + 12] = (uint8_t)((ctx->state[3] >> (24 - i * 8)) & 0xff);
        hash[i + 16] = (uint8_t)((ctx->state[4] >> (24 - i * 8)) & 0xff);
        hash[i + 20] = (uint8_t)((ctx->state[5] >> (24 - i * 8)) & 0xff);
        hash[i + 24] = (uint8_t)((ctx->state[6] >> (24 - i * 8)) & 0xff);
        hash[i + 28] = (uint8_t)((ctx->state[7] >> (24 - i * 8)) & 0xff);
    }
}

static int sha256_file_hex(const char *path, char out_hex[65]) {
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        fprintf(stderr, "cannot open %s for checksum: %s\n", path, strerror(errno));
        return 1;
    }

    sha256_ctx_t ctx;
    sha256_init(&ctx);
    uint8_t buffer[8192];
    for (;;) {
        size_t got = fread(buffer, 1, sizeof(buffer), fp);
        if (got > 0) {
            sha256_update(&ctx, buffer, got);
        }
        if (got < sizeof(buffer)) {
            if (ferror(fp)) {
                fprintf(stderr, "cannot read %s for checksum\n", path);
                fclose(fp);
                return 1;
            }
            break;
        }
    }
    fclose(fp);

    uint8_t hash[32];
    sha256_final(&ctx, hash);
    for (size_t i = 0; i < 32; ++i) {
        snprintf(out_hex + 2 * i, 3, "%02x", hash[i]);
    }
    out_hex[64] = '\0';
    return 0;
}

static void print_classification(classification_t result) {
    printf("n=%" PRIu64 " status=%s method=%s steps=%u max_bits=%u backend=%s runner=%s\n",
           result.n, status_name(result.status), method_name(result.method),
           result.steps, result.max_bits,
           BACKEND_NAME, PROGRAM_NAME);
}

static int command_classify(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "usage: %s classify n max_steps\n", argv[0]);
        return 2;
    }

    uint64_t n;
    unsigned max_steps;
    if (!parse_u64(argv[2], &n) || n == 0 || !parse_steps(argv[3], &max_steps)) {
        fprintf(stderr, "invalid classify arguments\n");
        return 2;
    }

    cert_context_t ctx;
    cert_context_init(&ctx);
    classification_t result = classify_with_context(&ctx, n, max_steps);
    cert_context_clear(&ctx);
    print_classification(result);
    return result.status == STATUS_UNRESOLVED ? 1 : 0;
}

static int scan_interval(uint64_t start, uint64_t end, unsigned max_steps,
                         segment_summary_t *summary, FILE *hits_fp) {
    cert_context_t ctx;
    cert_context_init(&ctx);

    summary->start = start;
    summary->end = end;
    summary->max_steps = max_steps;
    summary->hit_count = 0;
    summary->miss_count = 0;
    summary->unresolved_count = 0;
    summary->max_observed_steps = 0;
    summary->max_observed_bits = 0;

    for (uint64_t n = start; n <= end; ++n) {
        classification_t result = classify_with_context(&ctx, n, max_steps);
        if (result.steps > summary->max_observed_steps) {
            summary->max_observed_steps = result.steps;
        }
        if (result.max_bits > summary->max_observed_bits) {
            summary->max_observed_bits = result.max_bits;
        }

        switch (result.status) {
        case STATUS_HIT:
            ++summary->hit_count;
            if (hits_fp != NULL &&
                fprintf(hits_fp, "%" PRIu64 "\t%u\t%u\n",
                        result.n, result.steps, result.max_bits) < 0) {
                fprintf(stderr, "cannot write hit output\n");
                cert_context_clear(&ctx);
                return 1;
            }
            break;
        case STATUS_MISS:
            ++summary->miss_count;
            break;
        case STATUS_UNRESOLVED:
            ++summary->unresolved_count;
            break;
        }

        if (n == UINT64_MAX) {
            break;
        }
    }

    cert_context_clear(&ctx);
    return 0;
}

static int command_scan(int argc, char **argv) {
    if (argc != 5) {
        fprintf(stderr, "usage: %s scan start end max_steps\n", argv[0]);
        return 2;
    }

    uint64_t start;
    uint64_t end;
    unsigned max_steps;
    if (!parse_u64(argv[2], &start) || !parse_u64(argv[3], &end) ||
        !parse_steps(argv[4], &max_steps) || start == 0 || start > end) {
        fprintf(stderr, "invalid scan arguments\n");
        return 2;
    }

    segment_summary_t summary;
    double t0 = monotonic_seconds();
    if (scan_interval(start, end, max_steps, &summary, NULL) != 0) {
        return 1;
    }
    summary.wall_seconds = monotonic_seconds() - t0;

    printf("scan=[%" PRIu64 ",%" PRIu64 "] max_steps=%u HIT=%" PRIu64
           " MISS=%" PRIu64 " UNRESOLVED=%" PRIu64
           " max_observed_steps=%u max_observed_bits=%u wall_seconds=%.6f backend=%s runner=%s\n",
           start, end, max_steps, summary.hit_count, summary.miss_count,
           summary.unresolved_count, summary.max_observed_steps, summary.max_observed_bits,
           summary.wall_seconds, BACKEND_NAME, PROGRAM_NAME);
    return summary.unresolved_count == 0 ? 0 : 1;
}

static int write_json_summary(const char *path, const segment_summary_t *summary,
                              const char *hits_name) {
    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        fprintf(stderr, "cannot open %s: %s\n", path, strerror(errno));
        return 1;
    }

    int ok = fprintf(
        fp,
        "{\n"
        "  \"sequence\": \"A078113\",\n"
        "  \"schema_version\": %u,\n"
        "  \"runner\": \"%s\",\n"
        "  \"backend\": \"%s\",\n"
        "  \"start\": %" PRIu64 ",\n"
        "  \"end\": %" PRIu64 ",\n"
        "  \"max_steps\": %u,\n"
        "  \"hit_count\": %" PRIu64 ",\n"
        "  \"miss_count\": %" PRIu64 ",\n"
        "  \"unresolved_count\": %" PRIu64 ",\n"
        "  \"max_observed_steps\": %u,\n"
        "  \"max_observed_bits\": %u,\n"
        "  \"wall_seconds\": %.6f,\n"
        "  \"completed_at_utc\": \"%s\",\n"
        "  \"hits_file\": \"%s\",\n"
        "  \"hits_sha256\": \"%s\"\n"
        "}\n",
        SCHEMA_VERSION, PROGRAM_NAME, BACKEND_NAME,
        summary->start, summary->end, summary->max_steps,
        summary->hit_count, summary->miss_count, summary->unresolved_count,
        summary->max_observed_steps, summary->max_observed_bits, summary->wall_seconds,
        summary->completed_at, hits_name, summary->hits_sha256) >= 0;

    if (flush_and_sync(fp, path) != 0) {
        fclose(fp);
        return 1;
    }
    if (fclose(fp) != 0) {
        fprintf(stderr, "cannot close %s: %s\n", path, strerror(errno));
        return 1;
    }
    return ok ? 0 : 1;
}

static int append_manifest(const char *path, const segment_summary_t *summary,
                           const char *hits_name, const char *json_name) {
    bool need_header = !file_exists(path);
    FILE *fp = fopen(path, "a");
    if (fp == NULL) {
        fprintf(stderr, "cannot open manifest %s: %s\n", path, strerror(errno));
        return 1;
    }

    if (need_header) {
        if (fprintf(fp,
                    "start\tend\tmax_steps\trunner\tbackend\thit_count\tmiss_count\t"
                    "unresolved_count\tmax_observed_steps\tmax_observed_bits\t"
                    "wall_seconds\thits_sha256\thits_file\tjson_file\tcompleted_at_utc\n") < 0) {
            fclose(fp);
            return 1;
        }
    }

    int ok = fprintf(fp,
                     "%" PRIu64 "\t%" PRIu64 "\t%u\t%s\t%s\t%" PRIu64 "\t%" PRIu64
                     "\t%" PRIu64 "\t%u\t%u\t%.6f\t%s\t%s\t%s\t%s\n",
                     summary->start, summary->end, summary->max_steps, PROGRAM_NAME,
                     BACKEND_NAME, summary->hit_count, summary->miss_count,
                     summary->unresolved_count, summary->max_observed_steps,
                     summary->max_observed_bits, summary->wall_seconds,
                     summary->hits_sha256, hits_name, json_name, summary->completed_at) >= 0;

    if (ok && flush_and_sync(fp, path) != 0) {
        fclose(fp);
        return 1;
    }
    if (fclose(fp) != 0) {
        fprintf(stderr, "cannot close manifest %s: %s\n", path, strerror(errno));
        return 1;
    }
    return ok ? 0 : 1;
}

static int command_segment(int argc, char **argv) {
    if (argc != 6 && argc != 7) {
        fprintf(stderr, "usage: %s segment start end max_steps output_dir [--force]\n", argv[0]);
        return 2;
    }

    uint64_t start;
    uint64_t end;
    unsigned max_steps;
    bool force = false;
    if (argc == 7) {
        if (strcmp(argv[6], "--force") != 0) {
            fprintf(stderr, "unknown option: %s\n", argv[6]);
            return 2;
        }
        force = true;
    }
    if (!parse_u64(argv[2], &start) || !parse_u64(argv[3], &end) ||
        !parse_steps(argv[4], &max_steps) || start == 0 || start > end) {
        fprintf(stderr, "invalid segment arguments\n");
        return 2;
    }
    if (ensure_dir_recursive(argv[5]) != 0) {
        return 1;
    }

    char hits_name[128];
    char json_name[128];
    char hits_path[4096];
    char json_path[4096];
    char hits_tmp_path[4096];
    char json_tmp_path[4096];
    char manifest_path[4096];

    if (make_segment_filename(hits_name, sizeof(hits_name), "hits", start, end, ".tsv") != 0 ||
        make_segment_filename(json_name, sizeof(json_name), "segment", start, end, ".json") != 0 ||
        make_path(hits_path, sizeof(hits_path), argv[5], hits_name) != 0 ||
        make_path(json_path, sizeof(json_path), argv[5], json_name) != 0 ||
        make_path(manifest_path, sizeof(manifest_path), argv[5], "completed_segments.tsv") != 0) {
        return 1;
    }

    int tmp_written = snprintf(hits_tmp_path, sizeof(hits_tmp_path), "%s.tmp", hits_path);
    if (tmp_written < 0 || (size_t)tmp_written >= sizeof(hits_tmp_path)) {
        fprintf(stderr, "temporary path too long\n");
        return 1;
    }
    tmp_written = snprintf(json_tmp_path, sizeof(json_tmp_path), "%s.tmp", json_path);
    if (tmp_written < 0 || (size_t)tmp_written >= sizeof(json_tmp_path)) {
        fprintf(stderr, "temporary path too long\n");
        return 1;
    }

    if (!force && (file_exists(hits_path) || file_exists(json_path))) {
        fprintf(stderr, "segment output already exists; use --force to overwrite\n");
        return 1;
    }

    int rc = 1;
    bool hits_final = false;
    bool json_final = false;
    FILE *hits_fp = fopen(hits_tmp_path, "w");
    if (hits_fp == NULL) {
        fprintf(stderr, "cannot open %s: %s\n", hits_tmp_path, strerror(errno));
        goto cleanup;
    }

    segment_summary_t summary;
    double t0 = monotonic_seconds();
    int scan_rc = scan_interval(start, end, max_steps, &summary, hits_fp);
    if (flush_and_sync(hits_fp, hits_tmp_path) != 0) {
        fclose(hits_fp);
        goto cleanup;
    }
    if (fclose(hits_fp) != 0) {
        fprintf(stderr, "cannot close %s: %s\n", hits_tmp_path, strerror(errno));
        goto cleanup;
    }
    if (scan_rc != 0) {
        goto cleanup;
    }
    summary.wall_seconds = monotonic_seconds() - t0;
    utc_now(summary.completed_at);

    if (sha256_file_hex(hits_tmp_path, summary.hits_sha256) != 0) {
        goto cleanup;
    }
    if (write_json_summary(json_tmp_path, &summary, hits_name) != 0) {
        goto cleanup;
    }
    if (rename(hits_tmp_path, hits_path) != 0) {
        fprintf(stderr, "cannot rename %s to %s: %s\n", hits_tmp_path, hits_path, strerror(errno));
        goto cleanup;
    }
    hits_final = true;
    if (rename(json_tmp_path, json_path) != 0) {
        fprintf(stderr, "cannot rename %s to %s: %s\n", json_tmp_path, json_path, strerror(errno));
        goto cleanup;
    }
    json_final = true;
    if (fsync_directory(argv[5]) != 0) {
        goto cleanup;
    }
    if (append_manifest(manifest_path, &summary, hits_name, json_name) != 0) {
        goto cleanup;
    }
    if (fsync_directory(argv[5]) != 0) {
        goto cleanup;
    }

    printf("segment=[%" PRIu64 ",%" PRIu64 "] max_steps=%u HIT=%" PRIu64
           " MISS=%" PRIu64 " UNRESOLVED=%" PRIu64
           " max_observed_steps=%u max_observed_bits=%u wall_seconds=%.6f"
           " hits_file=%s json_file=%s hits_sha256=%s backend=%s runner=%s\n",
           start, end, max_steps, summary.hit_count, summary.miss_count,
           summary.unresolved_count, summary.max_observed_steps, summary.max_observed_bits,
           summary.wall_seconds, hits_path, json_path, summary.hits_sha256,
           BACKEND_NAME, PROGRAM_NAME);

    rc = summary.unresolved_count == 0 ? 0 : 1;

cleanup:
    if (rc != 0) {
        unlink_if_exists(hits_tmp_path);
        unlink_if_exists(json_tmp_path);
        if (!hits_final) {
            unlink_if_exists(hits_path);
        }
        if (!json_final) {
            unlink_if_exists(json_path);
        }
    }
    return rc;
}

static bool u64_in_list(uint64_t value, const uint64_t *items, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        if (items[i] == value) {
            return true;
        }
    }
    return false;
}

static int command_self_test(void) {
    cert_context_t ctx;
    cert_context_init(&ctx);

    uint64_t hit_count = 0;
    for (uint64_t n = 1; n <= 2000; ++n) {
        classification_t result = classify_with_context(&ctx, n, 128);
        bool expected_hit = u64_in_list(n, selftest_hits_1_2000, ARRAY_LEN(selftest_hits_1_2000));
        if (expected_hit && result.status != STATUS_HIT) {
            fprintf(stderr, "self-test failure: expected HIT for %" PRIu64 "\n", n);
            cert_context_clear(&ctx);
            return 1;
        }
        if (!expected_hit && result.status == STATUS_HIT) {
            fprintf(stderr, "self-test failure: unexpected HIT for %" PRIu64 "\n", n);
            cert_context_clear(&ctx);
            return 1;
        }
        if (result.status == STATUS_UNRESOLVED) {
            fprintf(stderr, "self-test failure: unresolved n=%" PRIu64 "\n", n);
            cert_context_clear(&ctx);
            return 1;
        }
        if (result.status == STATUS_MISS && result.method == METHOD_NONE) {
            fprintf(stderr, "self-test failure: MISS with METHOD_NONE for %" PRIu64 "\n", n);
            cert_context_clear(&ctx);
            return 1;
        }
        if (result.status == STATUS_HIT) {
            ++hit_count;
        }
    }

    for (size_t i = 0; i < ARRAY_LEN(selftest_tail_bound_misses); ++i) {
        uint64_t n = selftest_tail_bound_misses[i];
        classification_t result = classify_with_context(&ctx, n, 128);
        if (result.status != STATUS_MISS || result.method != METHOD_TAIL_BOUND) {
            fprintf(stderr, "self-test failure: expected tail-bound MISS for %" PRIu64 "\n", n);
            cert_context_clear(&ctx);
            return 1;
        }
    }

    classification_t edge = classify_with_context(&ctx, 0, 128);
    if (edge.status != STATUS_UNRESOLVED || edge.method != METHOD_NONE) {
        fprintf(stderr, "self-test failure: n=0 internal edge case\n");
        cert_context_clear(&ctx);
        return 1;
    }
    edge = classify_with_context(&ctx, 1, 3);
    if (edge.status != STATUS_UNRESOLVED || edge.method != METHOD_NONE) {
        fprintf(stderr, "self-test failure: max_steps internal edge case\n");
        cert_context_clear(&ctx);
        return 1;
    }

    for (size_t i = 0; i < ARRAY_LEN(selftest_post_bfile_hits); ++i) {
        uint64_t n = selftest_post_bfile_hits[i];
        classification_t result = classify_with_context(&ctx, n, DEFAULT_MAX_STEPS);
        if (result.status != STATUS_HIT) {
            fprintf(stderr, "self-test failure: expected post-bfile HIT for %" PRIu64 "\n", n);
            cert_context_clear(&ctx);
            return 1;
        }
    }

    cert_context_clear(&ctx);
    printf("self-test=OK prefix_hits=%" PRIu64 " post_bfile_hits=%zu"
           " tail_bound_misses=%zu backend=%s runner=%s\n",
           hit_count, ARRAY_LEN(selftest_post_bfile_hits),
           ARRAY_LEN(selftest_tail_bound_misses), BACKEND_NAME, PROGRAM_NAME);
    return 0;
}

static void usage(const char *prog) {
    fprintf(stderr,
            "usage:\n"
            "  %s self-test\n"
            "  %s --version\n"
            "  %s classify n max_steps\n"
            "  %s scan start end max_steps\n"
            "  %s segment start end max_steps output_dir [--force]\n"
            "\n"
            "notes:\n"
            "  one writer per output directory is required\n"
            "  completed_segments.tsv is an append-only history under --force reruns\n"
            "  nonzero UNRESOLVED counts are reported per segment; rerun the segment with larger max_steps\n"
            "  SIGINT/SIGTERM may leave harmless *.tmp files that can be removed before rerun\n",
            prog, prog, prog, prog, prog);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        usage(argv[0]);
        return 2;
    }
    if (strcmp(argv[1], "self-test") == 0) {
        if (argc != 2) {
            fprintf(stderr, "self-test takes no arguments\n");
            usage(argv[0]);
            return 2;
        }
        return command_self_test();
    }
    if (strcmp(argv[1], "--version") == 0) {
        if (argc != 2) {
            fprintf(stderr, "--version takes no arguments\n");
            usage(argv[0]);
            return 2;
        }
        printf("%s backend=%s schema_version=%u\n", PROGRAM_NAME, BACKEND_NAME, SCHEMA_VERSION);
        return 0;
    }
    if (strcmp(argv[1], "classify") == 0) {
        return command_classify(argc, argv);
    }
    if (strcmp(argv[1], "scan") == 0) {
        return command_scan(argc, argv);
    }
    if (strcmp(argv[1], "segment") == 0) {
        return command_segment(argc, argv);
    }
    usage(argv[0]);
    return 2;
}
