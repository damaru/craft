#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "sema/gen_hir.h"
#include "sema/resolve.h"
#include "sema/traits.h"

/* M4b B12: declaration rules (Requirement 2, rules.md B.3, B.5, Q156,
   language.md §6.7).

   The checks here are the ones that are syntactic or local to one
   declaration and have no satisfaction or body to attach to:

     - `where` on a `struct`, `enum` or `union` admits requirement
       constraints only (a proposition constraint or a lifetime-outlives
       constraint is E505, provisional by decision R3-2);
     - a generic `union` takes no lifetime parameter, and every type
       parameter must occur in a `Plain(T)` constraint of its `where`; the
       untagged-union field rules of generics.md §3 are checked at the
       declaration for every union, generic or not (ISS-682: a type
       parameter is `Plain` only under the declaration's own `Plain(T)`
       constraint, so a definition-site violation is E505 here instead of
       at each instantiation);
     - requirements' prerequisites (`where` of a requirement) may not form a
       cycle (E505);
     - a requirement's parameter kinds are `type` or `const` (a lifetime
       parameter is E505), and a `const` parameter's type is an integer,
       `bool` or `char` type (Requirement 1);
     - every compile-time parameter of a satisfaction occurs in its argument
       list (rules.md B.5, E508);
     - a type that satisfies `Deref` may not declare a method with a `self`
       receiver (E321, `deref_check_self_methods`).

   For a source declaration the AST is authoritative: M2's HIR does not fill
   `HirGenerics.where` for source items (only the `.crafti` reader does), and a
   `satisfy` item's own parameter list is not in scope when M2 builds its
   arguments.  Imported declarations, which have no AST, are read from their
   HIR payloads. */

/* ---- small helpers ---- */

static const char *sym_text(GenCtx *g, Sym s) {
    if (!g || !g->tc || !s)
        return "?";
    return tyctx_sym_str(g->tc, s);
}

static bool sym_is(GenCtx *g, Sym s, const char *txt) {
    const char *a;

    if (!s || !txt)
        return false;
    if (g && g->tc)
        a = tyctx_sym_str(g->tc, s);
    else if (g && g->in)
        a = intern_str(g->in, s, NULL);
    else
        return false;
    return a && strcmp(a, txt) == 0;
}

static const char *decl_name(GenCtx *g, const HirDef *d) {
    return d && d->name ? sym_text(g, d->name) : "?";
}

static const char *kind_word(DefKind k) {
    switch (k) {
    case DK_STRUCT: return "struct";
    case DK_ENUM: return "enum";
    case DK_UNION: return "union";
    case DK_ALIAS: return "type alias";
    case DK_REQ: return "requirement";
    case DK_SATISFY: return "satisfaction";
    default: return "declaration";
    }
}

static bool is_prelude_req(GenCtx *g, const HirDef *d, PreludeReq k) {
    ReqId r;

    if (!g || !d || d->kind != DK_REQ)
        return false;
    if (g->host.wk) {
        Decl pd = g->host.wk(g->host.ud, (uint32_t)k);

        if (pd && pd == genh_decl(d))
            return true;
    }
    r = req_known(g, k);
    if (r) {
        const Req *req = req_get(g, r);

        if (req && req->def == genh_decl(d))
            return true;
    }
    if (!g->host.wk && sym_is(g, d->name, req_known_name(k)))
        return true;
    return false;
}

/* Resolve a constraint's head path in the declaration's unit scope.  A
   missing name is reported by M2's resolve_path (E200), once for this path. */
static HirDef *resolve_head(GenCtx *g, const HirDef *owner, const Node *path) {
    Sema *s;
    HirScope *scope;
    ResolvedPath rp;

    if (!g || !g->tcx || !path)
        return NULL;
    s = g->tcx->sema;
    if (!s)
        return NULL;
    scope = owner && owner->unit ? owner->unit->scope : NULL;
    if (!scope)
        return NULL;
    if (resolve_path(s, scope, UINT32_MAX, path, &rp) != 0)
        return NULL;
    return rp.def;
}

/* The AST where-clause node of a type declaration, or NULL. */
static const Node *ast_where_of(const Node *ast) {
    if (!ast)
        return NULL;
    switch (ast->kind) {
    case NK_STRUCT:
    case NK_UNION:
    case NK_ENUM:
    case NK_REQUIREMENT:
    case NK_SATISFY:
        return ast->b && ast->b->kind == NK_WHERE ? ast->b : NULL;
    default:
        return NULL;
    }
}

