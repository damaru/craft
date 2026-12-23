#include "dropck.h"

#include <string.h>

#include "sema.h"
#include "syntax/ast.h"

/* The `may_dangle` bitmask of a `Drop` implementation (spec/borrow-checker.md
   §10.4, Q192/Q207).

   A type parameter P of `implement (...) Drop(C(...))` is may_dangle when
     - the implementation is declared `unsafe implement` and carries
       `pragma(may_dangle(P))`; or
     - P is a type parameter that appears in no `where` constraint of the
       implementation and the bound `drop` body contains no `unsafe` block.

   The interface writer runs before the generics stage's implementation collection
   (`ensure_current` writes a rebuilt unit right after `unit_process`), so
   both the pragma and the automatic classification are read from the AST
   here: the bound `drop` function is looked up in the unit's own top-level
   AST (a simple name or `Type.drop` method). When the body cannot be found
   in this unit (an imported function, an unusual binding expression) the
   parameter is not automatically may_dangle; the explicit pragma is always
   available. A body marked `unsafe fn` is treated as unsafe too. */

static bool sym_is(Sema *s, Sym sym, const char *word) {
    const char *p;

    if (!s || !s->in || !sym)
        return false;
    p = intern_str(s->in, sym, NULL);
    return p && strcmp(p, word) == 0;
}

bool dropck_is_drop_sat(Sema *s, const HirDef *satdef) {
    const Node *n;

    if (!s || !satdef || satdef->kind != DK_SATISFY)
        return false;
    if (satdef->as.sat.req && satdef->as.sat.req->kind == DK_REQ)
        return sym_is(s, satdef->as.sat.req->name, "Drop");
    n = satdef->ast;
    if (n && n->kind == NK_SATISFY && n->c && n->c->name)
        return sym_is(s, n->c->name, "Drop");
    return false;
}

typedef struct MentionCtx { Sym name; bool found; } MentionCtx;

static int mention_pre(const Node *n, int depth, void *ud) {
    MentionCtx *c = ud;

    (void)depth;
    if (!n || c->found)
        return 1;
    if ((n->kind == NK_IDENT || n->kind == NK_PATH) && n->name == c->name) {
        c->found = true;
        return 1;
    }
    return 0;
}

/* Whether `name` appears anywhere in `root` (an identifier or a path). */
static bool node_mentions(const Node *root, Sym name) {
    MentionCtx c;

    if (!root || !name)
        return false;
    c.name = name;
    c.found = false;
    ast_visit(root, mention_pre, NULL, &c);
    return c.found;
}

int dropck_may_dangle_param(Sema *s, const HirDef *satdef, Sym name) {
    const Node *n = satdef ? satdef->ast : NULL;
    uint32_t i;

    (void)s;
    if (!n || n->kind != NK_SATISFY || !n->a || n->a->kind != NK_GENERICS)
        return DROPCK_NOT_PARAM;
    for (i = 0; i < n->a->list.n; i++) {
        const Node *gp = n->a->list.v[i];

        if (!gp || gp->kind != NK_GPARAM || gp->name != name)
            continue;
        if (gp->aux != GP_TYPE)
            return DROPCK_NOT_TYPE;
        if (n->b && node_mentions(n->b, name))
            return DROPCK_IN_WHERE;
        return (int)i;
    }
    return DROPCK_NOT_PARAM;
}

/* The pragma's name and arguments: `pragma(NAME)` has Node.name, while
   `pragma(NAME(args))` is a call expression in the single list slot. */
static Sym p_name(const Node *p) {
    if (!p || p->kind != NK_PRAGMA)
        return 0;
    if (p->name)
        return p->name;
    if (p->list.n == 1 && p->list.v[0]->kind == NK_CALL && p->list.v[0]->a &&
        p->list.v[0]->a->kind == NK_IDENT)
        return p->list.v[0]->a->name;
    return 0;
}

static NodeList p_args(const Node *p) {
    NodeList none = { NULL, 0 };

    if (!p || p->kind != NK_PRAGMA || p->name)
        return none;
    if (p->list.n == 1 && p->list.v[0]->kind == NK_CALL)
        return p->list.v[0]->list;
    return none;
}

/* The name a dot base spells: `C` in `C(T).drop` (a call whose callee is C)
   or `C` in `C.drop`. */
static Sym dot_base_name(const Node *base) {
    if (!base)
        return 0;
    if (base->kind == NK_CALL)
        base = base->a;
    if (base && (base->kind == NK_IDENT || base->kind == NK_PATH))
        return base->name;
    return 0;
}

