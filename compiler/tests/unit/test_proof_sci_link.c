#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "base/arena.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "base/strbuf.h"
#include "driver/build.h"
#include "driver/link.h"
#include "proof/sci_laws.h"
#include "sema/sexp.h"

static void write_file_str(const char *path, const char *s) {
    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    fputs(s, f);
    fclose(f);
}

static void test_sci_laws_roundtrip(void) {
    Arena *a = arena_new();
    Sb sb;
    const char *deps[] = { "add_zero", "mul_one" };
    SciLawRec laws[2];
    SciLawsData in, out;
    SrcMap *sm;
    Diags *d;
    FileId fid;
    SexpDoc *doc;

    laws[0].name = "thm_a";
    laws[0].status = "proved";
    laws[0].assumes = deps;
    laws[0].nassumes = 2;
    laws[1].name = "thm_b";
    laws[1].status = "tested";
    laws[1].assumes = NULL;
    laws[1].nassumes = 0;

    in.prelude_sha256 = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    in.gate = "proved";
    in.laws = laws;
    in.nlaws = 2;

    sb_init(&sb);
    sci_laws_write(&in, a, &sb);
    assert(strstr(sb_str(&sb), "@laws") != NULL);
    assert(strstr(sb_str(&sb), "prelude-sha256") != NULL);
    assert(strstr(sb_str(&sb), "thm_a") != NULL);

    sm = srcmap_new();
    d = diags_new(sm);
    fid = srcmap_add(sm, "test.crafti", sb_str(&sb), sb.n);
    doc = sexp_doc_new_in(a);
    assert(sexp_read(doc, d, fid, sb_str(&sb), sb.n) != NULL);
    assert(doc->root && doc->root->kids);
    assert(sci_laws_parse(doc->root->kids, a, &out));
    assert(out.prelude_sha256 && strcmp(out.prelude_sha256, in.prelude_sha256) == 0);
    assert(out.gate && strcmp(out.gate, "proved") == 0);
    assert(out.nlaws == 2);
    assert(strcmp(out.laws[0].name, "thm_a") == 0);
    assert(strcmp(out.laws[0].status, "proved") == 0);
    assert(out.laws[0].nassumes == 2);
    assert(strcmp(out.laws[0].assumes[0], "add_zero") == 0);
    assert(strcmp(out.laws[0].assumes[1], "mul_one") == 0);
    assert(strcmp(out.laws[1].name, "thm_b") == 0);
    assert(strcmp(out.laws[1].status, "tested") == 0);

    sexp_doc_free(doc);
    diags_free(d);
    srcmap_free(sm);
    sb_free(&sb);
    arena_free(a);
}

static void test_lchk_proofdeps_and_gate(void) {
    char p1[128], p2[128];
    const char *paths[2];
    BuildPlan *plan;
    SrcMap *sm;
    Diags *d;
    LinkCtx lc;
    unsigned pid = (unsigned)getpid();

    snprintf(p1, sizeof p1, "/tmp/sc_m7_u1_%u.crafti", pid);
    snprintf(p2, sizeof p2, "/tmp/sc_m7_u2_%u.crafti", pid);
    paths[0] = p1;
    paths[1] = p2;

    /* Case 1: clean proved + proved-prelude under gate=proved -> both pass. */
    write_file_str(p1,
        "(sci 1\n"
        "  (@laws (prelude-sha256 \"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\")\n"
        "         (gate \"proved\")\n"
        "         (law \"l1\" \"proved\")))\n");
    write_file_str(p2,
        "(sci 1\n"
        "  (@laws (prelude-sha256 \"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\")\n"
        "         (gate \"proved\")\n"
        "         (law \"l2\" \"proved-prelude\" (assumes \"l1\"))))\n");

    plan = build_plan_from_ifaces(paths, 2);
    assert(plan != NULL);
    sm = srcmap_new();
    d = diags_new(sm);
    memset(&lc, 0, sizeof lc);
    lc.plan = plan;
    lc.d = d;
    assert(lchk_proofdeps(&lc) == 0);
    assert(lchk_gate(&lc) == 0);
    assert(diags_count(d, SEV_ERROR) == 0);
    diags_free(d);
    srcmap_free(sm);
    build_plan_free(plan);

    /* Case 2: u2 claims proved depending on assumed l1 in u1 -> proofdeps & gate fail. */
    write_file_str(p1,
        "(sci 1\n"
        "  (@laws (gate \"proved\")\n"
        "         (law \"l1\" \"assumed\")))\n");
    write_file_str(p2,
        "(sci 1\n"
        "  (@laws (gate \"proved\")\n"
        "         (law \"l2\" \"proved\" (assumes \"l1\"))))\n");

    plan = build_plan_from_ifaces(paths, 2);
    assert(plan != NULL);
    sm = srcmap_new();
    d = diags_new(sm);
    memset(&lc, 0, sizeof lc);
    lc.plan = plan;
    lc.d = d;
    assert(lchk_proofdeps(&lc) == 1);
    assert(lchk_gate(&lc) == 1);
    assert(diags_count(d, SEV_ERROR) >= 2);
    diags_free(d);
    srcmap_free(sm);
    build_plan_free(plan);

    remove(p1);
    remove(p2);
}

static void test_lchk_prelude_hash(void) {
    char p1[128], p2[128];
    const char *paths[2];
    BuildPlan *plan;
    SrcMap *sm;
    Diags *d;
    LinkCtx lc;
    unsigned pid = (unsigned)getpid();

    snprintf(p1, sizeof p1, "/tmp/sc_pre_u1_%u.crafti", pid);
    snprintf(p2, sizeof p2, "/tmp/sc_pre_u2_%u.crafti", pid);
    paths[0] = p1;
    paths[1] = p2;

    /* Both units record the same prelude/laws.craft digest. */
    write_file_str(p1,
        "(sci 1)\n"
        "(@laws (prelude-sha256 \"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\"))\n");
    write_file_str(p2,
        "(sci 1)\n"
        "(@laws (prelude-sha256 \"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\"))\n");
    plan = build_plan_from_ifaces(paths, 2);
    assert(plan != NULL);
    sm = srcmap_new();
    d = diags_new(sm);
    memset(&lc, 0, sizeof lc);
    lc.plan = plan;
    lc.d = d;
    assert(lchk_prelude(&lc) == 0);
    assert(diags_count(d, SEV_ERROR) == 0);
    diags_free(d);
    srcmap_free(sm);
    build_plan_free(plan);

    /* One unit with no @laws prelude hash cannot mix with a hashed unit. */
    write_file_str(p2, "(sci 1)\n(@unit (unit \"u2.craft\"))\n");
    plan = build_plan_from_ifaces(paths, 2);
    assert(plan != NULL);
    sm = srcmap_new();
    d = diags_new(sm);
    memset(&lc, 0, sizeof lc);
    lc.plan = plan;
    lc.d = d;
    assert(lchk_prelude(&lc) == 1);
    assert(diags_count(d, SEV_ERROR) == 1);
    diags_free(d);
    srcmap_free(sm);
    build_plan_free(plan);

    remove(p1);
    remove(p2);
}

int main(void) {
    test_sci_laws_roundtrip();
    test_lchk_proofdeps_and_gate();
    test_lchk_prelude_hash();
    printf("test_proof_sci_link: PASS\n");
    return 0;
}
