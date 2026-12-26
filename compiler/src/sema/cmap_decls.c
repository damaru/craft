/* C declarations to foreign HirDefs (cdecl.h, sema f09).

   The type mapping of §13.2/§13.3 lives in cmap_types.c; this file decides
   what a whole declaration becomes:

     function DK_FOREIGN_FN, unsafe (a call is allowed only inside
                       `unsafe`, §13.3), exact C name, variadic when the C
                       prototype ends in `...`
     struct/union tag `struct_X` / `union_X`. A complete aggregate whose
                       members all map is a transparent foreign aggregate
                       (DK_STRUCT/DK_UNION with its fields); an incomplete one,
                       one with a bit-field or a flexible array member, or one
                       with a member of unmapped type is opaque (DK_FOREIGN_TYPE,
                       Q74). One with a vector member (Q202) is not translated
                       at all: E402 and the untranslated list.
     enum tag `enum_X` as an alias of the compatible integer type
                       (`DK_ALIAS`), its enumerators as `const`s.
     typedef `DK_ALIAS` of the mapped type, keeping the C typedef
                       name (Q74); a typedef of an opaque type is itself opaque.
                       The <stdint.h>/<stddef.h> names have a primitive of
                       their own (`size_t` is `usize`) and get no declaration.
     enumerator `const NAME: T = v`, T the enum's compatible integer type
     extern variable DK_VAR of the mapped type

   Every declaration is a *foreign* declaration: DF_FOREIGN | DF_CINCLUDE.
   Nothing here reports E209 (a prelude-name clash): the partition of the
   translated declarations into the names that enter scope and the ones the
   prelude reserves is cinclude.c's.

   A declaration the mapping refuses is recorded in the untranslated list with
   the reason, never approximated. */

#include "cinclude_int.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ct/value.h"
#include "prelude.h"
#include "scope.h"
#include "sema.h"

enum { ST_NEW = 0, ST_BUSY, ST_OK, ST_OPAQUE, ST_UNTRANS };

typedef struct TagEnt { CTag *tag; HirDef *def; int state; bool emitted; } TagEnt;
typedef struct TdEnt { Sym name; CDecl *decl; HirDef *def; int state; bool emitted; } TdEnt;

typedef struct DecCtx {
    Sema *s;
    const TargetCfg *cfg;
    const char *hdr;
    Pos at;
    CUnit *u;
    CMapEnv env;
    TagEnt *tags;
    uint32_t ntags;
    TdEnt *tds;
    uint32_t ntds;
    HirDefs *out;
    HirDef **out_buf;
    uint32_t out_n, out_cap;
    CIncUntrSet *untr;
    /* the names already handed out, for a header that declares one name twice */
    Sym *seen_names;
    HirDef **seen_defs;
    uint32_t nseen, capseen;
} DecCtx;

/* ------------------------------------------------------------- primitives */

HirTy *cinc_prim_ty(Sema *s, const char *name) {
    HirDef *d;
    HirTy *t;

    if (!s || !name)
        return NULL;
    d = prelude_prim(s, intern(s->in, name, strlen(name)));
    if (!d)
        return NULL;
    t = hty_new(s, HT_NAME, (Pos){ 0, 0 });
    t->def = d;
    return t;
}

bool cinc_prim_width(const TargetCfg *cfg, const char *name, int *bits, bool *sgn) {
    static const struct { const char *n; int idx; bool sgn; int fixed; } tbl[] = {
        { "bool", 8, false, 8 },
        { "i8", -1, true, 8 }, { "i16", -1, true, 16 },
        { "i32", -1, true, 32 }, { "i64", -1, true, 64 },
        { "u8", -1, false, 8 }, { "u16", -1, false, 16 },
        { "u32", -1, false, 32 }, { "u64", -1, false, 64 },
        { "usize", 10, false, 0 }, { "isize", 11, true, 0 },
        { "c_char", 12, true, 0 }, { "c_schar", 12, true, 0 }, { "c_uchar", 12, false, 0 },
        { "c_short", 13, true, 0 }, { "c_ushort", 13, false, 0 },
        { "c_int", 14, true, 0 }, { "c_uint", 14, false, 0 },
        { "c_long", 15, true, 0 }, { "c_ulong", 15, false, 0 },
        { "c_longlong", 16, true, 0 }, { "c_ulonglong", 16, false, 0 },
        { "c_ssize", 17, true, 0 },
        { NULL, 0, false, 0 }
    };
    uint32_t i;

    if (!name)
        return false;
    for (i = 0; tbl[i].n; i++) {
        if (strcmp(tbl[i].n, name) != 0)
            continue;
        *sgn = tbl[i].sgn;
        if (strcmp(name, "c_char") == 0 && cfg)
            *sgn = cfg->c_char_signed;
        if (tbl[i].fixed) {
            *bits = tbl[i].fixed;
            return true;
        }
        if (cfg && cfg->prim[tbl[i].idx].size)
            *bits = (int)(cfg->prim[tbl[i].idx].size * 8);
        else if (tbl[i].idx == 8)
            *bits = 8;
        else if (tbl[i].idx == 13)
            *bits = 16;
        else if (tbl[i].idx == 14)
            *bits = 32;
        else if (tbl[i].idx == 16)
            *bits = 64;
        else
            *bits = 64;
        return true;
    }
    return false;
}

