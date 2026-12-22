/* struct, union and enum bodies for the C declaration reader
   (cdecl.h, M2f f04).

   What this file records is what the mapping in cmap_types.c needs to decide
   between a transparent foreign aggregate and an opaque one (Q74), and what
   Q202 needs to refuse a struct with a vector member:

     * every member, its type, its name and whether it is anonymous;
     * a bit-field member (has_bitfield), a flexible array member (has_flex)
       and a GCC/Clang vector member (has_vector) on the tag, because either
       of the three makes the whole aggregate opaque;
     * every enumerator with the value C99 6.7.2.2 gives it, so an array bound
       written `[MAX]` sees it and an enumerator becomes a `const` later.

   Deliberately not here: the compatible integer type of an enum
   (cdecl_types.c), the Craft translation of any of it (cmap_decls.c), and
   any diagnostic.  A member whose type did not parse keeps a CTY_ERROR type
   and is recorded as skipped; the tag stays complete, so the aggregate is
   opaque for the reason "a member did not parse" rather than silently wrong. */

#include "cdecl.h"

#include <string.h>

static CMember *member_add(CParse *p, CTag *tag) {
    CMember *v = arena_alloc(p->ar, (tag->nmembers + 1) * sizeof *v);

    if (tag->nmembers)
        memcpy(v, tag->members, tag->nmembers * sizeof *v);
    memset(&v[tag->nmembers], 0, sizeof *v);
    tag->members = v;
    return &v[tag->nmembers++];
}

static CEnumVal *val_add(CParse *p, CTag *tag) {
    CEnumVal *v = arena_alloc(p->ar, (tag->nvals + 1) * sizeof *v);

    if (tag->nvals)
        memcpy(v, tag->vals, tag->nvals * sizeof *v);
    memset(&v[tag->nvals], 0, sizeof *v);
    tag->vals = v;
    return &v[tag->nvals++];
}

CTag *cparse_tag(CParse *p, CTyKind kind, Sym name, CPos pos) {
    CUnit *u = p->u;
    CTag *t;
    CTag **v;

    if (name)
        for (uint32_t i = 0; i < u->ntags; i++)
            if (u->tags[i]->name == name && u->tags[i]->kind == kind)
                return u->tags[i];
    t = arena_alloc(p->ar, sizeof *t);
    memset(t, 0, sizeof *t);
    t->name = name;
    t->kind = kind;
    t->pos = pos;
    t->id = u->ntags;
    if (u->ntags == u->captags) {
        uint32_t cap = u->captags ? u->captags * 2 : 32;

        v = arena_alloc(p->ar, cap * sizeof *v);
        if (u->ntags)
            memcpy(v, u->tags, u->ntags * sizeof *v);
        u->tags = v;
        u->captags = cap;
    }
    u->tags[u->ntags++] = t;
    return t;
}

/* ------------------------------------------------------------- struct, union */

/* `: 8` after a member declarator: a bit-field.  The width is an integer
   constant expression; a width this reader cannot evaluate leaves has_bits
   set with width 0, which is enough to make the aggregate opaque. */
static void bit_width(CParse *p, CTag *tag, CMember *m) {
    const CTok *start;
    uint32_t n = 0, depth = 0;
    CICEEnv env;
    int64_t v = 0;
    bool uns = false;

    m->has_bits = true;
    tag->has_bitfield = true;
    start = cparse_peek(p, 0);
    while (cparse_peek(p, 0)->kind != CTK_EOF) {
        if (cparse_at(p, "(") || cparse_at(p, "["))
            depth++;
        else if (cparse_at(p, ")") || cparse_at(p, "]")) {
            if (depth == 0)
                break;
            depth--;
        } else if (depth == 0 &&
                   (cparse_at(p, ",") || cparse_at(p, ";") || cparse_at(p, "}")))
            break;
        cparse_advance(p);
        n++;
    }
    cparse_ice_env(p, &env);
    if (cice_eval(start, n, &env, &v, &uns) == CICE_OK && v >= 0 && v <= 64)
        m->bit_width = (uint32_t)v;
}

