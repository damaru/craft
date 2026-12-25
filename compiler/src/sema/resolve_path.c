#include "resolve.h"

#include <string.h>

#include "interface.h"
#include "scope.h"
#include "prelude.h"
#include "modules.h"
#include "sema.h"
#include "ct/hyg.h"
#include "ct/hyg_stamp.h"
#include "ast_view.h"
#include "cinclude.h"

/* Q166: associated functions of a builtin type constructor (`gc.new`,...)
   are methods declared in the provided prelude and found by head name. */
HirDef *resolve_ctor_member(Sema *s, Sym ctor_name, Sym name) {
    uint32_t mi, i;

    if (!s)
        return NULL;
    for (mi = 0; mi < s->nmods; mi++) {
        Module *mod = s->mods[mi];
        HirUnit *u;

        if (!mod || !mod->provided || !mod->unit)
            continue;
        u = mod->unit;
        for (i = 0; i < u->items.n; i++) {
            HirDef *d = u->items.v[i];

            if (!d || d->kind != DK_METHOD || d->name != name)
                continue;
            if (d->ast && d->ast->kind == NK_FN && d->ast->a &&
                d->ast->a->kind == NK_TYPE_HEAD &&
                d->ast->a->name == ctor_name)
                return d;
        }
    }
    return NULL;
}

static HirDef *member_of(Sema *s, HirDef *base, Sym name, Pos at) {
    HirDef *m = NULL;

    if (!base)
        return NULL;
    switch (base->kind) {
    case DK_MODULE: {
        Exports *exp = base->as.mod.exp;

        if (base->as.mod.mod && base->as.mod.mod->exp)
            exp = base->as.mod.mod->exp;

        if (exp)
            m = scope_member(exp->pub, name);
        if (!m) {
            HirDef *priv = exp ? scope_member(exp->defscope, name) : NULL;

            if (priv && !(priv->flags & DF_PUB))
                sema_diag(s, SEV_ERROR, 204, at, 0, "'%s' is private to its unit",
                          intern_str(s->in, name, NULL));
            else
                sema_diag(s, SEV_ERROR, 200, at, 0, "module has no item '%s'",
                          intern_str(s->in, name, NULL));
            return NULL;
        }
        return m;
    }
    case DK_STRUCT:
    case DK_UNION:
        return scope_member(base->as.agg.members, name);
    case DK_ENUM:
        m = scope_member(base->as.en.members, name);
        for (uint32_t i = 0; !m && i < base->as.en.variants.n; i++)
            if (base->as.en.variants.v[i]->name == name)
                return base->as.en.variants.v[i];
        return m;
    case DK_ALIAS:
        return member_of(s, hty_head(base->as.alias.target), name, at);
    case DK_CTOR:
        /* Q166: associated functions of a builtin type constructor (`gc.new`,
           ...) are methods declared in the prelude and found by head name. */
        return resolve_ctor_member(s, base->name, name);
    default:
        return NULL;
    }
}

/* Q67: naming a C macro (or a C declaration) a `cinclude`d header carries
   but the translator refused is an error that names the name, its header
   and the libcraft wrapper. No diagnostic code is assigned to it (the plan
   leaves it codeless). Reported at the use. */
static bool untr_report(Sema *s, Sym name, const char *hdr, bool macro, Pos at) {
    if (macro)
        sema_diag(s, SEV_ERROR, 0, at, 0,
                  "C macro '%s' in header '%s' has no Craft translation (Q67); "
                  "write a libcraft wrapper function and call it instead",
                  intern_str(s->in, name, NULL), hdr ? hdr : "?");
    else
        sema_diag(s, SEV_ERROR, 0, at, 0,
                  "C declaration '%s' in header '%s' has no Craft translation (Q65); "
                  "write a libcraft wrapper function and call it instead",
                  intern_str(s->in, name, NULL), hdr ? hdr : "?");
    return true;
}

static bool untr_use(Sema *s, const HirUnit *u, Sym name, Pos at) {
    const char *hdr = NULL;
    bool macro = false;

    if (!cinclude_untranslated(u, name, &hdr, &macro))
        return false;
    return untr_report(s, name, hdr, macro, at);
}

/* ---- generics CB-5: unqualified protocol operation (Q93, generics.md §4) ----
   A protocol's operation is not a module-scope name, so an unqualified
   `speak(x)` in a body constrained by `where Talk(T)` would be E200 before
   typeck can route it. When ordinary resolution has failed, a single-segment
   name that names an operation of a protocol in the enclosing function's
   `where` clause, applied to one of its type parameters, resolves to a
   synthetic protocol-operation declaration whose base is that parameter;
   hir_build_expr turns that into the `T.op` call shape check_qual_op routes
   through op_lookup. The ordinary lookup has already run, so a plain name in
   scope still wins and the collision case keeps its E300/E512 behaviour. */

