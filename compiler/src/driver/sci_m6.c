#include <stdio.h>
#include "sci_m6.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "base/hash.h"
#include "driver/sumry.h"
#include "lower/mangle.h"
#include "base/intern.h"
#include "sci_fnsum.h"
#include "proof/sci_laws.h"
#include "sema/interface.h"
#include "sema/sci_doc.h"
#include "sema/sci_sections.h"
#include "syntax/ast.h"

int sci_ct_hidden_exports(Sema *s, const HirUnit *u, HirDefs *out);
void sci_ct_defs_free(HirDefs *ds);

static const char *dup_arena(Arena *a, const char *s) {
    return s ? arena_strndup(a, s, strlen(s)) : NULL;
}

static const char *layout_kind_name(LchkKind k) {
    switch (k) {
    case LC_WIDTH: return "width";
    case LC_SIZE: return "size";
    case LC_ALIGN: return "align";
    case LC_OFFSET: return "offset";
    }
    return "size";
}

static bool layout_kind_parse(const char *s, LchkKind *out) {
    if (!s)
        return false;
    if (strcmp(s, "width") == 0)
        *out = LC_WIDTH;
    else if (strcmp(s, "size") == 0)
        *out = LC_SIZE;
    else if (strcmp(s, "align") == 0)
        *out = LC_ALIGN;
    else if (strcmp(s, "offset") == 0)
        *out = LC_OFFSET;
    else
        return false;
    return true;
}

bool sci_layout_collect(const HirUnit *u, Arena *a,
                        SciLayoutRec **out, size_t *n) {
    SciLayoutRec *v;
    size_t i;
    uint32_t k;

    if (out)
        *out = NULL;
    if (n)
        *n = 0;
    if (!u || !a)
        return true;
    if (!u->nlayouts)
        return true;
    v = arena_alloc(a, (size_t)u->nlayouts * sizeof *v);
    for (i = 0, k = 0; k < u->nlayouts; k++) {
        const LayoutChk *c = &u->layouts[k];

        v[i].id = c->id;
        v[i].kind = c->kind;
        v[i].expect = c->expect;
        v[i].what = dup_arena(a, c->what ? c->what : "");
        v[i].c_expr = dup_arena(a, c->c_expr ? c->c_expr : "");
        i++;
    }
    if (out)
        *out = v;
    if (n)
        *n = i;
    return true;
}

bool sci_layout_parse(const SexpNode *section, Arena *a,
                      SciLayoutRec **out, size_t *n) {
    const SexpNode *r;
    SciLayoutRec *v;
    size_t cnt = 0, i = 0;

    if (out)
        *out = NULL;
    if (n)
        *n = 0;
    if (!section || !a || !sexp_is_atom(sexp_head(section), "@layout"))
        return false;
    for (r = section->kids ? section->kids->next : NULL; r; r = r->next)
        cnt++;
    v = cnt ? arena_alloc(a, cnt * sizeof *v) : NULL;
    for (r = section->kids ? section->kids->next : NULL; r; r = r->next) {
        size_t len = 0;
        const char *kind, *what, *expr;
        uint64_t idv = 0, expv = 0;

        if (r->kind != SEXP_LIST || !sexp_is_atom(sexp_head(r), "layout") ||
            sexp_child_count(r) != 6)
            return false;
        if (!sexp_u64(sexp_child(r, 1), &idv) || idv > UINT32_MAX)
            return false;
        kind = sexp_atom_text(sexp_child(r, 2), NULL);
        if (!layout_kind_parse(kind, &v[i].kind))
            return false;
        if (!sexp_u64(sexp_child(r, 3), &expv))
            return false;
        what = sexp_str_data(sexp_child(r, 4), &len);
        if (!what)
            return false;
        v[i].id = (unsigned)idv;
        v[i].expect = expv;
        v[i].what = arena_strndup(a, what, len);
        expr = sexp_str_data(sexp_child(r, 5), &len);
        if (!expr)
            return false;
        v[i].c_expr = arena_strndup(a, expr, len);
        i++;
    }
    if (out)
        *out = v;
    if (n)
        *n = i;
    return true;
}