static const Node *ast_generics_of(const Node *ast) {
    if (!ast)
        return NULL;
    switch (ast->kind) {
    case NK_STRUCT:
    case NK_UNION:
    case NK_ENUM:
    case NK_TYPE_ALIAS:
    case NK_REQUIREMENT:
    case NK_SATISFY:
        return ast->a && ast->a->kind == NK_GENERICS ? ast->a : NULL;
    case NK_FN:
        return ast->a && ast->a->kind == NK_TYPE_HEAD &&
               ast->a->a && ast->a->a->kind == NK_GENERICS ? ast->a->a : NULL;
    default:
        return NULL;
    }
}

static const Node *gparam_named(const Node *generics, Sym name) {
    uint32_t i;

    if (!generics || generics->kind != NK_GENERICS)
        return NULL;
    for (i = 0; i < generics->list.n; i++) {
        const Node *gp = generics->list.v[i];

        if (gp && gp->kind == NK_GPARAM && gp->name == name)
            return gp;
    }
    return NULL;
}

typedef struct MentionCtx { Sym name; bool found; } MentionCtx;

static int mention_pre(const Node *n, int depth, void *ud) {
    MentionCtx *c = ud;

    (void)depth;
    if (!n || c->found)
        return 1;
    if (n->kind == NK_IDENT && n->name == c->name) {
        c->found = true;
        return 1;
    }
    return 0;
}

static bool ast_node_mentions(const Node *root, Sym name) {
    MentionCtx c;

    if (!root || !name)
        return false;
    c.name = name;
    c.found = false;
    ast_visit(root, mention_pre, NULL, &c);
    return c.found;
}

/* ---- where clause on struct/enum/union: requirement constraints only ---- */

static uint32_t check_type_where(GenCtx *g, const HirDef *d, const Node *ast) {
    uint32_t errs = 0;
    const Node *w = ast_where_of(ast);
    const Node *gen = ast_generics_of(ast);
    uint32_t i;

    if (w) {
        for (i = 0; i < w->list.n; i++) {
            const Node *c = w->list.v[i];
            const Node *lhs = NULL;
            const Node *gp = NULL;
            HirDef *head;

            if (!c || c->kind != NK_CONSTRAINT)
                continue;
            if ((c->flags & NF_SUGAR) && c->list.n)
                lhs = c->list.v[0];
            if (lhs && gen)
                gp = gparam_named(gen, lhs->name);
            if (gp && gp->aux == GP_LIFETIME) {
                if (g->dg) {
                    DiagId id = diag_add(g->dg, SEV_ERROR, E_505, node_pos(c),
                        "a `where` clause on `%s` admits requirement constraints only: "
                        "`%s: %s` is a lifetime-outlives constraint",
                        kind_word(d->kind), sym_text(g, lhs->name),
                        sym_text(g, c->a ? c->a->name : 0));
                    diag_note(g->dg, id, d->pos, "declared here (generics.md §1, Q156)");
                }
                errs++;
                continue;
            }
            head = resolve_head(g, d, c->a);
            if (!head)
                continue;                   /* unresolved: resolve_path reported */
            if (head->kind != DK_REQ) {
                if (g->dg) {
                    DiagId id = diag_add(g->dg, SEV_ERROR, E_505, node_pos(c),
                        "a `where` clause on `%s` admits requirement constraints only: `%s` is "
                        "not a requirement", kind_word(d->kind),
                        decl_name(g, head));
                    diag_note(g->dg, id, d->pos,
                              "a `where` clause on a type declaration admits requirement "
                              "constraints only (generics.md §1, Q156)");
                }
                errs++;
            }
        }
        return errs;
    }
    {
        uint32_t n = 0;
        const struct HirConstraint *wh = genh_where(d, &n);

        for (i = 0; i < n; i++) {
            const HirDef *req = genh_constraint_req(&wh[i]);

            if (req && req->kind != DK_REQ) {
                if (g->dg) {
                    DiagId id = diag_add(g->dg, SEV_ERROR, E_505, wh[i].pos,
                        "a `where` clause on `%s` admits requirement constraints only: `%s` is "
                        "not a requirement", kind_word(d->kind), decl_name(g, req));
                    diag_note(g->dg, id, d->pos,
                              "a `where` clause on a type declaration admits requirement "
                              "constraints only (generics.md §1, Q156)");
                }
                errs++;
            }
        }
    }
    return errs;
}