static const Node *enclosing_fn_ast(const HirScope *scope) {
    for (; scope; scope = scope->parent)
        if (scope->fn_ast)
            return scope->fn_ast;
    return NULL;
}

static HirDef *find_type_param(const HirScope *scope, Sym name) {
    for (; scope; scope = scope->parent)
        for (uint32_t i = 0; i < scope->n; i++) {
            HirDef *d = scope->v[i];

            if (d && d->name == name && d->kind == DK_TPARAM)
                return d;
        }
    return NULL;
}

static bool req_declares_op(const HirDef *req, Sym name) {
    if (!req || req->kind != DK_REQ || !name)
        return false;
    if (req->ast && req->ast->kind == NK_REQUIREMENT) {
        for (uint32_t i = 0; i < req->ast->list.n; i++) {
            const Node *m = req->ast->list.v[i];

            if (m && m->kind == NK_FN && m->name == name)
                return true;
        }
    }
    for (uint32_t i = 0; i < req->as.req.ops.n; i++)
        if (req->as.req.ops.v[i] && req->as.req.ops.v[i]->name == name)
            return true;
    return false;
}

static Sym type_node_name(const Node *t) {
    if (!t)
        return 0;
    if (t->kind == NK_IDENT)
        return t->name;
    if (t->kind == NK_PATH && t->list.n == 1)
        return t->list.v[0]->name;
    return 0;
}

static int resolve_path_impl(Sema *s, HirScope *scope, uint32_t seq, const Node *path,
                             ResolvedPath *out, bool allow_req_op);

static HirDef *req_op_fallback(Sema *s, HirScope *scope, const Node *path, Sym name,
                               HirDef **out_tparam) {
    const Node *fn;
    const Node *where;
    HirUnit *uhu = NULL;
    const HirScope *root = scope;

    if (!s || !scope || !path || !name)
        return NULL;
    if (path->kind == NK_PATH && path->list.n != 1)
        return NULL;
    fn = enclosing_fn_ast(scope);
    if (!fn || fn->kind != NK_FN)
        return NULL;
    where = fn->d;
    if (!where || where->kind != NK_WHERE)
        return NULL;
    while (root && root->parent)
        root = root->parent;
    if (root)
        uhu = root->unit;
    for (uint32_t i = 0; i < where->list.n; i++) {
        const Node *c = where->list.v[i];
        ResolvedPath rp;
        HirDef *tp;

        if (!c || c->kind != NK_CONSTRAINT || !c->a || !c->list.n)
            continue;
        if (resolve_path_impl(s, scope, UINT32_MAX, c->a, &rp, false) != 0 ||
            !rp.def || rp.def->kind != DK_REQ)
            continue;
        tp = find_type_param(scope, type_node_name(c->list.v[0]));
        if (!tp)
            continue;
        if (!req_declares_op(rp.def, name))
            continue;
        if (out_tparam)
            *out_tparam = tp;
        {
            HirDef *op = hdef_new(s, DK_REQ_OP, name, node_pos(path), uhu);

            op->parent = rp.def;
            return op;
        }
    }
    return NULL;
}