static const char *def_kind_name(DefKind k) {
    switch (k) {
    case DK_FN: return "fn";
    case DK_CTFN: return "ctfn";
    case DK_METHOD: return "method";
    case DK_FOREIGN_FN: return "foreign-fn";
    case DK_FOREIGN_TYPE: return "foreign-type";
    case DK_STRUCT: return "struct";
    case DK_UNION: return "union";
    case DK_ENUM: return "enum";
    case DK_ALIAS: return "alias";
    case DK_CONST: return "const";
    case DK_VAR: return "var";
    case DK_REQ: return "protocol";
    case DK_REQ_OP: return "req-op";
    case DK_SATISFY: return "implement";
    case DK_LAW: return "law";
    case DK_TEST: return "test";
    case DK_VARIANT: return "variant";
    case DK_FIELD: return "field";
    case DK_MODULE: return "module";
    default: return "none";
    }
}

static bool is_c_definition(const HirDef *d) {
    if (!d)
        return false;
    if (d->kind == DK_FOREIGN_FN || d->kind == DK_FOREIGN_TYPE ||
        d->kind == DK_REQ || d->kind == DK_REQ_OP || d->kind == DK_SATISFY ||
        d->kind == DK_LAW || d->kind == DK_TEST || d->kind == DK_MODULE)
        return false;
    return d->kind == DK_FN || d->kind == DK_CTFN || d->kind == DK_METHOD ||
           d->kind == DK_CONST || d->kind == DK_VAR ||
           d->kind == DK_STRUCT || d->kind == DK_UNION ||
           d->kind == DK_ENUM || d->kind == DK_ALIAS;
}

static bool is_export_c(const HirDef *d) {
    if (d->flags & DF_EXPORT_C)
        return true;
    return d->ast && (d->ast->flags & NF_EXPORT) != 0;
}

static const char *hidden_cname(Arena *a, Sema *s, const HirDef *d) {
    const char *rel = (d && d->unit && d->unit->mod && d->unit->mod->rel)
                          ? d->unit->mod->rel : "";
    const char *nm = (s && s->in) ? intern_str(s->in, d->name, NULL) : "?";
    uint64_t h;
    char buf[256];

    if (!nm || !*nm)
        nm = "?";
    h = hash_combine(hash_bytes(rel, strlen(rel)), hash_bytes(nm, strlen(nm)));
    snprintf(buf, sizeof buf, "__craft_ct_%016llx_%s",
             (unsigned long long)h, nm);
    return arena_strndup(a, buf, strlen(buf));
}

static const char *mangled_cname(Arena *a, const char *rel, const HirDef *d,
                                 const char *name) {
    Mangler *m = mg_new(a);
    MangleKind k = d->kind == DK_METHOD ? MK_METHOD
                 : (d->kind == DK_STRUCT || d->kind == DK_UNION ||
                    d->kind == DK_ENUM || d->kind == DK_ALIAS) ? MK_TYPE
                 : MK_FN;
    const char *out;

    mg_unit_path(m, rel ? rel : "");
    if (d && d->kind == DK_METHOD) {
        const HirDef *recv = d->parent ? d->parent : d->as.fn.self_ty;
        Sym rsym = (recv && recv->name) ? recv->name : 0;

        if (!rsym && d->ast && d->ast->kind == NK_FN &&
            d->ast->a && d->ast->a->kind == NK_TYPE_HEAD)
            rsym = d->ast->a->name;
        if (rsym) {
            const char *rn = intern_str_any(rsym);
            if (rn && *rn)
                mg_comp(m, MK_TYPE, rn);
        }
    }
    mg_comp(m, k, name);
    out = mg_finish(m);
    return arena_strndup(a, out, strlen(out));
}