/* ---- generic union declaration rules ---- */

static bool constraint_is_plain(GenCtx *g, const HirDef *d, const Node *c) {
    const Node *lhs = NULL;
    HirDef *head;

    if (!c || c->kind != NK_CONSTRAINT)
        return false;
    head = resolve_head(g, d, c->a);
    if (!head || !is_prelude_req(g, head, PR_PLAIN))
        return false;
    if ((c->flags & NF_SUGAR) && c->list.n)
        lhs = c->list.v[0];
    (void)lhs;
    return true;
}

/* True when `t` is the parameter name itself: `T` parses as a one-segment
   path (or a bare identifier, for the sugar `T: Plain`).  A mention nested in
   another constructor's argument (`ref(T)`, `[]T`, `Option(T)`) does not make
   `T` `Plain` (rules.md B.5, generics.md §3). */
static bool type_node_is_param(const Node *t, Sym pname) {
    if (!t || !pname)
        return false;
    if (t->kind == NK_IDENT)
        return t->name == pname;
    if (t->kind == NK_PATH)
        return t->list.n == 1 && t->list.v[0] && t->list.v[0]->name == pname;
    return false;
}

static bool constraint_plain_has_param(GenCtx *g, const HirDef *d, const Node *c,
                                       Sym pname) {
    if (!constraint_is_plain(g, d, c))
        return false;
    if (c->flags & NF_SUGAR) {
        const Node *lhs = c->list.n ? c->list.v[0] : NULL;

        return lhs && lhs->name == pname;
    }
    /* `Plain(T)`: the parameter itself must be the (single) argument, not a
       name mentioned anywhere inside an argument such as `Plain(ref(T))`. */
    return c->list.n == 1 && type_node_is_param(c->list.v[0], pname);
}

static uint32_t check_union_decl(GenCtx *g, const HirDef *d, const Node *ast) {
    uint32_t errs = 0;
    const Node *gen = ast ? ast_generics_of(ast) : NULL;
    const Node *w = ast ? ast_where_of(ast) : NULL;
    bool bad_life = false;
    uint32_t i;

    if (!ast || ast->kind != NK_UNION)
        return 0;
    if (gen) {
        for (i = 0; i < gen->list.n; i++) {
            const Node *gp = gen->list.v[i];

            if (!gp || gp->kind != NK_GPARAM)
                continue;
            if (gp->aux == GP_LIFETIME) {
                if (g->dg) {
                    DiagId id = diag_add(g->dg, SEV_ERROR, E_505, node_pos(gp),
                        "a union takes no lifetime parameters: `%s` is a lifetime parameter "
                        "of union `%s`", sym_text(g, gp->name), decl_name(g, d));
                    diag_note(g->dg, id, d->pos, "generic unions allow type and `const` "
                              "parameters only (generics.md §3, Q136)");
                }
                errs++;
                bad_life = true;
            } else if (gp->aux == GP_TYPE) {
                bool found = false;
                uint32_t k;

                if (w && w->kind == NK_WHERE) {
                    for (k = 0; k < w->list.n; k++)
                        if (constraint_plain_has_param(g, d, w->list.v[k], gp->name)) {
                            found = true;
                            break;
                        }
                }
                if (!found) {
                    if (g->dg) {
                        DiagId id = diag_add(g->dg, SEV_ERROR, E_505, node_pos(gp),
                            "type parameter `%s` of union `%s` must occur in a `Plain(%s)` "
                            "constraint in its `where` clause", sym_text(g, gp->name),
                            decl_name(g, d), sym_text(g, gp->name));
                        diag_note(g->dg, id, d->pos,
                                  "every type parameter of a generic union is `Plain`: it "
                                  "has no borrow, no `gc` handle and no `Drop` "
                                  "(generics.md §3, Q136)");
                    }
                    errs++;
                }
            }
        }
    }
    if (!bad_life) {
        /* The untagged-union field rules of generics.md §3 are checked at the
           declaration, generic or not: a field mentioning a type parameter is
           `Plain` under the syntactic `Plain(T)` constraint above (ISS-682),
           so every instantiation is well-formed and no check is needed at the
           instantiation. */
        for (i = 0; i < d->as.agg.fields.n; i++) {
            const HirDef *f = d->as.agg.fields.v[i];
            const Type *ft;
            const char *bad;
            char tb[256];

            if (!f)
                continue;
            ft = f->ty;
            if (!ft && f->as.field.ty)
                ft = f->as.field.ty->ty;
            if (!ft)
                continue;
            bad = wf_union_field_violation(g, ft);
            if (!bad)
                continue;
            if (g->tc)
                ty_str_buf(g->tc, ft, tb, sizeof tb);
            else
                snprintf(tb, sizeof tb, "?");
            if (g->dg) {
                DiagId id = diag_add(g->dg, SEV_ERROR, E_505, f->pos,
                    "field `%s` of union `%s` has type `%s`, which an untagged union may not "
                    "hold: %s", sym_text(g, f->name), decl_name(g, d), tb, bad);
                diag_note(g->dg, id, d->pos,
                          "the untagged-union field rules are generics.md §3");
            }
            errs++;
        }
    }
    return errs;
}