static int resolve_path_impl(Sema *s, HirScope *scope, uint32_t seq, const Node *path,
                             ResolvedPath *out, bool allow_req_op) {
    const HirScope *uroot = scope;
    HirUnit *uhu = NULL;
    HirDef *def;
    Sym first;

    while (uroot && uroot->parent)
        uroot = uroot->parent;
    if (uroot)
        uhu = uroot->unit;
    if (!out)
        return 1;
    memset(out, 0, sizeof *out);
    if (!path)
        return 1;
    if (path->kind == NK_IDENT) {
        first = path->name;
    } else if (path->kind == NK_PATH && path->list.n) {
        first = path->list.v[0]->name;
    } else {
        return 1;
    }

    def = hyg_lookup_use(s, scope, first, path ? hyg_of(s, path) : 0, UINT32_MAX);
    /* A name written in an imported `comptime fn` resolves at its definition site.
       The expansion driver sets ct_defsite while it builds the result. */
    if (!def && s->ct_defsite && s->ct_defsite != scope)
        def = scope_lookup(s->ct_defsite, first, 0, UINT32_MAX);
    if (!def) {
        /* a name made visible by unqualified imports */
        const HirScope *root = scope;
        HirUnit *u = NULL;
        HirDef *hit = NULL;
        HirDef *hit2 = NULL;
        const char *mod1 = NULL, *mod2 = NULL;

        while (root && root->parent)
            root = root->parent;
        if (root)
            u = root->unit;
        HirDef *priv = NULL;

        if (u) {
            for (uint32_t i = 0; i < u->nimports; i++) {
                struct ImportRec *ir = &u->imports[i];
                Exports *exp = ir->mod ? ir->mod->exp : NULL;
                HirDef *cand;

                if (ir->alias || !exp)
                    continue;
                cand = scope_member(exp->pub, first);
                if (!cand) {
                    cand = scope_member(exp->defscope, first);
                    if (cand && !(cand->flags & DF_PUB) && !priv) {
                        priv = cand;
                    }
                    continue;
                }
                if (!hit) {
                    hit = cand;
                    mod1 = ir->mod->path;
                } else if (cand != hit) {
                    hit2 = cand;
                    mod2 = ir->mod->path;
                }
            }
        }
        if (hit && hit2) {
            sema_diag(s, SEV_ERROR, 203, node_pos(path), 0,
                      "'%s' is provided by both %s and %s",
                      intern_str(s->in, first, NULL), mod1, mod2);
            return 1;
        }
        if (hit) {
            def = hit;
        } else if (priv) {
            sema_diag(s, SEV_ERROR, 204, node_pos(path), 0,
                      "'%s' is private to its unit",
                      intern_str(s->in, first, NULL));
            return 1;
        }
    }
    if (!def)
        def = prelude_prim(s, first);
    if (!def && untr_use(s, uhu, first, node_pos(path)))
        return 1;
    if (!def && allow_req_op) {
        HirDef *tp = NULL;

        def = req_op_fallback(s, scope, path, first, &tp);
        if (def) {
            out->def = def;
            out->base = tp;
            return 0;
        }
    }
    if (!def) {
        sema_diag(s, SEV_ERROR, 200, node_pos(path), 0, "unresolved name '%s'",
                  intern_str(s->in, first, NULL));
        return 1;
    }
    if (seq != UINT32_MAX && def->seq >= seq) {
        DiagId id = diag_add(s->diags, SEV_ERROR, 200, node_pos(path), "unresolved name '%s'",
                             intern_str(s->in, first, NULL));

        diag_note(s->diags, id, def->pos, "declared later; compile-time code sees items in source order");
        return 1;
    }
    out->def = def;
    out->base = def;

    for (uint32_t i = 1; i < (path->kind == NK_PATH ? path->list.n : 1); i++) {
        Sym name = path->list.v[i]->name;

        if (def && def->kind == DK_MODULE && def->as.mod.mod &&
            def->as.mod.mod->root && strcmp(def->as.mod.mod->root, "cinclude") == 0 &&
            untr_use(s, uhu, name, node_pos(path->list.v[i]))) {
            out->def = NULL;
            return 1;
        }
        {
            HirDef *prev = def;

            def = member_of(s, prev, name, node_pos(path->list.v[i]));
            if (!def) {
                if (prev && prev->kind == DK_CTOR) {
                    sema_diag(s, SEV_ERROR, 200, node_pos(path), 0,
                              "unresolved name '%s'",
                              intern_str(s->in, first, NULL));
                }
                out->def = NULL;
                return 1;
            }
        }
        out->def = def;
    }
    return out->def ? 0 : 1;
}

int resolve_path(Sema *s, HirScope *scope, uint32_t seq, const Node *path, ResolvedPath *out) {
    return resolve_path_impl(s, scope, seq, path, out, true);
}

int resolve_member(Sema *s, HirDef *base, Sym name, Pos at, ResolvedPath *out) {
    if (base && base->kind == DK_MODULE && base->as.mod.mod &&
        base->as.mod.mod->cinx) {
        const char *hdr = NULL;
        bool macro = false;

        if (cinclude_xlate_untranslated(base->as.mod.mod->cinx, name, &hdr, &macro) &&
            untr_report(s, name, hdr, macro, at)) {
            if (out)
                memset(out, 0, sizeof *out);
            return 1;
        }
    }
    HirDef *d = member_of(s, base, name, at);

    if (out) {
        /* Start from the empty path, as resolve_path does: a caller's stack
           ResolvedPath (hir_build_expr.c's NK_DOT) is otherwise left with
           garbage in via_alias, which the HIR and sci_write_ct then read. */
        memset(out, 0, sizeof *out);
        out->base = base;
        out->def = d;
        out->used = 2;
    }
    return d ? 0 : 1;
}

HirDef *res_assoc(Sema *s, const HirTy *head, Sym name) {
    HirDef *d;

    (void)s;
    if (!head)
        return NULL;
    if (head->kind == HT_NAME)
        return member_of(s, hty_head(head) ? hty_head(head) : head->def, name, head->pos);
    return NULL;
    (void)d;
}
