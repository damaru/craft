/* k-nucleotide, portable C11 implementation.
 * Reads FASTA from stdin, extracts the THREE sequence, and counts k-mers.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_all(size_t *out_len) {
    size_t cap = 16384, len = 0;
    char *buf = malloc(cap);
    if (!buf) exit(1);
    for (;;) {
        if (len == cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) { free(buf); exit(1); }
            buf = nb;
        }
        size_t n = fread(buf + len, 1, cap - len, stdin);
        len += n;
        if (n == 0) break;
    }
    *out_len = len;
    return buf;
}

static int base_index(unsigned char c) {
    switch (c) {
        case 'A': case 'a': return 0;
        case 'C': case 'c': return 1;
        case 'G': case 'g': return 2;
        case 'T': case 't': return 3;
        default: return -1;
    }
}

struct entry { unsigned code; int count; };

static int cmp_entry(const void *pa, const void *pb) {
    const struct entry *a = pa, *b = pb;
    if (a->count != b->count) return b->count - a->count;
    return (int)a->code - (int)b->code;
}

static void print_code(unsigned code, int k) {
    static const char bases[] = "ACGT";
    char s[4];
    for (int j = k - 1; j >= 0; --j) {
        s[j] = bases[code & 3u];
        code >>= 2;
    }
    s[k] = '\0';
    fputs(s, stdout);
}

int main(void) {
    size_t n = 0;
    char *input = read_all(&n);

    /* Locate the >THREE header and collect its sequence. */
    size_t cap = 4096, slen = 0;
    unsigned char *seq = malloc(cap);
    if (!seq) return 1;
    int in_three = 0;
    size_t pos = 0;
    while (pos < n) {
        size_t line_start = pos;
        while (pos < n && input[pos] != '\n') pos++;
        size_t line_end = pos;
        if (pos < n) pos++;
        if (line_start < line_end && input[line_start] == '>') {
            in_three = (line_end - line_start >= 6 &&
                        memcmp(input + line_start, ">THREE", 6) == 0 &&
                        (line_end - line_start == 6 || input[line_start + 6] == ' ' ||
                         input[line_start + 6] == '\r'));
            continue;
        }
        if (!in_three) continue;
        for (size_t i = line_start; i < line_end; ++i) {
            unsigned char c = (unsigned char)input[i];
            if (c == '\r' || c == '\n' || c == ' ' || c == '\t') continue;
            if (slen == cap) { cap *= 2; seq = realloc(seq, cap); if (!seq) return 1; }
            seq[slen++] = (unsigned char)toupper(c);
        }
    }

    for (int k = 1; k <= 2; ++k) {
        int nkeys = 1 << (2 * k);
        int *counts = calloc((size_t)nkeys, sizeof(int));
        long total = 0;
        for (size_t i = 0; i + (size_t)k <= slen; ++i) {
            unsigned code = 0;
            int ok = 1;
            for (int j = 0; j < k; ++j) {
                int b = base_index(seq[i + (size_t)j]);
                if (b < 0) { ok = 0; break; }
                code = (code << 2) | (unsigned)b;
            }
            if (ok) { counts[code]++; total++; }
        }
        struct entry *entries = malloc((size_t)nkeys * sizeof(*entries));
        int ne = 0;
        for (int code = 0; code < nkeys; ++code) {
            if (counts[code] > 0) {
                entries[ne].code = (unsigned)code;
                entries[ne].count = counts[code];
                ne++;
            }
        }
        qsort(entries, (size_t)ne, sizeof(*entries), cmp_entry);
        for (int i = 0; i < ne; ++i) {
            print_code(entries[i].code, k);
            printf(" %.3f\n", total ? (double)entries[i].count * 100.0 / (double)total : 0.0);
        }
        putchar('\n');
        free(entries);
        free(counts);
    }

    static const char *const queries[] = {
        "GGT", "GGTA", "GGTATT", "GGTATTTTAATT", "GGTATTTTAATTTATAGT"
    };
    for (size_t q = 0; q < sizeof(queries) / sizeof(queries[0]); ++q) {
        const char *pat = queries[q];
        size_t plen = strlen(pat);
        long count = 0;
        if (plen <= slen) {
            for (size_t i = 0; i + plen <= slen; ++i) {
                if (memcmp(seq + i, pat, plen) == 0) count++;
            }
        }
        printf("%ld\t%s\n", count, pat);
    }

    free(seq);
    free(input);
    return 0;
}