/* ---- requirement parameter kinds and const parameter types ---- */

static bool type_is_int_bool_char(const Type *t) {
    if (!t || t->kind != TY_PRIM)
        return false;
    return ty_is_int(t) || t->prim == P_BOOL || t->prim == P_CHAR;
}

static const Type *elab_const_type(GenCtx *g, const HirDef *d, const Node *gp) {
    HirGenerics *hg = NULL;

    (void)gp;
    if (!g || !g->tcx || !g->tc || !d)
        return NULL;
    switch (d->kind) {
    case DK_STRUCT:
    case DK_UNION: hg = &((HirDef *)d)->as.agg.gen; break;
    case DK_ENUM: hg = &((HirDef *)d)->as.en.gen; break;
    case DK_ALIAS: hg = &((HirDef *)d)->as.alias.gen; break;
    case DK_FN:
    case DK_CTFN:
    case DK_METHOD:
    case DK_FOREIGN_FN: hg = &((HirDef *)d)->as.fn.gen; break;
    default: break;
    }
    if (!hg)
        return NULL;
    for (uint32_t i = 0; i < hg->params.n; i++) {
        HirDef *p = hg->params.v[i];

        if (p && p->name == (gp ? gp->name : 0) && p->as.local.ty)
            return ty_elab(g->tcx, p->as.local.ty, TYOF_LOCAL);
    }
    return NULL;
}

static bool const_type_ok(GenCtx *g, const HirDef *d, const Node *gp) {
    const Type *t = elab_const_type(g, d, gp);
    const Node *ty = gp ? gp->a : NULL;
    const char *nm;
    PrimKind pk;

    if (t) {
        if (type_is_int_bool_char(t))
            return true;
        return false;
    }
    /* Requirements are not built into HIR generics by M2 for source units;
       classify their written type from its head path. */
    if (!ty)
        return false;
    nm = NULL;
    if (ty->kind == NK_PATH && ty->list.n == 1 && ty->list.v[0])
        nm = sym_text(g, ty->list.v[0]->name);
    else if (ty->kind == NK_PATH && ty->name)
        nm = sym_text(g, ty->name);
    else if (ty->kind == NK_IDENT)
        nm = sym_text(g, ty->name);
    if (!nm)
        return false;
    if (!prim_by_name(nm, strlen(nm), &pk))
        return false;
    return pk != P_F32 && pk != P_F64 && pk != P_VOID;
}

