#include <stdlib.h>
#include <string.h>

#include "resolve.h"

#include "sema.h"
#include "ct/hyg.h"
#include "ct/hyg_stamp.h"
#include "scope.h"
#include "ast_view.h"
#include "ct/ct.h"
#include "ct/expand_call.h"
#include "syntax/parser.h"

static HirStmt *mk(Sema *s, uint32_t kind, const Node *n) {
    HirStmt *st = arena_alloc(s->arena, sizeof *st);

    st->kind = kind;
    st->pos = node_pos(n);
    st->ast = n;
    return st;
}

/* A block's statement vector cannot be sized from the AST element count: a
 * `when` element expands to the statements of its taken branch, so one
 * element can become many (SH-C1). Collect into a growable vector and copy
 * the final contents into the arena once, so the arena block handed to the
 * rest of the pipeline is exactly as long as the statement list. */
static void stmts_push(HirStmts *out, uint32_t *cap, HirStmt *st) {
    if (out->n == *cap) {
        *cap = *cap ? *cap * 2 : 8;
        out->v = xrealloc(out->v, (size_t)*cap * sizeof *out->v);
    }
    out->v[out->n++] = st;
}

static bool when_cond_uses_param(const HirScope *sc, const Node *n) {
    if (!n)
        return false;
    if (n->kind == NK_IDENT) {
        HirDef *d = scope_lookup(sc, n->name, 0, UINT32_MAX);

        return d && (d->kind == DK_PARAM || d->kind == DK_LOCAL);
    }
    if (n->kind == NK_PATH && n->list.n == 1 && n->list.v[0])
        return when_cond_uses_param(sc, n->list.v[0]);
    if (when_cond_uses_param(sc, n->a) || when_cond_uses_param(sc, n->b)
        || when_cond_uses_param(sc, n->c))
        return true;
    for (uint32_t i = 0; i < n->list.n; i++)
        if (when_cond_uses_param(sc, n->list.v[i]))
            return true;
    return false;
}

HirBlock *hir_block(Sema *s, HirScope *sc, const Node *n) {
    HirBlock *b;
    HirScope *inner = scope_new(s, sc, 3);
    HirStmts out = { NULL, 0 };
    uint32_t cap = 0;

    if (!n)
        return NULL;
    b = arena_alloc(s->arena, sizeof *b);
    b->scope = inner;
    b->pos = node_pos(n);
    if (n->kind == NK_BLOCK) {
        for (uint32_t i = 0; i < n->list.n; i++) {
            HirStmt *st;

            if (n->list.v[i] && n->list.v[i]->kind == NK_WHEN
                && !(ct_expand_ctfn_active() && when_cond_uses_param(inner, n->list.v[i]->a))) {
                const Node *seq = ct_when_branch(s, sc->unit, inner, UINT32_MAX, n->list.v[i]);

                if (seq && seq->kind == NK_BLOCK)
                    for (uint32_t k = 0; k < seq->list.n; k++) {
                        st = hir_stmt(s, inner, seq->list.v[k]);
                        if (st)
                            stmts_push(&out, &cap, st);
                    }
                continue;
            }
            st = hir_stmt(s, inner, n->list.v[i]);
            if (st)
                stmts_push(&out, &cap, st);
        }
        b->tail = n->a ? hir_expr(s, inner, UINT32_MAX, n->a) : NULL;
    }
    if (out.n) {
        HirStmt **v = arena_alloc(s->arena, (size_t)out.n * sizeof *v);

        memcpy(v, out.v, (size_t)out.n * sizeof *v);
        free(out.v);
        out.v = v;
    }
    b->stmts = out;
    return b;
}