HirExpr *cinc_int_expr(Sema *s, int64_t v, Pos at) {
    HirExpr *e = hexpr_new(s, HX_INT, at);

    e->lit.u.i.base = 10;
    if (v < 0) {
        HirExpr *u = hexpr_new(s, HX_UNARY, at);

        e->lit.u.i.mag = (uint64_t)(-(v + 1)) + 1u;
        u->op = UN_NEG;
        u->a = e;
        return u;
    }
    e->lit.u.i.mag = (uint64_t)v;
    return e;
}

struct CtVal *cinc_int_cval(Sema *s, int64_t v, int bits, bool sgn) {
    CtVal *val = arena_alloc(s->arena, sizeof *val);

    val->k = CV_INT;
    val->bits = (int8_t)bits;
    val->sgn = sgn;
    val->as.i = v;
    return val;
}

/* Keep a value in `bits` bits; an unsigned value stays a bit pattern. */
static int64_t width_value(int64_t v, int bits, bool sgn) {
    uint64_t mask, u;

    if (bits <= 0 || bits >= 64)
        return v;
    mask = (1ull << bits) - 1ull;
    u = (uint64_t)v & mask;
    if (sgn && (u & (1ull << (bits - 1))))
        return (int64_t)(u | ~mask);
    return (int64_t)u;
}

/* --------------------------------------------------------------- the table */

static void defs_push(DecCtx *c, HirDef *d) {
    if (c->out_n == c->out_cap) {
        uint32_t nc = c->out_cap ? c->out_cap * 2 : 64;

        c->out_buf = xrealloc(c->out_buf, (size_t)nc * sizeof *c->out_buf);
        c->out_cap = nc;
    }
    c->out_buf[c->out_n++] = d;
}

static TagEnt *tag_find(DecCtx *c, CTag *tag) {
    for (uint32_t i = 0; i < c->ntags; i++)
        if (c->tags[i].tag == tag)
            return &c->tags[i];
    return NULL;
}

static TdEnt *td_find(DecCtx *c, Sym name) {
    for (uint32_t i = 0; i < c->ntds; i++)
        if (c->tds[i].name == name)
            return &c->tds[i];
    return NULL;
}

static HirDef *seen_find(DecCtx *c, Sym name) {
    for (uint32_t i = 0; i < c->nseen; i++)
        if (c->seen_names[i] == name)
            return c->seen_defs[i];
    return NULL;
}

static HirDef *dec_decl_for(void *ctx, CType *t) {
    DecCtx *c = ctx;

    if (!c || !t)
        return NULL;
    if ((t->kind == CTY_STRUCT || t->kind == CTY_UNION || t->kind == CTY_ENUM) &&
        t->tag) {
        TagEnt *e = tag_find(c, t->tag);

        if (e && e->state != ST_UNTRANS)
            return e->def;
        return NULL;
    }
    if (t->kind == CTY_TYPEDEF && t->name) {
        TdEnt *e = td_find(c, t->name);

        if (e && e->state != ST_UNTRANS)
            return e->def;
        return NULL;
    }
    return NULL;
}

/* The name of a tag: struct_X, union_X, enum_X. */
static Sym tag_safe_sym(DecCtx *c, CTag *tag) {
    char buf[512];
    const char *base = tag->name ? intern_str(c->s->in, tag->name, NULL) : NULL;

    if (!base) {
        const char *kw = tag->kind == CTY_STRUCT ? "cinc_anon_struct_"
                         : tag->kind == CTY_UNION ? "cinc_anon_union_"
                         : "cinc_anon_enum_";

        snprintf(buf, sizeof buf, "%s%u", kw, (unsigned)tag->id);
        return intern(c->s->in, buf, strlen(buf));
    }
    {
        const char *kw = tag->kind == CTY_STRUCT ? "struct_"
                         : tag->kind == CTY_UNION ? "union_" : "enum_";

        snprintf(buf, sizeof buf, "%s%s", kw, base);
    }
    return intern(c->s->in, buf, strlen(buf));
}

/* The exact C spelling of a cinclude'd tag: `struct X`, `union X` or
   `enum X`. The name is struct_X etc.; the C output uses the tag. */