static void struct_body(CParse *p, CTag *tag) {
    uint32_t td_mark = ctypedef_mark(p);

    cparse_expect(p, "{");
    while (!cparse_at(p, "}") && cparse_peek(p, 0)->kind != CTK_EOF) {
        CType *base = NULL;
        uint32_t flags = 0;
        bool is_td = false;

        if (cparse_at(p, ";")) {              /* a stray `;` in a body */
            cparse_advance(p);
            continue;
        }
        if (!cparse_specs(p, &base, &flags, &is_td) || !base) {
            cskip_add(p->u, CSK_RECOVERED, 0, "a member has no type", cpos(p));
            while (!cparse_at(p, ";") && !cparse_at(p, "}") &&
                   cparse_peek(p, 0)->kind != CTK_EOF)
                cparse_advance(p);
            cparse_accept(p, ";");
            continue;
        }
        if (cparse_at(p, ";")) {
            /* `struct { ... };` inside a body: an anonymous member (C11), or
               an unnamed bit-field padding. */
            CMember *m = member_add(p, tag);

            m->ty = base;
            m->pos = cpos(p);
            m->anon = base->kind == CTY_STRUCT || base->kind == CTY_UNION ||
                      base->kind == CTY_ENUM;
            cparse_advance(p);
            continue;
        }
        for (;;) {
            CMember *m = member_add(p, tag);
            CDeclr dr;
            uint64_t attr;

            memset(&dr, 0, sizeof dr);
            dr.ty = base;
            if (cparse_at(p, ":")) {
                /* an unnamed bit-field: `unsigned : 3;` */
                m->ty = base;
                m->pos = cpos(p);
                cparse_advance(p);
                bit_width(p, tag, m);
            } else if (!cparse_declarator(p, base, &dr, false)) {
                cskip_add(p->u, CSK_RECOVERED, 0, "a member declarator did not parse",
                          cpos(p));
                while (!cparse_at(p, ",") && !cparse_at(p, ";") && !cparse_at(p, "}") &&
                       cparse_peek(p, 0)->kind != CTK_EOF)
                    cparse_advance(p);
            } else {
                m->name = dr.name;
                m->ty = dr.ty;
                m->pos = dr.pos;
                attr = cparse_attributes(p);
                if (attr & ATTR_MODE) {
                    const char *why = NULL;
                    CType *mt = cparse_mode_type(p, m->ty, p->attr_mode, &why);

                    m->ty = mt ? mt : cparse_mode_fail(p, dr.name, dr.pos, why);
                }
                if (attr & ATTR_VECTOR) {
                    CType *v = ctype_new(p, CTY_VECTOR);

                    v->of = m->ty;
                    m->ty = v;
                    tag->has_vector = true;
                    cskip_add(p->u, CSK_VECTOR, dr.name,
                              "a __attribute__((vector_size)) member has no Craft "
                              "mapping (Q202)", dr.pos);
                }
                if (m->ty && m->ty->kind == CTY_ARRAY && m->ty->flex)
                    tag->has_flex = true;
                if (cparse_at(p, ":")) {
                    cparse_advance(p);
                    bit_width(p, tag, m);
                }
            }
            if (!m->ty)
                m->ty = ctype_new(p, CTY_ERROR);
            if (cparse_accept(p, ","))
                continue;
            break;
        }
        if (!cparse_accept(p, ";")) {
            cskip_add(p->u, CSK_RECOVERED, 0, "a member did not end with `;`", cpos(p));
            while (!cparse_at(p, ";") && !cparse_at(p, "}") &&
                   cparse_peek(p, 0)->kind != CTK_EOF)
                cparse_advance(p);
            cparse_accept(p, ";");
        }
    }
    cparse_expect(p, "}");
    ctypedef_release(p, td_mark);
}

/* -------------------------------------------------------------------- enum */

static void enum_value(CParse *p, CEnumVal *v, int64_t *prev, bool *have_prev) {
    CICEEnv env;
    int64_t got = 0;
    bool uns = false;

    if (cparse_accept(p, "=")) {
        const CTok *start = cparse_peek(p, 0);
        uint32_t n = 0, depth = 0;

        v->has_val = true;
        v->toks = start;
        while (cparse_peek(p, 0)->kind != CTK_EOF) {
            if (cparse_at(p, "(") || cparse_at(p, "["))
                depth++;
            else if (cparse_at(p, ")") || cparse_at(p, "]")) {
                if (depth == 0)
                    break;
                depth--;
            } else if (depth == 0 && (cparse_at(p, ",") || cparse_at(p, "}")))
                break;
            cparse_advance(p);
            n++;
        }
        v->ntoks = n;
        cparse_ice_env(p, &env);
        if (cice_eval(start, n, &env, &got, &uns) == CICE_OK) {
            v->val = got;
            v->val_ok = true;
            *prev = got;
            *have_prev = true;
        }
        return;
    }
    if (*have_prev && *prev < INT64_MAX) {
        v->val = *prev + 1;
        v->val_ok = true;
        *prev = v->val;
        return;
    }
    v->val_ok = false;
}

static void enum_body(CParse *p, CTag *tag) {
    int64_t prev = 0;
    bool have_prev = true;

    prev = -1;                 /* C99: the first enumerator is 0 */
    cparse_expect(p, "{");
    while (!cparse_at(p, "}") && cparse_peek(p, 0)->kind != CTK_EOF) {
        CEnumVal *v;
        CDecl *d;

        if (cparse_peek(p, 0)->kind != CTK_IDENT) {
            cskip_add(p->u, CSK_RECOVERED, 0, "an enumerator has no name", cpos(p));
            while (!cparse_at(p, ",") && !cparse_at(p, "}") &&
                   cparse_peek(p, 0)->kind != CTK_EOF)
                cparse_advance(p);
            cparse_accept(p, ",");
            continue;
        }
        v = val_add(p, tag);
        v->name = cparse_sym(p, cparse_peek(p, 0));
        v->pos = cpos(p);
        cparse_advance(p);
        {
            uint32_t a = cparse_attributes(p);

            if (a & ATTR_MODE)
                cskip_add(p->u, CSK_ATTRIBUTE, v->name,
                          "a mode attribute on an enumerator is not modelled", v->pos);
        }
        enum_value(p, v, &prev, &have_prev);
        d = cdecl_add(p, CD_ENUM_CONST, v->pos);
        d->name = v->name;
        d->has_val = v->has_val;
        d->enum_val = v->val_ok ? v->val : 0;
        d->enum_val_ok = v->val_ok;
        d->toks = v->toks;
        d->ntoks = v->ntoks;
        if (!v->val_ok)
            cskip_add(p->u, CSK_OTHER, v->name,
                      "an enumerator value this reader cannot evaluate", v->pos);
        if (cparse_accept(p, ","))
            continue;
        break;
    }
    cparse_expect(p, "}");
}

void cparse_tag_body(CParse *p, CTag *tag) {
    if (tag->kind == CTY_ENUM) {
        enum_body(p, tag);
        tag->complete = true;
        return;
    }
    if (tag->complete) {
        /* A second body for one tag is invalid C; skip it so the first
           definition stays the one the mapping sees. */
        cskip_add(p->u, CSK_RECOVERED, tag->name, "a tag body was seen twice", cpos(p));
        cparse_skip_balanced(p);
        return;
    }
    struct_body(p, tag);
    tag->complete = true;
}