/* a declared type on a local is visible to `meta.type_of` before
 * the type checker reaches the binding. The typer records `st->ty` on each
 * binder when it checks the declaration (let_pat.c bind_simple), but a
 * compile-time call in a run-time body is expanded while the body's HIR is
 * built (hir_expr's NK_CALL hook), which is before the typer walks the
 * statement: with `tn(t: expr) -> str(static) { return type_name(type_of(t)); }`,
 * `const a: i32 = 1; const s = tn(a);` in a run-time body gave
 * `E399: 'a' has no type yet`. `meta.type_of`'s own fill_value_tys
 * (ct/meta_typeof.c) elaborates `as.local.ty` on demand, so recording the
 * annotation here -- where hir_build_fn.c already records a parameter's --
 * makes an annotated local behave like a parameter. An unannotated local
 * keeps no `as.local.ty` (st->ty is NULL): its type is not known until
 * inference, so `type_of` still reports the checker's E399. */
static void record_local_ty(HirPat *p, HirTy *ty) {
    if (!p || !ty)
        return;
    if (p->kind == HP_BIND) {
        if (p->def && p->def->kind == DK_LOCAL && !p->def->as.local.ty)
            p->def->as.local.ty = ty;
        return;
    }
    if (p->kind == HP_TUPLE && ty->kind == HT_TUPLE) {
        for (uint32_t i = 0; i < p->n && i < ty->args.n; i++)
            record_local_ty(p->kids[i], ty->args.v[i]);
        return;
    }
    if (p->kind == HP_STRUCT && ty->kind == HT_NAME && ty->def
        && ty->def->kind == DK_STRUCT && p->fnames) {
        for (uint32_t i = 0; i < p->n; i++) {
            for (uint32_t f = 0; f < ty->def->as.agg.fields.n; f++) {
                HirDef *fd = ty->def->as.agg.fields.v[f];

                if (fd && fd->name == p->fnames[i]) {
                    record_local_ty(p->kids[i], fd->as.field.ty);
                    break;
                }
            }
        }
    }
}