/* Find the AST of the function bound to Drop's `drop` operation in the same
   unit: `const drop = f;` names a top-level fn, `const drop = C(T).drop;` or
   `C.drop` names the method `drop` of type C. NULL when the binding is not
   one of these or the function is not in this unit. */
static const Node *find_drop_fn(Sema *s, const HirDef *satdef) {
    const Node *n = satdef ? satdef->ast : NULL;
    const Node *file;
    const Node *rhs = NULL;
    uint32_t i;

    if (!s || !n || n->kind != NK_SATISFY || !satdef->unit)
        return NULL;
    for (i = 0; i < n->list2.n; i++) {
        const Node *m = n->list2.v[i];

        if (m && m->kind == NK_CONST && sym_is(s, m->name, "drop")) {
            rhs = m->b;
            break;
        }
    }
    if (!rhs || !satdef->unit->ast)
        return NULL;
    file = satdef->unit->ast;
    if (file->kind != NK_FILE)
        return NULL;
    if (rhs->kind == NK_IDENT) {
        for (i = 0; i < file->list.n; i++) {
            const Node *it = file->list.v[i];

            if (it && it->kind == NK_FN && it->name == rhs->name &&
                !(it->a && it->a->kind == NK_TYPE_HEAD))
                return it;
        }
        return NULL;
    }
    if (rhs->kind == NK_DOT) {
        Sym base = dot_base_name(rhs->a);

        for (i = 0; i < file->list.n; i++) {
            const Node *it = file->list.v[i];

            if (!it || it->kind != NK_FN || it->name != rhs->name)
                continue;
            if (it->a && it->a->kind == NK_TYPE_HEAD &&
                (!base || it->a->name == base))
                return it;
        }
    }
    return NULL;
}

typedef struct UnsafeCtx { bool found; } UnsafeCtx;

static int unsafe_pre(const Node *n, int depth, void *ud) {
    UnsafeCtx *c = ud;

    (void)depth;
    if (!n || c->found)
        return 1;
    /* NK_ASM is legal only inside `unsafe`, but count it directly too so a
       body that contains one is never classified as safe. */
    if (n->kind == NK_UNSAFE || n->kind == NK_ASM) {
        c->found = true;
        return 1;
    }
    return 0;
}

/* Whether the bound drop body is visible and contains no `unsafe` block.
   An `unsafe fn` or a body-less declaration is treated as unsafe. */
static bool drop_body_safe(const Node *fn) {
    UnsafeCtx c;
    const Node *body = fn ? fn->c : NULL;   /* NK_FN: a=head b=result c=body */

    if (!body || body->kind != NK_BLOCK)
        return false;
    if (fn->flags & NF_UNSAFE)
        return false;
    c.found = false;
    ast_visit(body, unsafe_pre, NULL, &c);
    return !c.found;
}

uint32_t dropck_may_dangle_mask(Sema *s, const HirDef *satdef) {
    const Node *n;
    uint32_t mask = 0;
    uint32_t i;
    bool auto_ok;

    if (!s || !satdef || satdef->kind != DK_SATISFY)
        return 0;
    if (!dropck_is_drop_sat(s, satdef))
        return 0;
    n = satdef->ast;
    if (!n || n->kind != NK_SATISFY)
        return satdef->as.sat.may_dangle;   /* no AST: the recorded bits */
    auto_ok = drop_body_safe(find_drop_fn(s, satdef));
    if (n->a && n->a->kind == NK_GENERICS && auto_ok) {
        for (i = 0; i < n->a->list.n && i < 32; i++) {
            const Node *gp = n->a->list.v[i];

            if (!gp || gp->kind != NK_GPARAM || gp->aux != GP_TYPE)
                continue;
            if (n->b && node_mentions(n->b, gp->name))
                continue;
            mask |= 1u << i;
        }
    }
    /* Explicit pragma(may_dangle(P)) is effective only on `unsafe implement`;
       the validator rejects the other forms. */
    if (n->flags & NF_UNSAFE) {
        for (i = 0; i < n->pragmas.n; i++) {
            const Node *p = n->pragmas.v[i];
            NodeList args;
            uint32_t k;

            if (!sym_is(s, p_name(p), "may_dangle"))
                continue;
            args = p_args(p);
            for (k = 0; k < args.n; k++) {
                int idx;

                if (!args.v[k] || args.v[k]->kind != NK_IDENT)
                    continue;
                idx = dropck_may_dangle_param(s, satdef, args.v[k]->name);
                if (idx >= 0 && idx < 32)
                    mask |= 1u << (uint32_t)idx;
            }
        }
    }
    return mask;
}
