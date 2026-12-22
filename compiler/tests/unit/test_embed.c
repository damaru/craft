#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "base/diag.h"
#include "ct/embed.h"
#include "ct/value.h"
#include "sema/fsutil.h"
#include "sema/sema.h"
#include "srcmap.h"

static char *mkdtemp_copy(const char *tag) {
    char tmpl[256];

    snprintf(tmpl, sizeof tmpl, "/tmp/craft-%s-XXXXXX", tag);
    return strdup(mkdtemp(tmpl));
}

static void put(const char *dir, const char *name, const void *p, size_t n) {
    char path[1024];
    FILE *f;

    snprintf(path, sizeof path, "%s/%s", dir, name);
    f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "cannot create %s\n", path);
        exit(2);
    }
    if (n)
        fwrite(p, 1, n, f);
    fclose(f);
}

static void mk_unit(Sema *s, Module *m, HirUnit *u, const char *dir, char *buf, size_t bn) {
    snprintf(buf, bn, "%s/u.craft", dir);
    memset(m, 0, sizeof *m);
    memset(u, 0, sizeof *u);
    m->real = buf;
    u->mod = m;
    u->file = srcmap_add(s->map, "u.craft", "", 0);
}

static int has_diag(Sema *s, unsigned code) {
    char *buf = NULL;
    size_t n = 0;
    FILE *f = open_memstream(&buf, &n);
    char pat[16];
    int found;

    diags_print(s->diags, f, false);
    fclose(f);
    snprintf(pat, sizeof pat, "E%03u:", code);
    found = strstr(buf, pat) != NULL;
    free(buf);
    return found;
}

static void test_success(const char *dir) {
    static const unsigned char bin[] = { 0x00, 0x01, 0xFF, 0x41 };
    static const char utf8[] = "h\xc3\xa9llo";
    static const char hello[] = "hello";
    char ubuf[1024], sha[65];
    Sema *s = sema_new(NULL);
    Module m;
    HirUnit u;
    Pos at;
    CtVal *v = NULL;

    mk_unit(s, &m, &u, dir, ubuf, sizeof ubuf);
    at = (Pos){ u.file, 0 };

    CHECK_EQ_INT(ct_embed(s, &u, "normal.bin", false, at, &v), 0);
    CHECK(v && v->k == CV_BYTES);
    CHECK_EQ_U64(v->as.s.n, sizeof hello - 1);
    CHECK(memcmp(v->as.s.p, hello, sizeof hello - 1) == 0);

    CHECK_EQ_INT(ct_embed(s, &u, "utf8.txt", true, at, &v), 0);
    CHECK(v && v->k == CV_STR);
    CHECK_EQ_U64(v->as.s.n, sizeof utf8 - 1);
    CHECK(memcmp(v->as.s.p, utf8, sizeof utf8 - 1) == 0);

    CHECK_EQ_INT(ct_embed(s, &u, "bin.dat", false, at, &v), 0);
    CHECK(v && v->k == CV_BYTES);
    CHECK_EQ_U64(v->as.s.n, sizeof bin);
    CHECK(memcmp(v->as.s.p, bin, sizeof bin) == 0);

    CHECK_EQ_INT(u.nembeds, 3);
    CHECK(u.embeds != NULL);
    if (u.embeds) {
        const EmbedRec *r = &u.embeds[0];

        CHECK_EQ_INT(r->root_kind, 0);
        CHECK_EQ_STR(r->rel, "normal.bin");
        CHECK_EQ_U64(r->len, sizeof hello - 1);
        fs_sha256_hex(hello, sizeof hello - 1, sha);
        CHECK_EQ_STR(r->sha, sha);
        CHECK_EQ_STR(u.embeds[2].rel, "bin.dat");
    }
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
    sema_free(s);
}

static void test_reject(const char *dir, const char *rel, bool as_str,
                        uint64_t max, unsigned code) {
    char ubuf[1024];
    Sema *s = sema_new(NULL);
    Module m;
    HirUnit u;
    Pos at;
    CtVal *v = NULL;

    mk_unit(s, &m, &u, dir, ubuf, sizeof ubuf);
    at = (Pos){ u.file, 0 };
    s->opts.embed_max = max;
    CHECK_EQ_INT(ct_embed(s, &u, rel, as_str, at, &v), 1);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);
    if (!has_diag(s, code))
        fprintf(stderr, "expected E%03u for '%s'\n", code, rel);
    CHECK(has_diag(s, code));
    CHECK_EQ_INT(u.nembeds, 0);
    sema_free(s);
}
/* The limit is enforced on the bytes that are actually read, not on the length
 * fstat reports: a procfs file has st_size 0 and real content, so a size check
 * alone passes however small the limit is and the whole file is embedded
 * (review 3.3d).  /proc is Linux-only, so the case runs only where it exists. */
static void test_limit_on_read_bytes(const char *dir) {
    char ubuf[1024];
    Sema *s = sema_new(NULL);
    Module m;
    HirUnit u;
    Pos at;
    CtVal *v = NULL;
    const char *allow[1];

    mk_unit(s, &m, &u, dir, ubuf, sizeof ubuf);
    at = (Pos){ u.file, 0 };
    allow[0] = "/proc";
    s->opts.embed_allow = allow;
    s->opts.nembed_allow = 1;
    s->opts.embed_max = 8;
    CHECK_EQ_INT(ct_embed(s, &u, "/proc/version", false, at, &v), 1);
    if (!has_diag(s, 613))
        fprintf(stderr, "expected E613 for /proc/version above the limit\n");
    CHECK(has_diag(s, 613));
    CHECK_EQ_INT(u.nembeds, 0);
    sema_free(s);
}

int main(void) {
    char *dir = mkdtemp_copy("embed");
    char *out = mkdtemp_copy("embed-out");
    char link[1024], target[1024];
    static const unsigned char big[] = { 1, 2, 3, 4, 5 };
    static const unsigned char bin[] = { 0x00, 0x01, 0xFF, 0x41 };

    put(dir, "normal.bin", "hello", 5);
    put(dir, "utf8.txt", "h\xc3\xa9llo", 6);
    put(dir, "bin.dat", bin, sizeof bin);
    put(dir, "big.bin", big, sizeof big);
    CHECK_EQ_INT(mkdir((snprintf(link, sizeof link, "%s/adir", dir), link), 0755), 0);

    put(out, "secret.txt", "outside", 7);
    snprintf(target, sizeof target, "%s/secret.txt", out);
    snprintf(link, sizeof link, "%s/link_out", dir);
    CHECK_EQ_INT(symlink(target, link), 0);

    test_success(dir);
    test_reject(dir, "nope", false, 0, 610);
    test_reject(dir, "adir", false, 0, 612);
    test_reject(dir, "big.bin", false, 4, 613);
    test_reject(dir, "link_out", false, 0, 611);
    test_reject(dir, "bin.dat", true, 0, 610);
    test_reject(dir, target, false, 0, 611);
    if (access("/proc/version", R_OK) == 0)
        test_limit_on_read_bytes(out);

    free(dir);
    free(out);
    TEST_MAIN_END()
}
