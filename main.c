#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "fpsqrt.h"

#define UNUSED(x) (void)(x)


fx16_16_t sqrt_i32_to_fx16_16_alt(int32_t v) {
	return (fx16_16_t)sqrt_i64((int64_t)v << 32);
}

fx16_16_t sqrt_fx16_16_to_fx16_16_alt(fx16_16_t v) {
	return (fx16_16_t)sqrt_i64((int64_t)v << 16);
}

// from https://stackoverflow.com/a/5296669/75517
unsigned short isqrt(unsigned long a) {
    unsigned long rem = 0;
    int root = 0;
    int i;

    for (i = 0; i < 16; i++) {
        root <<= 1;
        rem <<= 2;
        rem += a >> 30;
        a <<= 2;

        if (root < rem) {
            root++;
            rem -= root;
            root++;
        }
    }
    return (unsigned short) (root >> 1);
}


static int check_isqrt32(int32_t v) {
    int32_t q = sqrt_i32(v);
    uint64_t u = (uint64_t)(uint32_t)v;
    uint64_t q64 = (uint64_t)(uint32_t)q;
    if (q < 0 || q64 * q64 > u || (q64 + 1) * (q64 + 1) <= u) {
        printf("sqrt_i32(%" PRId32 ") -> %" PRId32 "  **** ERROR\n", v, q);
        return -1;
    }
    return 0;
}

static int check_isqrt64(int64_t v) {
    int64_t q = sqrt_i64(v);
    if (q < 0) {
        printf("sqrt_i64(%" PRId64 ") -> %" PRId64 "  **** ERROR\n", v, q);
        return -1;
    }
    uint64_t u = (uint64_t)v;
    uint64_t qu = (uint64_t)q;
    if (u == 0) {
        if (qu != 0) {
            printf("sqrt_i64(0) -> %" PRId64 "  **** ERROR\n", q);
            return -1;
        }
        return 0;
    }
    if (qu == 0 || qu > u / qu || (qu + 1) <= u / (qu + 1)) {
        printf("sqrt_i64(%" PRId64 ") -> %" PRId64 "  **** ERROR\n", v, q);
        return -1;
    }
    return 0;
}

