/* M4b B29: the `@sats` interface section round-trips Sat records (B11,
   iface_sats.c).

   The test drives the registered section callbacks directly: a fake writer
   (an Sb filled by the section writer) and a fake reader (the SexpNode parsed
   back from that text), so no interface file is touched.  The reader queues
   the records on the second Sema and `iface_sats_attach` turns them into
   table entries with `imported = true`, which is what the importer's
   coherence order relies on. */

#include "harness.h"

#include "base/strbuf.h"
#include "diag.h"
#include "intern.h"
#include "sema/gen_hir.h"
#include "sema/hir.h"
#include "sema/iface_sats.h"
#include "sema/interface.h"
#include "sema/reqs.h"
#include "sema/sci_doc.h"
#include "sema/sema.h"
#include "sema/sexp.h"

#include <string.h>

static SemaPlugin gen_plugins[1];

static Sema *mk_sema(void) {
    SemaOpts o;

    memset(&o, 0, sizeof o);
    gen_plugins[0] = generics_plugin;
    o.plugins = gen_plugins;
    o.nplugins = 1;
    return sema_new(&o);
}

static Sym sym_of(Sema *s, const char *name) {
    return intern(s->in, name, strlen(name));
}

/* A HirUnit with no source file: the section writer only compares the unit
   pointer of the satisfactions it writes. */
static HirUnit *fake_unit(Sema *s, const char *rel) {
    HirUnit *u = arena_alloc(s->arena, sizeof *u);

    memset(u, 0, sizeof *u);
    (void)rel;
    return u;
}

/* Registers requirement `name` with the given operation and law names (both
   NULL-terminated) so the writer can spell bindings and law lines, and the
   reader's `req_lookup` finds it by name. */
static ReqId reg_req(Sema *s, HirUnit *u, const char *name,
                     const char *const *ops, const char *const *laws) {
    GenCtx *g = gen_ctx(s);
    Req r;
    ReqOp *ov = NULL;
    ReqLaw *lv = NULL;
    uint32_t nops = 0, nlaws = 0, i;
    HirDef *d;

    while (ops && ops[nops])
        nops++;
    while (laws && laws[nlaws])
        nlaws++;
    d = hdef_new(s, DK_REQ, sym_of(s, name), (Pos){ 0, 0 }, u);
    memset(&r, 0, sizeof r);
    r.def = d;
    r.name = d->name;
    r.unit = (Unit)u;
    r.gen.owner = d;
    r.at = (Pos){ 0, 1 };
    if (nops) {
        ov = arena_alloc(s->arena, nops * sizeof *ov);
        memset(ov, 0, nops * sizeof *ov);
        for (i = 0; i < nops; i++) {
            ov[i].name = sym_of(s, ops[i]);
            ov[i].def = hdef_new(s, DK_REQ_OP, ov[i].name, (Pos){ 0, 0 }, u);
            ov[i].at = (Pos){ 0, 1 };
        }
        r.ops = ov;
    }
    r.nops = nops;
    if (nlaws) {
        lv = arena_alloc(s->arena, nlaws * sizeof *lv);
        memset(lv, 0, nlaws * sizeof *lv);
        for (i = 0; i < nlaws; i++) {
            lv[i].name = sym_of(s, laws[i]);
            lv[i].def = hdef_new(s, DK_LAW, lv[i].name, (Pos){ 0, 0 }, u);
            lv[i].at = (Pos){ 0, 1 };
        }
        r.laws = lv;
    }
    r.nlaws = nlaws;
    return req_add(g, &r);
}

/* Writes the section and returns the text (arena-owned through `out`). */
static const char *write_sats(Sema *s, HirUnit *u, Sb *out) {
    const IfaceKind *k = iface_kind_find("@sats");

    sb_init(out);
    if (!k || !k->write)
        return NULL;
    CHECK_EQ_INT(k->write(s, u, out), 0);
    return sb_str(out);
}

/* Queues the section text in `s2` and attaches it to a module whose unit is
   `u2`.  Returns the number of attached records, or -1 when the section did
   not parse. */
static int read_and_attach(Sema *s2, const char *text, size_t len) {
    const IfaceKind *k = iface_kind_find("@sats");
    SexpDoc *doc;
    Diags *dg;
    SexpNode *root, *section;
    Module *m;
    HirUnit *u2;
    SrcMap *map;
    int rc = 0;

    if (!k || !k->read || !text)
        return -1;
    map = srcmap_new();
    dg = diags_new(map);
    doc = sexp_doc_new();
    root = sexp_read(doc, dg, (FileId)0, text, len);
    if (!root || !root->kids) {
        sexp_doc_free(doc);
        diags_free(dg);
        srcmap_free(map);
        return -1;
    }
    section = root->kids;
    if (k->read(s2, NULL, section) != 0) {
        sexp_doc_free(doc);
        diags_free(dg);
        srcmap_free(map);
        return -1;
    }
    u2 = fake_unit(s2, "fake.craft");
    m = arena_alloc(s2->arena, sizeof *m);
    memset(m, 0, sizeof *m);
    m->rel = "fake.craft";
    m->unit = u2;
    rc = (int)iface_sats_attach(s2, m);
    sexp_doc_free(doc);
    diags_free(dg);
    srcmap_free(map);
    return rc;
}