static const char *tag_c_name(DecCtx *c, CTag *tag) {
    const char *base;
    const char *kw;
    size_t bl, kl;
    char *out;

    if (!tag->name) {
        const char *syn = intern_str(c->s->in, tag_safe_sym(c, tag), NULL);

        return arena_strndup(c->s->arena, syn ? syn : "", syn ? strlen(syn) : 0);
    }
    base = intern_str(c->s->in, tag->name, NULL);
    kw = tag->kind == CTY_STRUCT ? "struct "
         : tag->kind == CTY_UNION ? "union " : "enum ";
    bl = base ? strlen(base) : 0;
    kl = strlen(kw);
    out = arena_alloc(c->s->arena, kl + bl + 1);
    memcpy(out, kw, kl);
    if (bl)
        memcpy(out + kl, base, bl);
    out[kl + bl] = 0;
    return out;
}

static const char *enum_prim_name(DecCtx *c, CTag *tag) {
    CType *u = tag && tag->underlying ? ctype_resolve(tag->underlying) : NULL;
    const char *n = u ? cmap_prim_name(u->kind) : NULL;

    (void)c;

    if (!n && u && u->kind == CTY_BOOL)
        n = "bool";
    return n ? n : "c_int";
}

/* ---------------------------------------------------- type state machinery */

static int type_map(DecCtx *c, CType *t, HirTy **out_ty, const char **why);
static int tag_resolve(DecCtx *c, TagEnt *e);
static int td_resolve(DecCtx *c, TdEnt *e);

static int td_state_of(DecCtx *c, CType *t) {
    TdEnt *e;

    if (!t || t->kind != CTY_TYPEDEF || !t->name)
        return ST_OK;
    e = td_find(c, t->name);
    if (!e)
        return ST_OK;
    return td_resolve(c, e);
}

/* The state after cmap_ctype said CMAP_TYPE: a complete aggregate whose
   members include an opaque one still maps to its name, but it is opaque. */
static int type_state(DecCtx *c, CType *t, const char **why) {
    CType *r;
    int td = td_state_of(c, t);

    if (td == ST_UNTRANS) {
        if (why)
            *why = "a typedef of an untranslated type";
        return ST_UNTRANS;
    }
    if (td == ST_OPAQUE) {
        if (why)
            *why = "a typedef of an opaque type (Q74)";
        return ST_OPAQUE;
    }
    r = ctype_resolve(t);
    if (!r) {
        if (why)
            *why = "a typedef cycle";
        return ST_OPAQUE;
    }
    if (r->kind == CTY_STRUCT || r->kind == CTY_UNION) {
        if (r->tag) {
            TagEnt *te = tag_find(c, r->tag);

            if (!te) {
                if (why)
                    *why = "an aggregate with no declaration";
                return ST_OPAQUE;
            }
            return tag_resolve(c, te);
        }
        if (t->kind == CTY_TYPEDEF)
            return ST_OK;                 /* the typedef names the aggregate */
        if (why)
            *why = "an unnamed aggregate (Q74)";
        return ST_OPAQUE;
    }
    return ST_OK;
}

/* Maps one C type, then checks the aggregate/typedef state the type mapping
   alone cannot see. On ST_OK *out_ty is the type. */
static int type_map(DecCtx *c, CType *t, HirTy **out_ty, const char **why) {
    CMapRes r;
    int st;
    const char *w = NULL;

    if (out_ty)
        *out_ty = NULL;
    if (!t) {
        if (why)
            *why = "no type";
        return ST_UNTRANS;
    }
    r = cmap_ctype(c->s, c->cfg, t, &c->env);
    if (r.vec) {
        if (why)
            *why = r.why ? r.why : "a GCC/Clang vector type (Q202)";
        return ST_UNTRANS;
    }
    if (r.kind == CMAP_UNTRANSLATABLE) {
        if (why)
            *why = r.why ? r.why : "a C type with no Craft mapping";
        return ST_UNTRANS;
    }
    if (r.kind == CMAP_OPAQUE) {
        if (why)
            *why = r.why ? r.why : "an opaque C type (Q74)";
        return ST_OPAQUE;
    }
    st = type_state(c, t, &w);
    if (st != ST_OK) {
        if (why)
            *why = w ? w : "a type that is not transparent";
        return st;
    }
    if (out_ty)
        *out_ty = r.ty;
    return ST_OK;
}