static uint32_t check_generic_params(GenCtx *g, const HirDef *d, const Node *ast) {
    uint32_t errs = 0;
    const Node *gen = ast_generics_of(ast);
    bool is_req = d->kind == DK_REQ;
    uint32_t i, k;

    if (gen) {
        for (i = 0; i < gen->list.n; i++) {
            const Node *gp = gen->list.v[i];

            if (!gp || gp->kind != NK_GPARAM)
                continue;
            if (is_req && gp->aux == GP_LIFETIME) {
                if (g->dg) {
                    DiagId id = diag_add(g->dg, SEV_ERROR, E_505, node_pos(gp),
                        "a requirement parameter must be a type or a `const` parameter: `%s` "
                        "is a lifetime", sym_text(g, gp->name));
                    diag_note(g->dg, id, d->pos,
                              "requirement parameters are compile-time type and `const` "
                              "parameters (rules.md B.3)");
                }
                errs++;
                continue;
            }
            if (is_req && gp->aux != GP_TYPE && gp->aux != GP_CONST) {
                if (g->dg) {
                    DiagId id = diag_add(g->dg, SEV_ERROR, E_505, node_pos(gp),
                        "a requirement parameter must be written `T: type` or `const n: T`: "
                        "`%s`", sym_text(g, gp->name));
                    diag_note(g->dg, id, d->pos, "rules.md B.3");
                }
                errs++;
                continue;
            }
            if (gp->aux == GP_CONST && !const_type_ok(g, d, gp)) {
                char tb[128];

                if (g->tc && gp->a) {
                    /* Spell the written type name for the message. */
                    const char *nm = NULL;

                    if (gp->a->kind == NK_PATH && gp->a->list.n == 1 && gp->a->list.v[0])
                        nm = sym_text(g, gp->a->list.v[0]->name);
                    else if (gp->a->kind == NK_PATH)
                        nm = sym_text(g, gp->a->name);
                    else if (gp->a->kind == NK_IDENT)
                        nm = sym_text(g, gp->a->name);
                    snprintf(tb, sizeof tb, "%s", nm ? nm : "?");
                } else {
                    snprintf(tb, sizeof tb, "?");
                }
                if (g->dg) {
                    DiagId id = diag_add(g->dg, SEV_ERROR, E_505, node_pos(gp),
                        "the type `%s` of `const` parameter `%s` is not an integer, `bool` or "
                        "`char` type", tb, sym_text(g, gp->name));
                    diag_note(g->dg, id, d->pos,
                              "a `const` parameter has an integer, `bool` or `char` type "
                              "(generics.md §1)");
                }
                errs++;
            }
        }
    }
    /* Function parameters may carry their own compile-time parameters in the
       parameter list (`fn f(T: type, ...)`). */
    if (ast && ast->kind == NK_FN) {
        for (k = 0; k < ast->list.n; k++) {
            const Node *gp = ast->list.v[k];

            if (gp && gp->kind == NK_GPARAM && gp->aux == GP_CONST &&
                !const_type_ok(g, d, gp)) {
                if (g->dg) {
                    DiagId id = diag_add(g->dg, SEV_ERROR, E_505, node_pos(gp),
                        "the type of `const` parameter `%s` is not an integer, `bool` or `char` "
                        "type", sym_text(g, gp->name));
                    diag_note(g->dg, id, d->pos, "generics.md §1");
                }
                errs++;
            }
        }
    }
    return errs;
}

/* ---- prerequisite cycles (rules.md B.3) ---- */

typedef struct RNode {
    const HirDef *d;
    const HirDef **pre;
    uint32_t npre;
    bool built;
    uint8_t color;                      /* 0 white, 1 gray, 2 black */
} RNode;

typedef struct RGraph {
    GenCtx *g;
    RNode *v;
    uint32_t n, cap;
} RGraph;

static uint32_t rg_find(const RGraph *gr, const HirDef *d) {
    uint32_t i;

    for (i = 0; i < gr->n; i++)
        if (gr->v[i].d == d)
            return i;
    return UINT32_MAX;
}

static uint32_t rg_add(RGraph *gr, const HirDef *d) {
    uint32_t i = rg_find(gr, d);

    if (i != UINT32_MAX)
        return i;
    if (gr->n == gr->cap) {
        uint32_t cap = gr->cap ? gr->cap * 2u : 16u;
        RNode *nv = arena_alloc(gr->g->ar, (size_t)cap * sizeof *nv);

        if (gr->n)
            memcpy(nv, gr->v, (size_t)gr->n * sizeof *nv);
        gr->v = nv;
        gr->cap = cap;
    }
    i = gr->n++;
    memset(&gr->v[i], 0, sizeof gr->v[i]);
    gr->v[i].d = d;
    return i;
}

static void rg_add_pre(RGraph *gr, uint32_t u, const HirDef *pre) {
    RNode *nd;

    if (!pre || pre->kind != DK_REQ)
        return;
    nd = &gr->v[u];
    if (rg_find(gr, pre) == UINT32_MAX)
        (void)rg_add(gr, pre);
    nd = &gr->v[u];                     /* rg_add may have moved gr->v */
    {
        uint32_t n = nd->npre;
        const HirDef **nv = arena_alloc(gr->g->ar, (size_t)(n + 1) * sizeof *nv);

        if (n)
            memcpy(nv, nd->pre, (size_t)n * sizeof *nv);
        nv[n] = pre;
        nd->pre = nv;
        nd->npre = n + 1;
    }
}

