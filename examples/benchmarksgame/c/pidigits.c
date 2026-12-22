/* pidigits, self-contained C11 arbitrary-precision spigot implementation.
 * Uses base-10^9 limbs; only small-multiply, add, subtract, compare and
 * small-quotient division are needed by this streaming algorithm.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define BASE 1000000000ULL
#define MAXL 12000

typedef struct {
    int len;
    uint32_t d[MAXL];
} Big;

static Big n1, n2, d, u, v, w, t1, t2, tmp;

static void set_small(Big *a, uint32_t x) {
    a->len = 0;
    if (x != 0) a->d[a->len++] = x;
}

static void copy_big(Big *dst, const Big *src) {
    dst->len = src->len;
    for (int i = 0; i < src->len; ++i) dst->d[i] = src->d[i];
}

static void mul_small(Big *out, const Big *a, uint32_t m) {
    out->len = 0;
    if (m == 0 || a->len == 0) return;
    uint64_t carry = 0;
    for (int i = 0; i < a->len; ++i) {
        uint64_t cur = (uint64_t)a->d[i] * (uint64_t)m + carry;
        out->d[out->len++] = (uint32_t)(cur % BASE);
        carry = cur / BASE;
    }
    while (carry != 0) {
        out->d[out->len++] = (uint32_t)(carry % BASE);
        carry /= BASE;
    }
}

static void add_big(Big *out, const Big *a, const Big *b) {
    int n = a->len > b->len ? a->len : b->len;
    uint64_t carry = 0;
    for (int i = 0; i < n; ++i) {
        uint64_t s = carry;
        if (i < a->len) s += a->d[i];
        if (i < b->len) s += b->d[i];
        if (s >= BASE) { s -= BASE; carry = 1; } else { carry = 0; }
        out->d[i] = (uint32_t)s;
    }
    out->len = n;
    if (carry != 0) out->d[out->len++] = 1;
}

static void sub_big(Big *out, const Big *a, const Big *b) {
    int64_t borrow = 0;
    for (int i = 0; i < a->len; ++i) {
        int64_t x = (int64_t)a->d[i] - (i < b->len ? (int64_t)b->d[i] : 0) - borrow;
        if (x < 0) { x += (int64_t)BASE; borrow = 1; } else { borrow = 0; }
        out->d[i] = (uint32_t)x;
    }
    out->len = a->len;
    while (out->len > 0 && out->d[out->len - 1] == 0) out->len--;
}

static int cmp_big(const Big *a, const Big *b) {
    if (a->len != b->len) return a->len < b->len ? -1 : 1;
    for (int i = a->len - 1; i >= 0; --i) {
        if (a->d[i] != b->d[i]) return a->d[i] < b->d[i] ? -1 : 1;
    }
    return 0;
}

static int div_digit(const Big *a, const Big *b, Big *scratch) {
    for (int q = 9; q >= 0; --q) {
        mul_small(scratch, b, (uint32_t)q);
        if (cmp_big(a, scratch) >= 0) return q;
    }
    return 0;
}

int main(int argc, char **argv) {
    int n = argc > 1 ? atoi(argv[1]) : 1000;
    int k = 1, i = 0;

    set_small(&n1, 4);
    set_small(&n2, 3);
    set_small(&d, 1);

    for (;;) {
        int q1 = div_digit(&n1, &d, &tmp);
        int q2 = div_digit(&n2, &d, &tmp);

        if (q1 == q2) {
            putchar('0' + q1);
            i++;
            if (i % 10 == 0) printf("\t:%d\n", i);
            if (i == n) break;

            mul_small(&t1, &d, (uint32_t)(10 * q1));
            mul_small(&u, &n1, 10);
            sub_big(&t2, &u, &t1);
            copy_big(&n1, &t2);

            mul_small(&u, &n2, 10);
            sub_big(&t2, &u, &t1);
            copy_big(&n2, &t2);
        } else {
            int k2 = k * 2;
            mul_small(&u, &n1, (uint32_t)(k2 - 1));
            add_big(&v, &n2, &n2);
            mul_small(&w, &n1, (uint32_t)(k - 1));
            add_big(&n1, &u, &v);
            mul_small(&u, &n2, (uint32_t)(k + 2));
            add_big(&n2, &w, &u);
            mul_small(&t1, &d, (uint32_t)(k2 + 1));
            copy_big(&d, &t1);
            k++;
        }
    }

    if (i % 10 != 0) printf("%*s\t:%d\n", 10 - (n % 10), "", n);
    return 0;
}