int main(void) {
    static const char *const talk_ops[] = { "speak", NULL };
    static const char *const talk_laws[] = { "refl", NULL };
    Sema *s1, *s2;
    GenCtx *g1, *g2;
    HirUnit *u1;
    ReqId rid1 = 0, rid2 = 0;
    Sat sat;
    SatBind *binds;
    SatLaw *laws;
    SatClause *clauses;
    const Type **args;
    HirDef *satdef, *fndef;
    Sb out;
    const char *text;
    uint32_t added;
    const Sat *got;

    s1 = mk_sema();
    CHECK(s1 != NULL);
    if (!s1)
        TEST_MAIN_END();
    g1 = gen_ctx(s1);
    CHECK(g1 != NULL);
    u1 = fake_unit(s1, "fake.craft");
    rid1 = reg_req(s1, u1, "Talk", talk_ops, talk_laws);
    CHECK(rid1 != 0);

    satdef = hdef_new(s1, DK_SATISFY, 0, (Pos){ 0, 1 }, u1);
    fndef = hdef_new(s1, DK_FN, sym_of(s1, "dog_speak"), (Pos){ 0, 2 }, u1);
    args = arena_alloc(s1->arena, sizeof *args);
    args[0] = ty_prim(g1->tc, P_I32);
    binds = arena_alloc(s1->arena, sizeof *binds);
    memset(binds, 0, sizeof *binds);
    binds[0].op = 0;
    binds[0].fn = fndef;
    binds[0].at = (Pos){ 0, 2 };
    laws = arena_alloc(s1->arena, sizeof *laws);
    memset(laws, 0, sizeof *laws);
    laws[0].law = 0;
    laws[0].mode = LM_ASSUME;
    laws[0].at = (Pos){ 0, 3 };
    clauses = arena_alloc(s1->arena, sizeof *clauses);
    memset(clauses, 0, sizeof *clauses);
    clauses[0].op = 0;
    clauses[0].ensures = false;
    clauses[0].mode = LM_TEST;
    clauses[0].at = (Pos){ 0, 4 };

    memset(&sat, 0, sizeof sat);
    sat.def = satdef;
    sat.req = rid1;
    sat.unit = (Unit)u1;
    sat.gen.owner = satdef;
    sat.args = NULL;
    sat.nargs = 0;
    sat.is_unsafe = true;
    sat.may_dangle = 1;
    sat.binds = binds;
    sat.nbinds = 1;
    sat.laws = laws;
    sat.nlaws = 1;
    sat.clauses = clauses;
    sat.nclauses = 1;
    sat.at = (Pos){ 0, 1 };
    CHECK(sattab_add(g1, &sat) != 0);

    text = write_sats(s1, u1, &out);
    CHECK(text != NULL);
    if (!text) {
        sema_free(s1);
        TEST_MAIN_END();
    }
    fprintf(stderr, "TEXT=[%s] len=%zu\n", text, sb_len(&out));
    /* The writer spells every part of the record, including `unsafe`. */
    CHECK(strstr(text, "(@sats") != NULL);
    CHECK(strstr(text, "(sat \"Talk\"") != NULL);
    CHECK(strstr(text, "(bind dog_speak speak)") != NULL);
    CHECK(strstr(text, "(law refl assume)") != NULL);
    CHECK(strstr(text, "(clause speak requires test)") != NULL);
    CHECK(strstr(text, "(may-dangle 1)") != NULL);
    CHECK(strstr(text, "unsafe)") != NULL);

    /* A fresh Sema reads the text back; the record is queued and attached
       with the imported flag set, which is what an importer's table sees. */
    s2 = mk_sema();
    CHECK(s2 != NULL);
    if (s2) {
        g2 = gen_ctx(s2);
        u1 = fake_unit(s2, "fake.craft");
        rid2 = reg_req(s2, u1, "Talk", talk_ops, talk_laws);
        CHECK(rid2 != 0);
        CHECK_EQ_INT(sattab_count(g2), 0);
        added = read_and_attach(s2, sb_str(&out), sb_len(&out));
        CHECK_EQ_INT(added, 1);
        CHECK_EQ_INT(sattab_count(g2), 1);
        got = sat_get(g2, 1);
        CHECK(got != NULL);
        if (got) {
            CHECK_EQ_INT(got->req, rid2);
            CHECK_EQ_INT(got->nargs, 0);
            CHECK_EQ_INT(got->imported, 1);
            CHECK_EQ_INT(got->is_unsafe, 1);
            CHECK_EQ_INT(got->may_dangle, 1);
        }
        sema_free(s2);
    }
    sb_free(&out);
    sema_free(s1);
    TEST_MAIN_END()
}