static int member_state(DecCtx *c, const CMember *m, const char **why) {
    int st;
    bool vec = false;

    if (!m || !m->name || m->anon) {
        if (why)
            *why = "an anonymous member";
        return ST_OPAQUE;
    }
    if (m->has_bits) {
        if (why)
            *why = "a bit-field";
        return ST_OPAQUE;
    }
    {
        CMapRes r = cmap_ctype(c->s, c->cfg, m->ty, &c->env);

        vec = r.vec;
    }
    st = type_map(c, m->ty, NULL, why);
    /* A member that does not map makes the aggregate opaque (Q74); only a
       vector member makes it untranslated (Q202). */
    if (st == ST_UNTRANS && !vec) {
        if (why && !*why)
            *why = "a member of unmapped type";
        st = ST_OPAQUE;
    }
    return st;
}

static void fill_aggregate(DecCtx *c, HirDef *d, CTag *tag) {
    Sema *s = c->s;
    HirScope *members = d->as.agg.members;
    uint32_t n = tag->nmembers;

    if (!members) {
        members = scope_new(s, NULL, 5);
        d->as.agg.members = members;
    }
    d->kind = tag->kind == CTY_UNION ? DK_UNION : DK_STRUCT;
    d->as.agg.fields.v = n ? arena_alloc(s->arena, n * sizeof *d->as.agg.fields.v) : NULL;
    d->as.agg.fields.n = 0;
    for (uint32_t i = 0; i < n; i++) {
        const CMember *m = &tag->members[i];
        HirDef *f;
        HirTy *ft = NULL;

        if (type_map(c, m->ty, &ft, NULL) != ST_OK || !ft)
            continue;                     /* cannot happen: the state pass checked */
        f = hdef_new(s, DK_FIELD, m->name, c->at, NULL);
        f->parent = d;
        f->flags |= DF_PUB;
        f->as.field.ty = ft;
        scope_declare(members, f);
        d->as.agg.fields.v[d->as.agg.fields.n++] = f;
    }
}

/* A complete aggregate or enum tag. Fills the declaration's kind when the
   aggregate is transparent; an opaque one keeps DK_FOREIGN_TYPE. */
static int tag_resolve(DecCtx *c, TagEnt *e) {
    CTag *tag;
    int st = ST_OK;

    if (!e)
        return ST_OPAQUE;
    if (e->state != ST_NEW && e->state != ST_BUSY)
        return e->state;
    if (e->state == ST_BUSY) {
        e->state = ST_OPAQUE;             /* a by-value cycle: cannot happen in C */
        return ST_OPAQUE;
    }
    e->state = ST_BUSY;
    tag = e->tag;
    if (tag->kind == CTY_ENUM) {
        e->state = ST_OK;
        return ST_OK;
    }
    if (!tag->complete) {
        e->state = ST_OPAQUE;
        return ST_OPAQUE;
    }
    if (tag->has_vector) {
        e->state = ST_UNTRANS;
        return ST_UNTRANS;
    }
    if (tag->has_bitfield || tag->has_flex) {
        e->state = ST_OPAQUE;
        return ST_OPAQUE;
    }
    for (uint32_t i = 0; i < tag->nmembers; i++) {
        int ms = member_state(c, &tag->members[i], NULL);

        if (ms == ST_UNTRANS) {
            st = ST_UNTRANS;
            break;
        }
        if (ms != ST_OK) {
            st = ST_OPAQUE;
            break;
        }
    }
    if (st == ST_OK && e->def)
        fill_aggregate(c, e->def, tag);
    e->state = st;
    return st;
}

/* A typedef of an anonymous struct/union: the typedef name is the type. */
static int anon_agg_resolve(DecCtx *c, TdEnt *e, CTag *tag) {
    if (!tag || !tag->complete) {
        e->state = ST_OPAQUE;
        return ST_OPAQUE;
    }
    if (tag->has_vector) {
        e->state = ST_UNTRANS;
        return ST_UNTRANS;
    }
    if (tag->has_bitfield || tag->has_flex) {
        e->state = ST_OPAQUE;
        return ST_OPAQUE;
    }
    for (uint32_t i = 0; i < tag->nmembers; i++) {
        int ms = member_state(c, &tag->members[i], NULL);

        if (ms == ST_UNTRANS) {
            e->state = ST_UNTRANS;
            return ST_UNTRANS;
        }
        if (ms != ST_OK) {
            e->state = ST_OPAQUE;
            return ST_OPAQUE;
        }
    }
    fill_aggregate(c, e->def, tag);
    e->state = ST_OK;
    return ST_OK;
}

static void alias_to(HirDef *d, HirTy *target) {
    d->kind = DK_ALIAS;
    d->as.alias.target = target;
    d->as.alias.head = hty_head(target);
    if (!d->as.alias.head && target && target->kind == HT_NAME)
        d->as.alias.head = target->def;
}