static void rg_build_pre(RGraph *gr, uint32_t u) {
    const HirDef *d = gr->v[u].d;
    const Node *w = d && d->ast ? ast_where_of(d->ast) : NULL;
    uint32_t i;

    if (gr->v[u].built)
        return;
    gr->v[u].built = true;
    if (w) {
        for (i = 0; i < w->list.n; i++) {
            const Node *c = w->list.v[i];
            HirDef *head;

            if (!c || c->kind != NK_CONSTRAINT)
                continue;
            head = resolve_head(gr->g, d, c->a);
            if (head && head->kind == DK_REQ)
                rg_add_pre(gr, u, head);
        }
        return;
    }
    {
        const HirTys *pre = genh_req_prereqs(d);

        for (i = 0; pre && i < pre->n; i++) {
            const HirTy *t = pre->v[i];

            if (t && t->kind == HT_NAME && t->def && t->def->kind == DK_REQ)
                rg_add_pre(gr, u, t->def);
        }
    }
}

/* The DFS path.  The graph grows during the walk (rg_build_pre adds each
   prerequisite head, including one declared in another unit), so the path is
   sized from the graph's own node count and grown whenever the graph has
   grown past it: it can never be shorter than the depth of the walk. */
typedef struct RStack {
    uint32_t *v;
    uint32_t cap;
} RStack;

static void rstack_set(RGraph *gr, RStack *st, uint32_t depth, uint32_t u) {
    if (depth >= st->cap) {
        uint32_t cap = gr->n > depth ? gr->n + 1 : depth + 1;
        uint32_t *nv = arena_alloc(gr->g->ar, (size_t)cap * sizeof *nv);

        if (st->v && st->cap)
            memcpy(nv, st->v, (size_t)st->cap * sizeof *nv);
        st->v = nv;
        st->cap = cap;
    }
    st->v[depth] = u;
}

static uint32_t rg_dfs(RGraph *gr, uint32_t u, RStack *st, uint32_t depth) {
    uint32_t errs = 0;
    uint32_t i;

    gr->v[u].color = 1;
    rstack_set(gr, st, depth, u);
    rg_build_pre(gr, u);
    for (i = 0; i < gr->v[u].npre; i++) {
        const HirDef *pr = gr->v[u].pre[i];
        uint32_t w = rg_find(gr, pr);

        if (w == UINT32_MAX)
            continue;
        if (gr->v[w].color == 1) {
            uint32_t k, start = 0;

            for (k = 0; k <= depth; k++)
                if (st->v[k] == w) {
                    start = k;
                    break;
                }
            if (gr->g->dg) {
                DiagId id = diag_add(gr->g->dg, SEV_ERROR, E_505,
                    gr->v[u].d->pos, "the prerequisites of requirement `%s` form a cycle",
                    decl_name(gr->g, gr->v[u].d));

                for (k = start; k + 1 <= depth; k++)
                    diag_note(gr->g->dg, id, gr->v[st->v[k]].d->pos,
                              "`%s` requires `%s`",
                              decl_name(gr->g, gr->v[st->v[k]].d),
                              decl_name(gr->g, gr->v[st->v[k + 1]].d));
                diag_note(gr->g->dg, id, gr->v[w].d->pos, "`%s` requires `%s` again",
                          decl_name(gr->g, gr->v[u].d), decl_name(gr->g, gr->v[w].d));
            }
            errs++;
            continue;
        }
        if (gr->v[w].color == 0)
            errs += rg_dfs(gr, w, st, depth + 1);
    }
    gr->v[u].color = 2;
    return errs;
}

static uint32_t check_prereq_cycles(GenCtx *g, Unit u) {
    const HirUnit *hu = genh_unit(u);
    RGraph gr;
    RStack st;
    uint32_t errs = 0;
    uint32_t i;
    uint32_t nreq = 0;

    memset(&gr, 0, sizeof gr);
    gr.g = g;
    if (!g || !hu)
        return 0;
    for (i = 0; i < hu->items.n; i++)
        if (hu->items.v[i] && hu->items.v[i]->kind == DK_REQ)
            nreq++;
    for (i = 0; i < hu->hidden.n; i++)
        if (hu->hidden.v[i] && hu->hidden.v[i]->kind == DK_REQ)
            nreq++;
    if (!nreq)
        return 0;
    for (i = 0; i < hu->items.n; i++)
        if (hu->items.v[i] && hu->items.v[i]->kind == DK_REQ)
            (void)rg_add(&gr, hu->items.v[i]);
    for (i = 0; i < hu->hidden.n; i++)
        if (hu->hidden.v[i] && hu->hidden.v[i]->kind == DK_REQ)
            (void)rg_add(&gr, hu->hidden.v[i]);
    memset(&st, 0, sizeof st);
    for (i = 0; i < gr.n; i++)
        if (gr.v[i].color == 0)
            errs += rg_dfs(&gr, i, &st, 0);
    return errs;
}