bool sci_cexports_collect(Sema *s, const HirUnit *u, Arena *a,
                          SciCExportRec **out, size_t *n) {
    HirDefs hid = { 0 };
    const char *rel;
    SciCExportRec *v;
    size_t i = 0, maxn;
    uint32_t k;

    if (out)
        *out = NULL;
    if (n)
        *n = 0;
    if (!u || !a)
        return true;
    rel = (u->mod && u->mod->rel) ? u->mod->rel : "";
    memset(&hid, 0, sizeof hid);
    if (s && sci_ct_hidden_exports(s, u, &hid) != 0) {
        if (hid.v)
            sci_ct_defs_free(&hid);
        return false;
    }
    maxn = (size_t)u->items.n + (size_t)hid.n;
    v = maxn ? arena_alloc(a, maxn * sizeof *v) : NULL;
    for (k = 0; k < u->items.n; k++) {
        HirDef *d = u->items.v[k];
        const char *nm, *cn;
        bool pub, mainfn;

        if (!d || !is_c_definition(d))
            continue;
        pub = (d->flags & DF_PUB) != 0;
        nm = (s && s->in) ? intern_str(s->in, d->name, NULL) : "?";
        if (!nm || !*nm)
            nm = "?";
        mainfn = d->kind == DK_FN && strcmp(nm, "main") == 0;
        if (!pub && !mainfn)
            continue;
        if (is_export_c(d) || mainfn)
            cn = dup_arena(a, nm);
        else if ((d->kind == DK_FN || d->kind == DK_CTFN ||
                  d->kind == DK_METHOD) && d->as.fn.cname && *d->as.fn.cname)
            cn = dup_arena(a, d->as.fn.cname);
        else
            cn = mangled_cname(a, rel, d, nm);
        v[i].name = dup_arena(a, nm);
        v[i].kind = def_kind_name(d->kind);
        v[i].cname = cn;
        v[i].pub = pub;
        v[i].hidden = false;
        i++;
    }
    for (k = 0; k < hid.n; k++) {
        HirDef *d = hid.v[k];
        const char *nm;

        if (!d)
            continue;
        nm = (s && s->in) ? intern_str(s->in, d->name, NULL) : "?";
        if (!nm || !*nm)
            nm = "?";
        v[i].name = dup_arena(a, nm);
        v[i].kind = def_kind_name(d->kind);
        v[i].cname = hidden_cname(a, s, d);
        v[i].pub = false;
        v[i].hidden = true;
        i++;
    }
    if (hid.v)
        sci_ct_defs_free(&hid);
    if (out)
        *out = v;
    if (n)
        *n = i;
    return true;
}

bool sci_cexports_parse(const SexpNode *section, Arena *a,
                        SciCExportRec **out, size_t *n) {
    const SexpNode *r;
    SciCExportRec *v;
    size_t cnt = 0, i = 0;

    if (out)
        *out = NULL;
    if (n)
        *n = 0;
    if (!section || !a || !sexp_is_atom(sexp_head(section), "@cexports"))
        return false;
    for (r = section->kids ? section->kids->next : NULL; r; r = r->next)
        cnt++;
    v = cnt ? arena_alloc(a, cnt * sizeof *v) : NULL;
    for (r = section->kids ? section->kids->next : NULL; r; r = r->next) {
        const char *nm, *kind, *cn;
        size_t cnlen = 0;
        size_t cc, j;
        bool pub = false, hidden = false;

        if (r->kind != SEXP_LIST || !sexp_is_atom(sexp_head(r), "cexport"))
            return false;
        cc = sexp_child_count(r);
        if (cc < 4 || cc > 6)
            return false;
        nm = sexp_atom_text(sexp_child(r, 1), NULL);
        kind = sexp_atom_text(sexp_child(r, 2), NULL);
        cn = sexp_str_data(sexp_child(r, 3), &cnlen);
        if (!nm || !*nm || !kind || !*kind || !cn)
            return false;
        for (j = 4; j < cc; j++) {
            if (sexp_is_atom(sexp_child(r, j), "pub") && !pub)
                pub = true;
            else if (sexp_is_atom(sexp_child(r, j), "hidden") && !hidden)
                hidden = true;
            else
                return false;
        }
        v[i].name = arena_strndup(a, nm, strlen(nm));
        v[i].kind = arena_strndup(a, kind, strlen(kind));
        v[i].cname = arena_strndup(a, cn, cnlen);
        v[i].pub = pub;
        v[i].hidden = hidden;
        i++;
    }
    if (out)
        *out = v;
    if (n)
        *n = i;
    return true;
}

/* ---- section callbacks ---- */