static int td_resolve(DecCtx *c, TdEnt *e) {
    CType *of;
    HirTy *mapped = NULL;
    const char *why = NULL;
    int st;

    if (!e)
        return ST_OK;
    if (e->state != ST_NEW && e->state != ST_BUSY)
        return e->state;
    if (e->state == ST_BUSY) {
        e->state = ST_OPAQUE;
        return ST_OPAQUE;
    }
    e->state = ST_BUSY;
    if (!e->decl || !e->decl->ty || e->decl->ty->kind != CTY_TYPEDEF) {
        e->state = ST_OPAQUE;
        return ST_OPAQUE;
    }
    if (!e->def) {                        /* a stdint/stddef name: the mapping knows it */
        e->state = ST_OK;
        return ST_OK;
    }
    of = e->decl->ty->of;
    if (!of) {
        e->state = ST_UNTRANS;
        return ST_UNTRANS;
    }
    if (of->kind == CTY_STRUCT || of->kind == CTY_UNION) {
        CTag *tag = of->tag;

        if (!tag || !tag->name)
            return anon_agg_resolve(c, e, tag);
        {
            TagEnt *te = tag_find(c, tag);

            st = tag_resolve(c, te);
        }
        if (st == ST_OK) {
            st = type_map(c, of, &mapped, &why);
            if (st == ST_OK && mapped)
                alias_to(e->def, mapped);
        }
        e->state = st;
        return st;
    }
    if (of->kind == CTY_ENUM) {
        CTag *tag = of->tag;

        if (tag && tag->name) {
            TagEnt *te = tag_find(c, tag);
            HirTy *target = te && te->def ? hty_new(c->s, HT_NAME, c->at) : NULL;

            if (target) {
                target->def = te->def;
                alias_to(e->def, target);
                e->state = ST_OK;
                return ST_OK;
            }
        }
        {
            HirTy *target = cinc_prim_ty(c->s, enum_prim_name(c, tag));

            if (!target) {
                e->state = ST_UNTRANS;
                return ST_UNTRANS;
            }
            alias_to(e->def, target);
            e->state = ST_OK;
            return ST_OK;
        }
    }
    st = type_map(c, of, &mapped, &why);
    if (st != ST_OK) {
        e->state = st;
        return st;
    }
    alias_to(e->def, mapped);
    e->state = ST_OK;
    return ST_OK;
}

/* ---------------------------------------------------------- declarations */

static bool same_ty(Sema *s, const HirTy *a, const HirTy *b) {
    char ba[1024], bb[1024];

    if (!a || !b)
        return a == b;
    return strcmp(hty_str(s, a, ba, sizeof ba), hty_str(s, b, bb, sizeof bb)) == 0;
}

static bool same_signature(DecCtx *c, const HirDef *a, const HirDef *b) {
    if (a->kind != b->kind)
        return false;
    switch (a->kind) {
    case DK_FOREIGN_FN: {
        bool va = a->ast && (a->ast->flags & NF_VARIADIC);
        bool vb = b->ast && (b->ast->flags & NF_VARIADIC);

        if (va != vb || a->as.fn.params.n != b->as.fn.params.n)
            return false;
        if (!same_ty(c->s, a->as.fn.ret, b->as.fn.ret))
            return false;
        for (uint32_t i = 0; i < a->as.fn.params.n; i++)
            if (!same_ty(c->s, a->as.fn.params.v[i]->as.local.ty,
                         b->as.fn.params.v[i]->as.local.ty))
                return false;
        return true;
    }
    case DK_ALIAS:
        return same_ty(c->s, a->as.alias.target, b->as.alias.target);
    case DK_VAR:
    case DK_CONST:
        if (!same_ty(c->s, a->as.cnst.ty, b->as.cnst.ty))
            return false;
        if (a->kind == DK_CONST) {
            const CtVal *va = a->as.cnst.cval, *vb = b->as.cnst.cval;

            if (!va || !vb || va->k != vb->k)
                return va == vb;
            if (va->k == CV_INT)
                return va->as.i == vb->as.i && va->bits == vb->bits;
        }
        return true;
    case DK_STRUCT:
    case DK_UNION:
        if (a->as.agg.fields.n != b->as.agg.fields.n)
            return false;
        for (uint32_t i = 0; i < a->as.agg.fields.n; i++) {
            const HirDef *fa = a->as.agg.fields.v[i];
            const HirDef *fb = b->as.agg.fields.v[i];

            if (!fa || !fb || fa->name != fb->name ||
                !same_ty(c->s, fa->as.field.ty, fb->as.field.ty))
                return false;
        }
        return true;
    case DK_FOREIGN_TYPE:
        return true;
    default:
        return true;
    }
}

bool cinc_same_decl(Sema *s, const HirDef *a, const HirDef *b) {
    if (!s || !a || !b)
        return false;
    if (a == b)
        return true;
    if (a->name != b->name || a->kind != b->kind)
        return false;
    {
        DecCtx c;

        memset(&c, 0, sizeof c);
        c.s = s;
        return same_signature(&c, a, b);
    }
}

