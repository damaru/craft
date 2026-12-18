/* Runtime tests for the freestanding mem* archive against a byte model:
   sizes 0..300, alignment offsets, overlap and guard bytes
   (spec/bindings.md §6.5). */
#include "rt.h"

#include "mem.h"

typedef void *(*rt_copy_fn)(void *, const void *, size_t);
typedef void *(*rt_move_fn)(void *, const void *, size_t);
typedef void *(*rt_set_fn)(void *, int, size_t);
typedef int (*rt_cmp_fn)(const void *, const void *, size_t);

/* Volatile pointers keep the compiler from rewriting calls to the archive
   routines into builtins or inlining them. */
static rt_copy_fn volatile rt_memcpy_fn = memcpy;
static rt_move_fn volatile rt_memmove_fn = memmove;
static rt_set_fn volatile rt_memset_fn = memset;
static rt_cmp_fn volatile rt_memcmp_fn = memcmp;

#define RT_BUF 1200

static unsigned char rt_src[RT_BUF];
static unsigned char rt_dst[RT_BUF];
static unsigned char rt_want[RT_BUF];
static unsigned char rt_tmp[512];

static unsigned char pat_byte(size_t i, size_t seed)
{
    return (unsigned char)((i * 37u + seed * 131u + 0x5au) & 0xffu);
}

/* Byte loops through volatile accesses have the same effect as the model but
   cannot be folded into calls to the functions under test. */
static void fill_bytes(unsigned char *p, unsigned char v, size_t n)
{
    volatile unsigned char *q = p;
    size_t i;

    for (i = 0; i < n; i++)
        q[i] = v;
}

static void model_copy(unsigned char *dst, const unsigned char *src, size_t n)
{
    volatile unsigned char *d = dst;
    const volatile unsigned char *s = src;
    size_t i;

    for (i = 0; i < n; i++)
        d[i] = s[i];
}

static void check_array(const char *what, size_t n, size_t off,
                        const unsigned char *got, const unsigned char *want,
                        size_t len)
{
    size_t i;

    for (i = 0; i < len; i++) {
        unsigned char g = got[i], w = want[i];

        if (g != w) {
            fprintf(stderr,
                    "%s: n=%lu off=%lu mismatch at %lu: got %u want %u\n",
                    what, (unsigned long)n, (unsigned long)off,
                    (unsigned long)i, (unsigned)g, (unsigned)w);
            rt_fails++;
            return;
        }
    }
}

static void test_memcpy(void)
{
    size_t n, off;

    for (n = 0; n <= 300; n++) {
        for (off = 0; off < 16; off++) {
            size_t src_off = 15u - off;
            size_t i;
            void *ret;

            fill_bytes(rt_dst, 0xA5u, sizeof rt_dst);
            fill_bytes(rt_src, 0x5Au, sizeof rt_src);
            for (i = 0; i < n; i++)
                rt_src[src_off + i] = pat_byte(i, n);
            fill_bytes(rt_want, 0xA5u, sizeof rt_want);
            model_copy(rt_want + off, rt_src + src_off, n);

            ret = rt_memcpy_fn(rt_dst + off, rt_src + src_off, n);
            CHECK(ret == (void *)(rt_dst + off));
            check_array("memcpy", n, off, rt_dst, rt_want, sizeof rt_dst);
        }
    }
}

static void test_memset(void)
{
    static const int fills[] = { 0, 0x41, 0x80, 0x141, -1 };
    size_t n, off, fi;

    for (n = 0; n <= 300; n++) {
        for (off = 0; off < 16; off++) {
            for (fi = 0; fi < sizeof fills / sizeof fills[0]; fi++) {
                unsigned char v = (unsigned char)fills[fi];
                void *ret;

                fill_bytes(rt_dst, 0xA5u, sizeof rt_dst);
                fill_bytes(rt_want, 0xA5u, sizeof rt_want);
                fill_bytes(rt_want + off, v, n);

                ret = rt_memset_fn(rt_dst + off, fills[fi], n);
                CHECK(ret == (void *)(rt_dst + off));
                check_array("memset", n, off, rt_dst, rt_want,
                            sizeof rt_dst);
            }
        }
    }
}

static void test_memcmp(void)
{
    size_t n, off;

    fill_bytes(rt_src, 1, 4);
    fill_bytes(rt_dst, 2, 4);
    CHECK(rt_memcmp_fn(rt_src, rt_dst, 0) == 0);

    for (n = 0; n <= 300; n++) {
        for (off = 0; off < 16; off++) {
            size_t off2 = 15u - off;
            size_t i;
            int r;

            fill_bytes(rt_src, 0x5Au, sizeof rt_src);
            fill_bytes(rt_dst, 0xA5u, sizeof rt_dst);
            for (i = 0; i < n; i++) {
                unsigned char v = pat_byte(i, n);

                rt_src[off + i] = v;
                rt_dst[off2 + i] = v;
            }

            r = rt_memcmp_fn(rt_src + off, rt_dst + off2, n);
            CHECK(r == 0);

            if (n > 0) {
                size_t positions[3];
                size_t pi;

                positions[0] = 0;
                positions[1] = n / 2u;
                positions[2] = n - 1u;
                for (pi = 0; pi < 3; pi++) {
                    size_t pos = positions[pi];
                    unsigned char va = rt_src[off + pos];
                    unsigned char vb = (unsigned char)(va + 1u);
                    unsigned char old = rt_dst[off2 + pos];

                    rt_dst[off2 + pos] = vb;
                    r = rt_memcmp_fn(rt_src + off, rt_dst + off2, n);
                    if (va < vb)
                        CHECK(r < 0);
                    else
                        CHECK(r > 0);
                    rt_dst[off2 + pos] = old;
                }
            }
        }
    }
}

static void test_memmove(void)
{
    size_t n, align;

    for (n = 0; n <= 300; n++) {
        for (align = 0; align < 8; align++) {
            size_t src_off = 400u + align;
            long deltas[9];
            size_t nd = 0, di, i;

            deltas[nd++] = 0;
            deltas[nd++] = 1;
            deltas[nd++] = 2;
            deltas[nd++] = 7;
            if (n > 1)
                deltas[nd++] = (long)(n / 2u);
            deltas[nd++] = (long)n;
            deltas[nd++] = -1;
            if (n > 1)
                deltas[nd++] = -(long)(n / 2u);
            deltas[nd++] = -(long)n;

            for (di = 0; di < nd; di++) {
                size_t dst_off = (size_t)((long)src_off + deltas[di]);
                void *ret;

                for (i = 0; i < RT_BUF; i++)
                    rt_src[i] = pat_byte(i, n + align);
                model_copy(rt_want, rt_src, RT_BUF);

                model_copy(rt_tmp, rt_want + src_off, n);
                model_copy(rt_want + dst_off, rt_tmp, n);

                ret = rt_memmove_fn(rt_src + dst_off, rt_src + src_off, n);
                CHECK(ret == (void *)(rt_src + dst_off));
                check_array("memmove", n, dst_off, rt_src, rt_want,
                            RT_BUF);
            }
        }
    }
}

int main(void)
{
    test_memcpy();
    test_memset();
    test_memcmp();
    test_memmove();
    TEST_MAIN_END();
}