/* ---- satisfaction parameters occur in the argument list (rules.md B.5) ---- */

static uint32_t check_sat_params(GenCtx *g, const HirDef *d) {
    const Node *ast = d->ast;
    const Node *gen;
    uint32_t errs = 0;
    uint32_t i, k;

    if (!ast || ast->kind != NK_SATISFY)
        return 0;
    gen = ast_generics_of(ast);
    if (!gen)
        return 0;
    for (i = 0; i < gen->list.n; i++) {
        const Node *gp = gen->list.v[i];
        bool found = false;

        if (!gp || gp->kind != NK_GPARAM)
            continue;
        for (k = 0; k < ast->list.n && !found; k++)
            if (ast_node_mentions(ast->list.v[k], gp->name))
                found = true;
        if (!found) {
            if (g->dg) {
                DiagId id = diag_add(g->dg, SEV_ERROR, E_508, node_pos(gp),
                    "parameter `%s` of this satisfaction does not occur in its argument list",
                    sym_text(g, gp->name));
                diag_note(g->dg, id, d->pos,
                          "every satisfaction parameter must occur in the argument list, and "
                          "no other free name may (rules.md B.5)");
            }
            errs++;
        }
    }
    return errs;
}

/* ---- E321: no self methods on a type that satisfies Deref ---- */

static bool method_of(const HirDef *m, const HirDef *it) {
    if (!m || m->kind != DK_METHOD)
        return false;
    if (m->as.fn.self_ty)
        return m->as.fn.self_ty == it;
    return m->ast && m->ast->kind == NK_FN && m->ast->a &&
           m->ast->a->kind == NK_TYPE_HEAD && m->ast->a->name == it->name;
}

static bool has_self_receiver(GenCtx *g, const HirDef *m) {
    uint32_t i;

    if (!m || m->kind != DK_METHOD)
        return false;
    for (i = 0; i < m->as.fn.params.n; i++) {
        const HirDef *p = m->as.fn.params.v[i];

        if (!p)
            continue;
        if (p->kind == DK_TPARAM || p->kind == DK_CPARAM || p->kind == DK_LPARAM)
            continue;
        return sym_is(g, p->name, "self");
    }
    return false;
}

static ReqId prelude_req_id(GenCtx *g, PreludeReq k) {
    ReqId r = req_known(g, k);
    Decl d;

    if (r)
        return r;
    if (g && g->host.wk) {
        d = g->host.wk(g->host.ud, (uint32_t)k);
        if (d)
            r = req_by_decl(g, d);
    }
    return r;
}

static bool sat_matches_first(GenCtx *g, const Sat *s, const Type *adt) {
    Subst sb;

    if (!s || !s->nargs || !s->args || !s->args[0] || !adt)
        return false;
    subst_init(&sb, g->ar);
    return ty_match(g->tc, s->args[0], adt, s->def, &sb);
}

uint32_t deref_check_self_methods(GenCtx *g, const Type *adt, const Decl *methods,
                                  uint32_t n) {
    ReqId r;
    SatList cands;
    bool deref = false;
    uint32_t errs = 0;
    uint32_t i;

    if (!g || !g->tc || !adt || !methods || !n)
        return 0;
    r = prelude_req_id(g, PR_DEREF);
    if (!r)
        return 0;
    cands = sattab_candidates(g, r, adt);
    for (i = 0; i < cands.n && !deref; i++) {
        const Sat *s = sat_get(g, cands.ids[i]);

        if (sat_matches_first(g, s, adt))
            deref = true;
    }
    if (!deref)
        return 0;
    {
        const HirDef *ad = genh_def(adt->decl);
        const char *tname = ad ? decl_name(g, ad) : "?";

        for (i = 0; i < n; i++) {
            const HirDef *m = genh_def(methods[i]);

            if (!m || m->kind != DK_METHOD || !has_self_receiver(g, m))
                continue;
            if (g->dg) {
                DiagId id = diag_add(g->dg, SEV_ERROR, E_321, m->pos,
                    "type `%s` satisfies `Deref` and may not declare method `%s` with a `self` "
                    "receiver", tname, decl_name(g, m));
                diag_note(g->dg, id, m->pos,
                          "a `Deref` type's operations are qualified associated functions "
                          "(language.md §6.7, §7.2, Q155)");
            }
            errs++;
        }
    }
    return errs;
}