static void emit_def(DecCtx *c, HirDef *d) {
    HirDef *prev;

    if (!d || !d->name)
        return;
    prev = seen_find(c, d->name);
    if (prev) {
        if (prev == d || same_signature(c, prev, d))
            return;
        sema_diag(c->s, SEV_ERROR, 402, c->at, 0,
                  "conflicting C declarations of '%s' in %s",
                  intern_str(c->s->in, d->name, NULL), c->hdr ? c->hdr : "a header");
        return;
    }
    if (c->nseen == c->capseen) {
        uint32_t cap = c->capseen ? c->capseen * 2 : 64;
        Sym *ns = arena_alloc(c->s->arena, cap * sizeof *ns);
        HirDef **ds = arena_alloc(c->s->arena, cap * sizeof *ds);

        if (c->nseen) {
            memcpy(ns, c->seen_names, c->nseen * sizeof *ns);
            memcpy(ds, c->seen_defs, c->nseen * sizeof *ds);
        }
        c->seen_names = ns;
        c->seen_defs = ds;
        c->capseen = cap;
    }
    c->seen_names[c->nseen] = d->name;
    c->seen_defs[c->nseen] = d;
    c->nseen++;
    defs_push(c, d);
}

/* The header a declaration came from: the line markers give its path, and
   the file name is what an error names (never an absolute path). */
static const char *decl_hdr(DecCtx *c, const char *file) {
    const char *b;

    if (!file || !*file)
        return c->hdr;
    b = strrchr(file, '/');
    b = b ? b + 1 : file;
    return *b ? b : c->hdr;
}

static void add_untranslated(DecCtx *c, Sym name, const char *file, const char *why,
                             unsigned code) {
    cinc_untr_add(c->s, c->untr, name, "decl", decl_hdr(c, file), why, code);
}

static HirDef *new_foreign(DecCtx *c, DefKind kind, Sym name) {
    HirDef *d = hdef_new(c->s, kind, name, c->at, NULL);

    d->flags |= DF_FOREIGN | DF_CINCLUDE;
    return d;
}

/* `int f(...)` in C is a declaration with no prototype: the reader marks it
   variadic, and the declaration carries `...` with no fixed parameter.
   Variadicness is derived from the declaration's AST node (sig.c), so the
   node is made here: an NK_FN with NF_VARIADIC and nothing else. */
static void mark_variadic(Sema *s, HirDef *d, Sym name) {
    Node *n = arena_alloc(s->arena, sizeof *n);

    n->kind = NK_FN;
    n->flags = NF_FOREIGN | NF_VARIADIC;
    n->name = name;
    d->ast = n;
}

static HirDef *translate_fn(DecCtx *c, CDecl *d, const char **why) {
    Sema *s = c->s;
    CType *ft = d->ty;
    HirTy *ret = NULL;
    HirDef *fn;
    const char *cn;

    if (!ft || ft->kind != CTY_FUNC) {
        *why = "a declaration that is not a function type";
        return NULL;
    }
    if (type_map(c, ft->of, &ret, why) != ST_OK) {
        if (!*why)
            *why = "the result type has no Craft mapping";
        return NULL;
    }
    for (uint32_t i = 0; i < ft->nparams; i++) {
        HirTy *pt = NULL;

        if (type_map(c, ft->params[i].ty, &pt, why) != ST_OK) {
            if (!*why)
                *why = "a parameter type has no Craft mapping";
            return NULL;
        }
    }
    fn = new_foreign(c, DK_FOREIGN_FN, d->name);
    fn->flags |= DF_UNSAFE;
    cn = intern_str(s->in, d->name, NULL);
    fn->as.fn.cname = arena_strndup(s->arena, cn ? cn : "", cn ? strlen(cn) : 0);
    fn->as.fn.ret = ret;
    if (ft->nparams) {
        fn->as.fn.params.v = arena_alloc(s->arena, ft->nparams * sizeof *fn->as.fn.params.v);
        fn->as.fn.params.n = 0;
        for (uint32_t i = 0; i < ft->nparams; i++) {
            HirTy *pt = NULL;
            Sym pn = ft->params[i].name;
            HirDef *p;

            (void)type_map(c, ft->params[i].ty, &pt, NULL);
            if (!pn) {
                char buf[32];

                snprintf(buf, sizeof buf, "arg%u", i);
                pn = intern(s->in, buf, strlen(buf));
            }
            p = hdef_new(s, DK_PARAM, pn, c->at, NULL);
            p->parent = fn;
            p->as.local.ty = pt;
            fn->as.fn.params.v[fn->as.fn.params.n++] = p;
        }
    }
    if (ft->variadic)
        mark_variadic(s, fn, d->name);
    return fn;
}

