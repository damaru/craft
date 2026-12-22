/* regex-redux, portable C implementation using POSIX extended regular
 * expressions (the benchmark's patterns fit POSIX ERE).
 */
#include <regex.h>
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

static void replace_all(const char *pat, const char *rep,
                        const char *src, size_t n,
                        char **out, size_t *out_len) {
    regex_t rx;
    if (regcomp(&rx, pat, REG_EXTENDED | REG_NEWLINE) != 0) {
        fprintf(stderr, "bad regex: %s\n", pat);
        exit(1);
    }
    size_t rlen = strlen(rep);
    size_t cap = n + 1024, len = 0;
    char *dst = malloc(cap);
    if (!dst) exit(1);
    size_t pos = 0;
    while (pos < n) {
        regmatch_t m;
        if (regexec(&rx, src + pos, 1, &m, 0) != 0) break;
        size_t a = pos + (size_t)m.rm_so;
        size_t b = pos + (size_t)m.rm_eo;
        size_t need = len + (a - pos) + rlen;
        while (need + 1 > cap) {
            cap *= 2;
            char *nd = realloc(dst, cap);
            if (!nd) exit(1);
            dst = nd;
        }
        memcpy(dst + len, src + pos, a - pos);
        len += a - pos;
        memcpy(dst + len, rep, rlen);
        len += rlen;
        pos = b;
        if (m.rm_so == m.rm_eo) pos++;
    }
    size_t need = len + (n - pos);
    while (need + 1 > cap) {
        cap *= 2;
        char *nd = realloc(dst, cap);
        if (!nd) exit(1);
        dst = nd;
    }
    memcpy(dst + len, src + pos, n - pos);
    len += n - pos;
    dst[len] = '\0';
    regfree(&rx);
    *out = dst;
    *out_len = len;
}

static long count_matches(const char *pat, const char *src, size_t n) {
    regex_t rx;
    if (regcomp(&rx, pat, REG_EXTENDED | REG_NEWLINE) != 0) {
        fprintf(stderr, "bad regex: %s\n", pat);
        exit(1);
    }
    long count = 0;
    size_t pos = 0;
    while (pos < n) {
        regmatch_t m;
        if (regexec(&rx, src + pos, 1, &m, 0) != 0) break;
        count++;
        size_t advance = (size_t)m.rm_eo;
        if (advance == 0) advance = 1;
        pos += advance;
    }
    regfree(&rx);
    return count;
}

int main(void) {
    static const char *const count_patterns[] = {
        "agggtaaa|tttaccct",
        "[cgt]gggtaaa|tttaccc[acg]",
        "a[act]ggtaaa|tttacc[agt]t",
        "ag[act]gtaaa|tttac[agt]ct",
        "agg[act]taaa|ttta[agt]cct",
        "aggg[acg]aaa|ttt[cgt]ccct",
        "agggt[cgt]aa|tt[acg]accct",
        "agggta[cgt]a|t[acg]taccct",
        "agggtaa[cgt]|[acg]ttaccct"
    };
    static const char *const replace_patterns[] = {
        "tHa[Nt]",
        "aND|caN|Ha[DS]|WaS",
        "a[NSt]|BY",
        "<[^>]*>",
        "\\|[^|][^|]*\\|"
    };
    static const char *const replacements[] = {
        "<4>", "<3>", "<2>", "|", "-"
    };

    size_t input_len = 0;
    char *input = read_all(&input_len);

    char *sequences = NULL;
    size_t seq_len = 0;
    replace_all(">.*\n|\n", "", input, input_len, &sequences, &seq_len);

    /* Count on the stripped sequence while replacements work on a copy. */
    char *cur = malloc(seq_len + 1);
    if (!cur) return 1;
    memcpy(cur, sequences, seq_len);
    cur[seq_len] = '\0';
    size_t cur_len = seq_len;
    for (size_t i = 0; i < sizeof(replace_patterns) / sizeof(replace_patterns[0]); ++i) {
        char *next = NULL;
        size_t next_len = 0;
        replace_all(replace_patterns[i], replacements[i], cur, cur_len, &next, &next_len);
        free(cur);
        cur = next;
        cur_len = next_len;
    }

    for (size_t i = 0; i < sizeof(count_patterns) / sizeof(count_patterns[0]); ++i) {
        printf("%s %ld\n", count_patterns[i], count_matches(count_patterns[i], sequences, seq_len));
    }
    printf("\n%zu\n%zu\n%zu\n", input_len, seq_len, cur_len);

    free(cur);
    free(sequences);
    free(input);
    return 0;
}