/* A private item is recorded twice in a unit: in `items`, and in `hidden`
   (resolve_unit.c keeps the private names for the interface).  Visiting it
   in both lists reported each declaration rule twice, and `check_methods_for`
   also collected a private method from both lists, so one offending method
   produced E321 four times (ISS-675 #3). */
static bool defs_have(const HirDefs *ds, const HirDef *d) {
    uint32_t i;

    if (!ds || !d)
        return false;
    for (i = 0; i < ds->n; i++)
        if (ds->v[i] == d)
            return true;
    return false;
}

static uint32_t check_methods_for(GenCtx *g, const HirDef *d) {
    const HirUnit *hu = d && d->unit ? d->unit : NULL;
    const Type *adt = d ? d->ty : NULL;
    Decl *ms;
    uint32_t n = 0;
    uint32_t errs = 0;
    uint32_t i, pass;

    if (!hu || !adt || (d->kind != DK_STRUCT && d->kind != DK_UNION && d->kind != DK_ENUM))
        return 0;
    for (pass = 0; pass < 2; pass++) {
        const HirDefs *ds = pass == 0 ? &hu->items : &hu->hidden;

        for (i = 0; i < ds->n; i++) {
            const HirDef *m = ds->v[i];

            if (!method_of(m, d))
                continue;
            if (pass == 1 && defs_have(&hu->items, m))
                continue;   /* already seen in `items` */
            n++;
        }
    }
    if (!n)
        return 0;
    ms = arena_alloc(g->ar, (size_t)n * sizeof *ms);
    n = 0;
    for (pass = 0; pass < 2; pass++) {
        const HirDefs *ds = pass == 0 ? &hu->items : &hu->hidden;

        for (i = 0; i < ds->n; i++) {
            const HirDef *m = ds->v[i];

            if (!method_of(m, d))
                continue;
            if (pass == 1 && defs_have(&hu->items, m))
                continue;
            ms[n++] = genh_decl(m);
        }
    }
    errs += deref_check_self_methods(g, adt, ms, n);
    return errs;
}

/* ---- per-item and per-unit drivers ---- */

uint32_t decl_rules_item(GenCtx *g, Decl decl) {
    const HirDef *d = genh_def(decl);
    const Node *ast;
    uint32_t errs = 0;

    if (!g || !d)
        return 0;
    ast = d->ast;
    switch (d->kind) {
    case DK_STRUCT:
    case DK_ENUM:
        errs += check_type_where(g, d, ast);
        errs += check_generic_params(g, d, ast);
        break;
    case DK_UNION:
        errs += check_type_where(g, d, ast);
        errs += check_generic_params(g, d, ast);
        errs += check_union_decl(g, d, ast);
        break;
    case DK_REQ:
        errs += check_generic_params(g, d, ast);
        break;
    case DK_SATISFY:
        errs += check_generic_params(g, d, ast);
        errs += check_sat_params(g, d);
        break;
    case DK_ALIAS:
    case DK_FN:
    case DK_METHOD:
    case DK_FOREIGN_FN:
    case DK_CTFN:
        errs += check_generic_params(g, d, ast);
        break;
    default:
        break;
    }
    if (d->kind == DK_STRUCT || d->kind == DK_UNION || d->kind == DK_ENUM)
        errs += check_methods_for(g, d);
    return errs;
}

uint32_t decl_rules_unit(GenCtx *g, Unit u) {
    const HirUnit *hu = genh_unit(u);
    uint32_t errs = 0;
    uint32_t i;

    if (!g || !hu)
        return 0;
    for (i = 0; i < hu->items.n; i++)
        errs += decl_rules_item(g, genh_decl(hu->items.v[i]));
    for (i = 0; i < hu->hidden.n; i++)
        if (!defs_have(&hu->items, hu->hidden.v[i]))
            errs += decl_rules_item(g, genh_decl(hu->hidden.v[i]));
    errs += check_prereq_cycles(g, u);
    return errs;
}