static HirDef *translate_var(DecCtx *c, CDecl *d, const char **why) {
    HirTy *ty = NULL;
    HirDef *v;

    if (d->flags & CD_STATIC)
        return NULL;                       /* no linkage: nothing to name */
    if (type_map(c, d->ty, &ty, why) != ST_OK) {
        if (!*why)
            *why = "the variable type has no Craft mapping";
        return NULL;
    }
    v = new_foreign(c, DK_VAR, d->name);
    v->flags |= DF_MUTABLE;
    v->as.cnst.ty = ty;
    v->as.cnst.init = NULL;
    return v;
}

/* The enumerator's type is the compatible integer type of the enum it
   belongs to (C99 6.7.2.2); the reader records the enumerator in the tag's
   vals array, so the owning tag is found by name and position. */
static const char *enum_const_prim(DecCtx *c, CDecl *d) {
    for (uint32_t i = 0; i < c->u->ntags; i++) {
        CTag *t = c->u->tags[i];

        if (t->kind != CTY_ENUM)
            continue;
        for (uint32_t k = 0; k < t->nvals; k++)
            if (t->vals[k].name == d->name && t->vals[k].pos.line == d->pos.line)
                return enum_prim_name(c, t);
    }
    return "c_int";                        /* C99: an enumerator has type int */
}

static HirDef *translate_enum_const(DecCtx *c, CDecl *d) {
    const char *prim = enum_const_prim(c, d);
    int bits = 32;
    bool sgn = true;
    int64_t v = d->enum_val;
    HirDef *k;

    (void)cinc_prim_width(c->cfg, prim, &bits, &sgn);
    v = width_value(v, bits, sgn);
    k = new_foreign(c, DK_CONST, d->name);
    k->as.cnst.ty = cinc_prim_ty(c->s, prim);
    k->as.cnst.init = cinc_int_expr(c->s, v, c->at);
    k->as.cnst.cval = cinc_int_cval(c->s, v, bits, sgn);
    return k;
}

static void record_untranslated_tag(DecCtx *c, TagEnt *e) {
    char msg[512];

    snprintf(msg, sizeof msg,
             "C %s '%s' in %s has a vector member and is not translated (Q202)",
             e->tag->kind == CTY_UNION ? "union" : "struct",
             intern_str(c->s->in, e->tag->name, NULL), c->hdr ? c->hdr : "a header");
    sema_diag(c->s, SEV_ERROR, 402, c->at, 0, "%s", msg);
    add_untranslated(c, tag_safe_sym(c, e->tag), e->tag->pos.file,
                     "a C aggregate with a vector member is not translated (Q202)", 402);
}

static void prepass(DecCtx *c) {
    Sema *s = c->s;
    uint32_t n = 0;

    if (c->u->ntags)
        c->tags = arena_alloc(s->arena, c->u->ntags * sizeof *c->tags);
    for (uint32_t i = 0; i < c->u->ntags; i++) {
        CTag *tag = c->u->tags[i];

        if (!tag)
            continue;
        if (!tag->name) {
            /* An unnamed struct/union tag (a field's inline anonymous union,
               or the tag behind a typedef of an anonymous union) still needs
               a declaration for its members to map. Its synthesized the language
               name is internal; it is not added to the unit's item list. */
            if (tag->kind == CTY_ENUM || !tag->complete)
                continue;
            c->tags[n].tag = tag;
            c->tags[n].state = ST_NEW;
            c->tags[n].def = new_foreign(c, DK_FOREIGN_TYPE, tag_safe_sym(c, tag));
            c->tags[n].def->cname = tag_c_name(c, tag);
            n++;
            continue;
        }
        c->tags[n].tag = tag;
        c->tags[n].state = ST_NEW;
        if (tag->kind == CTY_ENUM) {
            HirDef *d = new_foreign(c, DK_ALIAS, tag_safe_sym(c, tag));

            d->cname = tag_c_name(c, tag);
            alias_to(d, cinc_prim_ty(s, enum_prim_name(c, tag)));
            c->tags[n].def = d;
            c->tags[n].state = ST_OK;
        } else {
            c->tags[n].def = new_foreign(c, DK_FOREIGN_TYPE, tag_safe_sym(c, tag));
            c->tags[n].def->cname = tag_c_name(c, tag);
        }
        n++;
    }
    c->ntags = n;

    /* every typedef first, so a member or a signature that names one finds a
       declaration whatever the source order */
    {
        uint32_t td_max = 0;

        for (CDecl *d = c->u->decls; d; d = d->next)
            if (d->kind == CD_TYPEDEF && d->name)
                td_max++;
        if (td_max)
            c->tds = xcalloc(td_max, sizeof *c->tds);
    }
    for (CDecl *d = c->u->decls; d; d = d->next) {
        TdEnt *e;
        const char *nm;

        if (d->kind != CD_TYPEDEF || !d->name)
            continue;
        if (td_find(c, d->name))
            continue;
        e = &c->tds[c->ntds++];
        e->name = d->name;
        e->decl = d;
        e->state = ST_NEW;
        nm = intern_str(s->in, d->name, NULL);
        if (nm && cmap_stdint_name(nm)) {
            e->def = NULL;                 /* a primitive of its own */
            e->state = ST_OK;
        } else {
            e->def = new_foreign(c, DK_FOREIGN_TYPE, d->name);
            e->def->cname = arena_strndup(s->arena, nm ? nm : "",
                                          nm ? strlen(nm) : 0);
        }
    }
}

