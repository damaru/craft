#include "harness.h"
#include "base/hash.h"
#include "driver/target.h"
#include "sema/hir.h"

/* M6's extra configuration-hash inputs are rendered by target_cc_canon and
 * cc_canon_extra.  M2's iface_config_hash is only declared in this tree
 * (no definition links), so the renderers that feed it are tested directly.
 * Exact expected text pins the output across process invocations. */

#define MAC "deadbeefdeadbeefdeadbeefdeadbeefdeadbeefdeadbeefdeadbeefdeadbeef"

static void cc_text(const CcInfo *cc, Sb *out) {
    sb_init(out);
    target_cc_canon(cc, out);
}

static void extra_text(Sb *out, int mode, const char *const *flags, size_t n,
                       bool restrict_on) {
    sb_init(out);
    cc_canon_extra(out, mode, flags, n, restrict_on);
}

static void text_hash(const Sb *b, char out[65]) {
    Sha256 c;
    uint8_t d[32];

    sha256_init(&c);
    sha256_update(&c, b->p, b->n);
    sha256_final(&c, d);
    sha256_hex(d, out);
}

static void base_cc(CcInfo *cc) {
    memset(cc, 0, sizeof *cc);
    cc->fam = CC_GCC;
    cc->path = (char *)"/usr/bin/gcc";
    cc->name = (char *)"gcc";
    cc->version = (char *)"13.2.0";
    memcpy(cc->macro_hash, MAC, sizeof cc->macro_hash);
}

int main(void) {
    Sb a, b;
    char ha[65], hb[65];
    CcInfo cc, alt;

    /* -- cc key: family, macro-set hash, version; key-sorted text. */
    base_cc(&cc);
    cc_text(&cc, &a);
    cc_text(&cc, &b);
    CHECK_EQ_STR(sb_str(&a), sb_str(&b));
    CHECK_EQ_STR(sb_str(&a),
                 "family=gcc\n"
                 "macro=" MAC "\n"
                 "version=13.2.0\n");
    sb_free(&a); sb_free(&b);

    /* The compiler path (and name) is excluded from the identity text. */
    alt = cc;
    alt.path = (char *)"/opt/other/bin/gcc";
    alt.name = (char *)"some-cc";
    cc_text(&cc, &a);
    cc_text(&alt, &b);
    CHECK_EQ_STR(sb_str(&a), sb_str(&b));
    sb_free(&a); sb_free(&b);

    /* Flipping each cc input changes the text and thus the hash. */
    cc_text(&cc, &a);
    text_hash(&a, ha);

    alt = cc; alt.fam = CC_CLANG;
    cc_text(&alt, &b); text_hash(&b, hb);
    CHECK(strcmp(sb_str(&a), sb_str(&b)) != 0);
    CHECK(strcmp(ha, hb) != 0);
    sb_free(&b);

    alt = cc; alt.version = (char *)"13.2.1";
    cc_text(&alt, &b); text_hash(&b, hb);
    CHECK(strcmp(sb_str(&a), sb_str(&b)) != 0);
    CHECK(strcmp(ha, hb) != 0);
    sb_free(&b);

    alt = cc; memcpy(alt.macro_hash, MAC, sizeof alt.macro_hash); alt.macro_hash[0] = 'x';
    CHECK(strcmp(sb_str(&a), sb_str(&b)) != 0);
    CHECK(strcmp(ha, hb) != 0);
    sb_free(&b);
    sb_free(&a);

    /* Missing fields render deterministically. */
    memset(&cc, 0, sizeof cc);
    cc_text(&cc, &a);
    cc_text(&cc, &b);
    CHECK_EQ_STR(sb_str(&a),
                 "family=unknown\n"
                 "macro=\n"
                 "version=unknown\n");
    CHECK_EQ_STR(sb_str(&a), sb_str(&b));
    sb_free(&a); sb_free(&b);

    /* -- fp key and restrict key: sorted (fp before restrict). */
    const char *flags[] = { "-ffp-contract=fast", "-fassociative-math" };
    extra_text(&a, FPM_CONTRACT, flags, 2, true);
    extra_text(&b, FPM_CONTRACT, flags, 2, true);
    CHECK_EQ_STR(sb_str(&a),
                 "fp=contract -ffp-contract=fast -fassociative-math\n"
                 "restrict=on\n");
    CHECK_EQ_STR(sb_str(&a), sb_str(&b));
    sb_free(&a); sb_free(&b);

    /* Flipping the fp mode, the flag list or restrict changes the text. */
    extra_text(&a, FPM_CONTRACT, flags, 2, true);
    text_hash(&a, ha);

    extra_text(&b, FPM_STRICT, flags, 2, true); text_hash(&b, hb);
    CHECK(strcmp(sb_str(&a), sb_str(&b)) != 0);
    CHECK(strcmp(ha, hb) != 0);
    sb_free(&b);

    extra_text(&b, FPM_CONTRACT, flags, 1, true); text_hash(&b, hb);
    CHECK(strcmp(sb_str(&a), sb_str(&b)) != 0);
    CHECK(strcmp(ha, hb) != 0);
    sb_free(&b);

    extra_text(&b, FPM_CONTRACT, flags, 0, true); text_hash(&b, hb);
    CHECK_EQ_STR(sb_str(&b), "fp=contract\nrestrict=on\n");
    CHECK(strcmp(ha, hb) != 0);
    sb_free(&b);

    extra_text(&b, FPM_CONTRACT, flags, 2, false); text_hash(&b, hb);
    CHECK(strcmp(sb_str(&a), sb_str(&b)) != 0);
    CHECK(strcmp(ha, hb) != 0);
    sb_free(&b);

    extra_text(&b, FPM_REASSOC, flags, 2, false);
    CHECK_EQ_STR(sb_str(&b),
                 "fp=reassoc -ffp-contract=fast -fassociative-math\n"
                 "restrict=off\n");
    sb_free(&b);

    /* Unknown mode and a null flag render as stable placeholders. */
    const char *nullf[] = { NULL };
    extra_text(&b, 99, nullf, 1, true);
    CHECK_EQ_STR(sb_str(&b), "fp=unknown \nrestrict=on\n");
    sb_free(&b);
    sb_free(&a);

    /* -- Combined input text is identical across calls and runs; its
     *    SHA-256 is pinned so a change in any byte is caught. */
    base_cc(&cc);
    cc_text(&cc, &a);
    extra_text(&b, FPM_CONTRACT, flags, 2, true);
    CHECK(sb_len(&a) > 0 && sb_len(&b) > 0);
    {
        Sb both;
        sb_init(&both);
        sb_putn(&both, a.p, a.n);
        sb_putn(&both, b.p, b.n);
        text_hash(&both, ha);
        sb_free(&both);
    }
    CHECK_EQ_STR(ha, "d4cce0bab926ac48f071dfca71f9b556d56de0c655bcbaf127e0e52dd2b38fd0");
    sb_free(&a); sb_free(&b);

    TEST_MAIN_END()
}