static int layout_write(Sema *s, const HirUnit *u, Sb *out) {
    Arena *a = arena_new();
    SciLayoutRec *recs = NULL;
    size_t n = 0, i;
    SexpNode **kids;
    SexpNode *form;

    (void)s;
    if (!sci_layout_collect(u, a, &recs, &n)) {
        arena_free(a);
        return 1;
    }
    if (!n) {
        arena_free(a);
        return 0;
    }
    kids = arena_alloc(a, (n + 1) * sizeof *kids);
    kids[0] = sexp_make_atom(a, "@layout");
    for (i = 0; i < n; i++) {
        SexpNode *k[6];
        char idb[24], expb[24];

        snprintf(idb, sizeof idb, "%u", recs[i].id);
        snprintf(expb, sizeof expb, "%llu",
                 (unsigned long long)recs[i].expect);
        k[0] = sexp_make_atom(a, "layout");
        k[1] = sexp_make_atom(a, idb);
        k[2] = sexp_make_atom(a, layout_kind_name(recs[i].kind));
        k[3] = sexp_make_atom(a, expb);
        k[4] = sexp_make_string(a, recs[i].what ? recs[i].what : "",
                                recs[i].what ? strlen(recs[i].what) : 0);
        k[5] = sexp_make_string(a, recs[i].c_expr ? recs[i].c_expr : "",
                                recs[i].c_expr ? strlen(recs[i].c_expr) : 0);
        kids[i + 1] = sexp_make_list(a, k, 6);
    }
    form = sexp_make_list(a, kids, n + 1);
    sexp_write(out, form);
    sb_putc(out, '\n');
    arena_free(a);
    return 0;
}

static int layout_read(Sema *s, Module *m, const SexpNode *section) {
    Arena *a = arena_new();
    SciLayoutRec *recs = NULL;
    size_t n = 0;
    bool ok = sci_layout_parse(section, a, &recs, &n);

    (void)s;
    (void)m;
    (void)recs;
    arena_free(a);
    return ok ? 0 : 1;
}

static int cexports_write(Sema *s, const HirUnit *u, Sb *out) {
    Arena *a = arena_new();
    SciCExportRec *recs = NULL;
    size_t n = 0, i;
    SexpNode **kids;
    SexpNode *form;

    if (!sci_cexports_collect(s, u, a, &recs, &n)) {
        arena_free(a);
        return 1;
    }
    if (!n) {
        arena_free(a);
        return 0;
    }
    kids = arena_alloc(a, (n + 1) * sizeof *kids);
    kids[0] = sexp_make_atom(a, "@cexports");
    for (i = 0; i < n; i++) {
        SexpNode *k[6];
        size_t nk = 0;

        k[nk++] = sexp_make_atom(a, "cexport");
        k[nk++] = sexp_make_atom(a, recs[i].name ? recs[i].name : "?");
        k[nk++] = sexp_make_atom(a, recs[i].kind ? recs[i].kind : "none");
        k[nk++] = sexp_make_string(a, recs[i].cname ? recs[i].cname : "",
                                   recs[i].cname ? strlen(recs[i].cname) : 0);
        if (recs[i].pub)
            k[nk++] = sexp_make_atom(a, "pub");
        if (recs[i].hidden)
            k[nk++] = sexp_make_atom(a, "hidden");
        kids[i + 1] = sexp_make_list(a, k, nk);
    }
    form = sexp_make_list(a, kids, n + 1);
    sexp_write(out, form);
    sb_putc(out, '\n');
    arena_free(a);
    return 0;
}

static int cexports_read(Sema *s, Module *m, const SexpNode *section) {
    Arena *a = arena_new();
    SciCExportRec *recs = NULL;
    size_t n = 0;
    bool ok = sci_cexports_parse(section, a, &recs, &n);

    (void)s;
    (void)m;
    (void)recs;
    arena_free(a);
    return ok ? 0 : 1;
}

static bool register_one(const char *section, IfaceWriteFn w, IfaceReadFn r) {
    const IfaceKind *k = iface_kind_find(section);

    if (k)
        return k->write == w && k->read == r;
    return iface_register_kind(section, w, r) == 0;
}

void sci_m6_register(void) {
    (void)register_one(SCI_SECTION_LAYOUT, layout_write, layout_read);
    (void)register_one(SCI_SECTION_CEXPORTS, cexports_write, cexports_read);
    (void)sci_fnsum_register();
    (void)sci_laws_register();
}