int cmap_decls(Sema *s, const TargetCfg *cfg, CUnit *u, const char *hdr,
               HirDefs *out, CIncUntrSet *untr, Pos at) {
    DecCtx c;

    if (!s || !u || !out)
        return 1;
    memset(&c, 0, sizeof c);
    c.s = s;
    c.cfg = cfg;
    c.hdr = hdr;
    c.at = at;
    c.u = u;
    c.out = out;
    c.untr = untr;
    c.env.ctx = &c;
    c.env.decl_for = dec_decl_for;

    prepass(&c);

    for (CDecl *d = u->decls; d; d = d->next) {
        const char *why = NULL;

        switch (d->kind) {
        case CD_TAG: {
            TagEnt *e = d->tag ? tag_find(&c, d->tag) : NULL;

            if (!e || e->emitted || !d->tag->name)
                break;
            e->emitted = true;
            if (e->state == ST_NEW)
                (void)tag_resolve(&c, e);
            if (e->state == ST_UNTRANS) {
                record_untranslated_tag(&c, e);
                break;
            }
            emit_def(&c, e->def);
            break;
        }
        case CD_TYPEDEF: {
            TdEnt *e = d->name ? td_find(&c, d->name) : NULL;

            if (!e || e->emitted)
                break;
            e->emitted = true;
            if (e->state == ST_NEW)
                (void)td_resolve(&c, e);
            if (e->state == ST_UNTRANS) {
                add_untranslated(&c, d->name, d->pos.file,
                                 "a typedef of an untranslated C type", 0);
                break;
            }
            if (e->def)
                emit_def(&c, e->def);
            break;
        }
        case CD_ENUM_CONST:
            if (!d->name)
                break;
            if (!d->enum_val_ok) {
                add_untranslated(&c, d->name, d->pos.file,
                                 "an enumerator value this reader cannot evaluate", 0);
                break;
            }
            emit_def(&c, translate_enum_const(&c, d));
            break;
        case CD_FUNC: {
            HirDef *fn = !d->name ? NULL : translate_fn(&c, d, &why);

            if (!fn) {
                if (d->name)
                    add_untranslated(&c, d->name, d->pos.file,
                                     why ? why : "a function that is not translated", 0);
                break;
            }
            emit_def(&c, fn);
            break;
        }
        case CD_VAR: {
            HirDef *v;

            if (d->flags & CD_STATIC)
                break;
            v = !d->name ? NULL : translate_var(&c, d, &why);
            if (!v) {
                if (d->name)
                    add_untranslated(&c, d->name, d->pos.file,
                                     why ? why : "a variable that is not translated", 0);
                break;
            }
            emit_def(&c, v);
            break;
        }
        case CD_STATIC_ASSERT:
        case CD_SKIPPED:
            break;
        }
    }

    /* Tags only referenced (a forward declaration a typedef or a signature
       names, or a tag whose declaration was skipped) still get their name. */
    for (uint32_t i = 0; i < c.ntags; i++) {
        TagEnt *e = &c.tags[i];

        if (e->emitted || !e->def || !e->tag->name)
            continue;
        e->emitted = true;
        if (e->state == ST_NEW)
            (void)tag_resolve(&c, e);
        if (e->state == ST_UNTRANS) {
            record_untranslated_tag(&c, e);
            continue;
        }
        emit_def(&c, e->def);
    }
    if (c.out_n) {
        HirDef **nv = arena_alloc(s->arena, (size_t)(out->n + c.out_n) * sizeof *nv);

        if (out->n)
            memcpy(nv, out->v, (size_t)out->n * sizeof *nv);
        memcpy(nv + out->n, c.out_buf, (size_t)c.out_n * sizeof *nv);
        out->v = nv;
        out->n += c.out_n;
    }
    free(c.out_buf);
    free(c.tds);
    return 0;
}