HirStmt *hir_stmt(Sema *s, HirScope *sc, const Node *n) {
    HirStmt *st;

    if (!n)
        return NULL;
    switch (n->kind) {
    case NK_LET:
        st = mk(s, HS_LET, n);
        st->pat = hir_pat(s, sc, n->a);
        if ((n->flags & NF_USING) && st->pat && st->pat->kind == HP_BIND && st->pat->def)
            st->pat->def->flags |= DF_USING;
        if ((n->flags & NF_GHOST) && st->pat && st->pat->kind == HP_BIND && st->pat->def)
            st->pat->def->flags |= DF_GHOST;
        st->ty = n->b ? hir_type(s, sc, n->b) : NULL;
        record_local_ty(st->pat, st->ty);
        {
            bool prev = s->ct_const_init;

            s->ct_const_init = n->aux == LET_CONST;
            st->init = n->c ? hir_expr(s, sc, UINT32_MAX, n->c) : NULL;
            s->ct_const_init = prev;
        }
        return st;
    case NK_ASSIGN:
        st = mk(s, HS_ASSIGN, n);
        st->e = hir_expr(s, sc, UINT32_MAX, n->a);
        st->init = hir_expr(s, sc, UINT32_MAX, n->b);
        st->op = n->aux;
        return st;
    case NK_EXPR_STMT: {
        const Node *call = n->a;
        HirDef *callee = NULL;

        if (call && call->kind == NK_CALL && s->hooks.expand && !ct_expand_ctfn_active())
            callee = ct_ctfn_callee(s, sc, call->a);
        if (callee) {
            Expansion x;

            memset(&x, 0, sizeof x);
            x.pos_kind = CT_POS_STMT;
            x.call = call;
            x.fn = callee;
            x.scope = sc;
            x.seq = UINT32_MAX;
            x.unit = sc->unit;
            if (s->hooks.expand(s, &x) != 0)
                return NULL;
            if (x.out_stmts.n == 0)
                return NULL;
            if (x.out_stmts.n == 1)
                return x.out_stmts.v[0];
            st = mk(s, HS_BLOCK, n);
            {
                HirBlock *b = arena_alloc(s->arena, sizeof *b);

                b->scope = scope_new(s, sc, 3);
                b->pos = node_pos(n);
                b->stmts = x.out_stmts;
                st->then = b;
            }
            return st;
        }
        st = mk(s, HS_EXPR, n);
        st->e = hir_expr(s, sc, UINT32_MAX, n->a);
        return st;
    }
    case NK_RETURN:
        st = mk(s, HS_RETURN, n);
        st->e = n->a ? hir_expr(s, sc, UINT32_MAX, n->a) : NULL;
        return st;
    case NK_IF:
        st = mk(s, HS_IF, n);
        st->e = hir_expr(s, sc, UINT32_MAX, n->a);
        st->then = hir_block(s, sc, n->b);
        if (!n->c) {
            st->els = NULL;
        } else if (n->c->kind == NK_BLOCK) {
            st->els = hir_block(s, sc, n->c);
        } else {
            HirBlock *b = arena_alloc(s->arena, sizeof *b);

            b->scope = scope_new(s, sc, 3);
            b->pos = node_pos(n->c);
            b->stmts.v = arena_alloc(s->arena, sizeof *b->stmts.v);
            b->stmts.v[0] = hir_stmt(s, sc, n->c);
            b->stmts.n = 1;
            st->els = b;
        }
        return st;
    case NK_WHILE:
        st = mk(s, HS_WHILE, n);
        st->e = hir_expr(s, sc, UINT32_MAX, n->a);
        st->then = hir_block(s, sc, n->b);
        return st;
    case NK_FOR_IN: {
        /* `for binder in e { }` -- the binder is a local of the loop body.
           A plain `x` (or `_`) is the existing loop variable. Every other
           irrefutable binder is lowered to a hidden loop variable plus a
           synthetic `const PAT = hidden` at the top of the body, so the
           existing let-pattern checker and SIR destructuring do the work. */
        HirScope *outer = scope_new(s, sc, 3);
        HirPat *pat = n->c ? hir_pat(s, outer, n->c) : NULL;

        st = mk(s, HS_FOR, n);
        st->pat = NULL;
        if (pat && pat->kind == HP_BIND && pat->def) {
            st->def = pat->def;
            st->def->flags |= DF_MUTABLE;
            st->def->parent = NULL;
        } else if (pat && pat->kind != HP_WILD) {
            st->def = hdef_new(s, DK_LOCAL, intern(s->in, "$for", 4),
                               node_pos(n), sc->unit);
            st->def->flags |= (DF_MUTABLE | DF_GENERATED);
            hdef_hyg(s, st->def, n);
            st->def->parent = NULL;
            scope_declare(outer, st->def);
            st->pat = pat;
        } else if (!pat && n->name) {
            st->def = hdef_new(s, DK_LOCAL, n->name, node_pos(n), sc->unit);
            st->def->flags |= DF_MUTABLE;
            hdef_hyg(s, st->def, n);
            st->def->parent = NULL;
            scope_declare(outer, st->def);
        }
        st->e = hir_expr(s, outer, UINT32_MAX, n->a);
        st->then = hir_block(s, outer, n->b);
        if (st->pat && st->def && st->then) {
            HirStmt *let = arena_alloc(s->arena, sizeof *let);
            HirExpr *rd = arena_alloc(s->arena, sizeof *rd);
            HirBlock *body = st->then;
            uint32_t i;

            memset(let, 0, sizeof *let);
            let->kind = HS_LET;
            let->pos = st->pat->pos;
            let->ast = n;
            let->pat = st->pat;
            let->def = st->def;
            memset(rd, 0, sizeof *rd);
            rd->kind = HX_LOCAL;
            rd->pos = node_pos(n);
            rd->ast = n;
            rd->def = st->def;
            let->init = rd;
            {
                HirStmt **nv = arena_alloc(s->arena,
                                           (size_t)(body->stmts.n + 1) * sizeof *nv);

                nv[0] = let;
                for (i = 0; i < body->stmts.n; i++)
                    nv[i + 1] = body->stmts.v[i];
                body->stmts.v = nv;
                body->stmts.n++;
            }
        }
        return st;
    }
    case NK_MATCH:
        st = mk(s, HS_MATCH, n);
        st->e = hir_expr(s, sc, UINT32_MAX, n);
        return st;
    case NK_BREAK:
    case NK_CONTINUE: {
        HirDef *lab = NULL;

        /* The parser records the optional label in n->name; without it a
           labelled jump is indistinguishable from an unlabelled one. */
        if (n->name)
            lab = hyg_lookup_use(s, sc, n->name, hyg_of(s, n), UINT32_MAX);
        st = mk(s, n->kind == NK_BREAK ? HS_BREAK : HS_CONTINUE, n);
        st->def = (lab && lab->kind == DK_LABEL) ? lab : NULL;
        return st;
    }
    case NK_DEFER:
        st = mk(s, HS_DEFER, n);
        st->then = hir_block(s, sc, n->a);
        return st;
    case NK_UNSAFE:
        st = mk(s, HS_UNSAFE, n);
        st->then = hir_block(s, sc, n->b);
        return st;
    case NK_ASM: {
        HirAsm *a = arena_alloc(s->arena, sizeof *a);
        uint32_t nops = 0, nclob = 0;

        memset(a, 0, sizeof *a);
        st = mk(s, HS_ASM, n);
        st->asm_s = a;
        if (n->list.n > 0 && n->list.v[0]) {
            const Node *t0 = n->list.v[0];

            a->tpl_pos = node_pos(t0);
            if (t0->kind == NK_STRING) {
                a->tpl = t0->name;
                a->has_tpl = true;
            } else {
                sema_diag(s, SEV_ERROR, 300, node_pos(t0), 0,
                          "asm template must be a string literal");
            }
        } else {
            sema_diag(s, SEV_ERROR, 300, node_pos(n), 0,
                      "asm requires a template string literal");
        }
        for (uint32_t i = 1; i < n->list.n; i++) {
            const Node *it = n->list.v[i];

            if (!it)
                continue;
            if (it->kind == NK_ASM_OP && it->aux == ASM_CLOBBER)
                nclob += it->list.n;
            else if (it->kind == NK_ASM_OP && it->aux == ASM_OPTIONS)
                ;
            else
                nops++;
        }
        if (nops)
            a->ops = arena_alloc(s->arena, nops * sizeof *a->ops);
        if (nclob)
            a->clobbers = arena_alloc(s->arena, nclob * sizeof *a->clobbers);
        for (uint32_t i = 1; i < n->list.n; i++) {
            const Node *it = n->list.v[i];

            if (!it)
                continue;
            if (it->kind == NK_ASM_OP && it->aux == ASM_CLOBBER) {
                for (uint32_t k = 0; k < it->list.n; k++)
                    if (it->list.v[k] && it->list.v[k]->kind == NK_STRING)
                        a->clobbers[a->nclobbers++] = it->list.v[k]->name;
            } else if (it->kind == NK_ASM_OP && it->aux == ASM_OPTIONS) {
                for (uint32_t k = 0; k < it->list.n; k++) {
                    const Node *opt = it->list.v[k];
                    const char *nm = (opt && opt->name) ? intern_str(s->in, opt->name, NULL) : "";

                    if (strcmp(nm, "pure") == 0)                 a->opts |= ASM_OPT_PURE;
                    else if (strcmp(nm, "nomem") == 0)           a->opts |= ASM_OPT_NOMEM;
                    else if (strcmp(nm, "nostack") == 0)         a->opts |= ASM_OPT_NOSTACK;
                    else if (strcmp(nm, "preserves_flags") == 0) a->opts |= ASM_OPT_PRESERVES_FLAGS;
                    else if (strcmp(nm, "readonly") == 0)        a->opts |= ASM_OPT_READONLY;
                    else if (strcmp(nm, "noreturn") == 0)        a->opts |= ASM_OPT_NORETURN;
                    else if (strcmp(nm, "att_syntax") == 0)      a->opts |= ASM_OPT_ATT_SYNTAX;
                    else
                        sema_diag(s, SEV_ERROR, 300, opt ? node_pos(opt) : node_pos(it), 0,
                                  "unknown asm option '%s'", nm);
                }
            } else if (it->kind == NK_ASM_OP) {
                HirAsmOp *op = &a->ops[a->nops++];

                memset(op, 0, sizeof *op);
                op->kind = (uint8_t)it->aux;
                op->is_phys = (it->flags & NF_RAW) != 0;
                op->reg = it->name;
                op->expr = it->a ? hir_expr(s, sc, UINT32_MAX, it->a) : NULL;
                op->pos = node_pos(it);
            } else {
                /* Legacy bare operand: treat as `in(reg) expr`. */
                HirAsmOp *op = &a->ops[a->nops++];

                memset(op, 0, sizeof *op);
                op->kind = HASM_IN;
                op->is_phys = false;
                op->reg = intern(s->in, "reg", 3);
                op->expr = hir_expr(s, sc, UINT32_MAX, it);
                op->pos = node_pos(it);
            }
        }
        return st;
    }
    case NK_GOTO:
        st = mk(s, HS_GOTO, n);
        st->def = NULL;
        st->e = NULL;
        return st;
    case NK_LABEL: {
        /* `outer: while c { }` or `lbl: var x = 1;` -- the label names a
           following statement. A labeled declaration remains in the enclosing
           block's scope, so do not wrap it in a throwaway child scope. */
        HirBlock *b = arena_alloc(s->arena, sizeof *b);

        st = mk(s, HS_LABEL, n);
        st->def = hdef_new(s, DK_LABEL, n->name, node_pos(n), sc->unit);
        scope_declare(sc, st->def);
        b->scope = sc;
        b->pos = node_pos(n);
        if (n->a) {
            HirStmt *body = hir_stmt(s, sc, n->a);

            if (body) {
                b->stmts.v = arena_alloc(s->arena, sizeof *b->stmts.v);
                b->stmts.v[0] = body;
                b->stmts.n = 1;
            }
        }
        st->then = b;
        return st;
    }
    case NK_BLOCK:
        st = mk(s, HS_BLOCK, n);
        st->then = hir_block(s, sc, n);
        return st;
    case NK_TEST:
        sema_diag(s, SEV_ERROR, 213, node_pos(n), 0, "a test item must be at item level");
        st = mk(s, HS_ITEM, n);
        st->def = hir_item(s, sc, n);
        return st;
    case NK_FN: case NK_STRUCT: case NK_UNION: case NK_ENUM: case NK_TYPE_ALIAS:
    case NK_CONST: case NK_VAR: case NK_EXTERN: case NK_REQUIREMENT:
    case NK_LAW: case NK_SATISFY: case NK_IMPORT: case NK_PRAGMA: case NK_ITEM_CALL:
        st = mk(s, HS_ITEM, n);
        st->def = hir_item(s, sc, n);
        return st;
    case NK_WHEN:
        if (ct_expand_ctfn_active()) {
            st = mk(s, HS_IF, n);
            st->e = hir_expr(s, sc, UINT32_MAX, n->a);
            st->then = hir_block(s, sc, n->b);
            if (!n->c) {
                st->els = NULL;
            } else if (n->c->kind == NK_BLOCK) {
                st->els = hir_block(s, sc, n->c);
            } else {
                HirBlock *b = arena_alloc(s->arena, sizeof *b);
                HirStmt *cs = hir_stmt(s, sc, n->c);

                b->scope = scope_new(s, sc, 3);
                b->pos = node_pos(n->c);
                b->stmts.v = cs ? arena_alloc(s->arena, sizeof *b->stmts.v) : NULL;
                if (cs) {
                    b->stmts.v[0] = cs;
                    b->stmts.n = 1;
                } else {
                    b->stmts.n = 0;
                }
                b->tail = NULL;
                st->els = b;
            }
            return st;
        }
        st = mk(s, HS_WHEN_CT, n);
        return st;
    default:
        return mk(s, HS_OTHER, n);
    }
}