static uint64_t next_u64(uint64_t *state) {
    uint64_t z = (*state += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

static int test_edge_cases(void) {
    printf("Testing edge cases and 64-bit boundaries  ");
    fflush(stdout);

    /* Small values and powers of 2 +/- 1 for 32-bit functions */
    for (int32_t v = 0; v <= 256; ++v) {
        if (check_isqrt32(v) != 0 || check_isqrt64(v) != 0) return -1;
        if (sqrt_i32_to_fx16_16(v) != sqrt_i32_to_fx16_16_alt(v)) {
            printf("sqrt_i32_to_fx16_16(%" PRId32 ") mismatch  **** ERROR\n", v);
            return -1;
        }
    }
    for (int bit = 1; bit <= 30; ++bit) {
        int32_t p = (int32_t)(UINT32_C(1) << bit);
        int32_t vals[3] = { p - 1, p, p + 1 };
        for (int j = 0; j < 3; ++j) {
            if (check_isqrt32(vals[j]) != 0 || check_isqrt64(vals[j]) != 0) return -1;
            if (vals[j] <= 0x3FFFFFFF &&
                sqrt_i32_to_fx16_16(vals[j]) != sqrt_i32_to_fx16_16_alt(vals[j])) {
                printf("sqrt_i32_to_fx16_16(%" PRId32 ") mismatch  **** ERROR\n", vals[j]);
                return -1;
            }
        }
    }
    if (check_isqrt32(INT32_MAX - 1) != 0 || check_isqrt32(INT32_MAX) != 0) return -1;

    /* Perfect squares +/- 1 up to floor(sqrt(INT32_MAX)) = 46340 */
    const int32_t roots32[] = {
        1, 2, 3, 15, 16, 255, 256, 1023, 1024, 16383, 16384, 32767, 32768, 46339, 46340
    };
    for (size_t k = 0; k < sizeof(roots32) / sizeof(roots32[0]); ++k) {
        int32_t sq = roots32[k] * roots32[k];
        if (check_isqrt32(sq - 1) != 0 || check_isqrt32(sq) != 0 || check_isqrt32(sq + 1) != 0) {
            return -1;
        }
        if (sq + 1 <= 0x3FFFFFFF) {
            for (int32_t d = -1; d <= 1; ++d) {
                if (sqrt_i32_to_fx16_16(sq + d) != sqrt_i32_to_fx16_16_alt(sq + d)) {
                    printf("sqrt_i32_to_fx16_16(%" PRId32 ") mismatch  **** ERROR\n", sq + d);
                    return -1;
                }
            }
        }
    }

    /* 64-bit powers of 2 +/- 1, squares +/- 1, INT64_MAX, and deterministic full-range sweep */
    for (int bit = 1; bit <= 62; ++bit) {
        int64_t p = (int64_t)(UINT64_C(1) << bit);
        if (check_isqrt64(p - 1) != 0 || check_isqrt64(p) != 0 || check_isqrt64(p + 1) != 0) {
            return -1;
        }
    }
    if (check_isqrt64(INT64_MAX - 1) != 0 || check_isqrt64(INT64_MAX) != 0) return -1;

    const uint64_t roots64[] = {
        46340ULL, 46341ULL, 65535ULL, 65536ULL, 1000000ULL, 16777216ULL,
        1000000000ULL, 2147483647ULL, 2147483648ULL, 3037000498ULL, 3037000499ULL
    };
    for (size_t k = 0; k < sizeof(roots64) / sizeof(roots64[0]); ++k) {
        uint64_t sq = roots64[k] * roots64[k];
        if (check_isqrt64((int64_t)(sq - 1)) != 0 || check_isqrt64((int64_t)sq) != 0) {
            return -1;
        }
        if (sq < (uint64_t)INT64_MAX && check_isqrt64((int64_t)(sq + 1)) != 0) {
            return -1;
        }
    }

    uint64_t rng = UINT64_C(0x123456789ABCDEF0);
    for (int iter = 0; iter < 100000; ++iter) {
        unsigned shift = (unsigned)(iter % 64);
        int64_t v = (int64_t)((next_u64(&rng) >> shift) & UINT64_C(0x7FFFFFFFFFFFFFFF));
        if (check_isqrt64(v) != 0) return -1;
    }

    printf("Ok !\n\n");
    return 0;
}

static int test_exhaustive_i32(void) {
    printf("Testing exhaustive 0..=INT32_MAX sqrt_i32 and 0..=0x3FFFFFFF sqrt_i32_to_fx16_16  ");
    fflush(stdout);
    for (uint32_t u = 0; u <= (uint32_t)INT32_MAX; ++u) {
        int32_t v = (int32_t)u;
        if (check_isqrt32(v) != 0) return -1;
        if (u <= 0x3FFFFFFFU && sqrt_i32_to_fx16_16(v) != sqrt_i32_to_fx16_16_alt(v)) {
            printf("sqrt_i32_to_fx16_16(%" PRId32 ") mismatch  **** ERROR\n", v);
            return -1;
        }
    }
    printf("Ok !\n\n");
    return 0;
}

int main (int argc, char *argv[]) {
    int run_exhaustive = (argc > 1 && strcmp(argv[1], "--exhaustive") == 0);
    int32_t i;
    const int32_t n = 0x7FFFFFF;
    const double k = 1<<16;
    UNUSED(k);

    if (test_edge_cases() != 0) return -1;
    if (run_exhaustive) {
        return test_exhaustive_i32();
    }

    printf( "Testing integer square roots  " );
    fflush(stdout);
    for (i = 0; i < n; ++i) {
        int32_t q32 = sqrt_i32(i);
        int32_t m32 = (int32_t)sqrt(i);
        if (q32 != m32) {
            printf( "sqrt_i32(%d) -> %d err: %d  **** ERROR\n", i, q32, m32);
            return -1; 
        }

        int64_t i64 = (uint64_t)i;
        int64_t q64 = sqrt_i64(i64);
        int64_t m64 = (int64_t)sqrt(i);
        if (q64 != m64) {
            printf( "sqrt_i64(%ld) -> %ld err: %ld  **** ERROR\n", i64, q64, m64);
            return -1;
        }
    }
    printf( "Ok !\n\n" );
 
    printf( "Testing int32 to fx16_16 sqrt  " );
    fflush(stdout);
    for (i = 0; i < n; ++i) {
        int32_t q32 = sqrt_i32_to_fx16_16(i);
        int32_t q32_alt = sqrt_i32_to_fx16_16_alt(i);
        if (q32 != q32_alt) {
            printf( "%d -> %d alt: %d  **** ERROR\n", i, q32, q32_alt);
            return -1;
        }

        int32_t d32 = (int32_t)(sqrt(i)*65536);
        int32_t err32 = q32_alt - d32;
        if (err32 < -1 || err32 > 1) {
            printf( "%08X -> %08X ref: %08X err: %08X  **** ERROR\n", i, q32, d32, err32);
            return -1;
        }
    }
    printf( "Ok !\n\n" );

    printf( "Testing fx16_16 to fx16_16 sqrt  " );
    fflush(stdout);
    for( i = 0; i < INT32_MAX; ++i ) // cover the overflow range (>= 0x40000200)
    {
        int32_t q32 = sqrt_fx16_16_to_fx16_16(i);
        int32_t q32_alt = sqrt_fx16_16_to_fx16_16_alt(i);
        if (q32 != q32_alt) {
            printf( "%d -> %d alt: %d  **** ERROR\n", i, q32, q32_alt);
            return -1;
        }

        double v = ((double)i)/65536.;
        int32_t d32 = (int32_t)(sqrt(v)*65536.);
        int32_t err32 = q32 - d32;
        if (err32 < -1 || err32 > 1) {
            printf( "%08X -> %08X ref: %08X err: %08X  **** ERROR\n", i, q32, d32, err32);
            return -1;
        }
     }
    printf( "Ok !\n\n" );

    return 0;
}
