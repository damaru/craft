#include "meta_cat.h"

#include <string.h>

#include "ct_int.h"
#include "meta_types.h"
#include "sema/sema.h"
#include "syntax/parser.h"
#include "token_int.h"

/* The Cat declaration order of std/meta.craft.  PC is the ParseCat the variant
 * denotes (syntax/parser.h); 0 stands for "no category" and is Cat.None, the
 * only variant without one.  SPELL is what cat_name returns: a macro writes
 *   error(meta.concat("expected an expression, found ", meta.cat_name(...)))
 * so the words are prose, not the compiler's internal short names (expr,
 * decl, stmt list in ct_parse_cat_name) -- a diagnostic reads better for it.
 * Keep both tables in step with the enum: cat_rows[] is the enum's order. */
static const struct CatRow {
    const char *name;
    int pc;
    const char *spell;
} cat_rows[] = {
    { "Expr",    PC_EXPR,    "expression" },
    { "Type",    PC_TYPE,    "type" },
    { "Stmt",    PC_STMT,    "statement" },
    { "Stmts",   PC_STMTS,   "statement list" },
    { "Item",    PC_ITEM,    "item" },
    { "Items",   PC_ITEMS,   "item list" },
    { "Block",   PC_BLOCK,   "block" },
    { "Pattern", PC_PATTERN, "pattern" },
    { "Ident",   PC_IDENT,   "identifier" },
    { "None",    0,          "nothing" },
};

enum { CAT_NONE = (int)(sizeof cat_rows / sizeof cat_rows[0]) - 1 };

static const CtVal *arg_at(const CtCall *call, uint32_t i) {
    return call && i < call->nargs ? call->args[i] : NULL;
}

/* A Cat value: CV_ENUM over the meta Cat declaration. */
static bool is_cat(const CtVal *v) {
    return v && v->k == CV_ENUM && v->as.agg.def &&
           v->as.agg.variant < (uint32_t)(CAT_NONE + 1);
}

static int cat_index(const CtVal *v) {
    return (int)v->as.agg.variant;
}

static int index_of_pc(int pc) {
    for (size_t i = 0; i < sizeof cat_rows / sizeof cat_rows[0]; i++)
        if (cat_rows[i].pc == pc)
            return (int)i;
    return CAT_NONE;                      /* PC_FILE and the internal lists */
}

/* The token a `token` parameter received, or E308 when the value is not one. */
static int need_tok(CtCtx *cx, const CtCall *call, const CtVal **v, const char *who) {
    *v = arg_at(call, 0);
    if (!*v || (*v)->k != CV_TOKEN) {
        ct_trap(cx, 308, call->pos, "%s() needs a token argument", who);
        return 1;
    }
    return 0;
}

static int need_cat(CtCtx *cx, const CtCall *call, uint32_t i, const CtVal **v,
                    const char *who) {
    *v = arg_at(call, i);
    if (!is_cat(*v)) {
        ct_trap(cx, 308, call->pos, "%s() needs a Cat argument", who);
        return 1;
    }
    return 0;
}

static void put_cat(CtCtx *cx, CtVal *out, int idx) {
    out->k = CV_ENUM;
    out->as.agg.def = ct_meta_decl(cx->sema, "Cat");
    out->as.agg.variant = (uint32_t)idx;
    out->as.agg.n = 0;
    out->as.agg.v = NULL;
}

static int bi_category(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;

    if (need_tok(cx, call, &v, "category"))
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    put_cat(cx, out, index_of_pc(ct_tok_cat(v)));
    return 0;
}

/* The compiler's own compatibility rule (expand_call.c ct_cat_fits), not
 * equality: that is the whole point of the query. */
static int bi_fits(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *t, *c;

    if (need_tok(cx, call, &t, "fits") || need_cat(cx, call, 1, &c, "fits"))
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    *out = *ctv_bool(cx, ct_cat_fits(ct_tok_cat(t), cat_rows[cat_index(c)].pc));
    return 0;
}

static int bi_cat_name(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *c;
    const char *name;
    size_t n;

    if (need_cat(cx, call, 0, &c, "cat_name"))
        return 1;
    name = cat_rows[cat_index(c)].spell;
    n = strlen(name);
    if (ct_step(cx, call->pos))
        return 1;
    for (size_t i = 0; i < n / 64; i++)
        if (ct_step(cx, call->pos))
            return 1;
    {
        char *b = arena_alloc(cx->sema->arena, n + 1);

        memcpy(b, name, n + 1);
        out->k = CV_STR;
        out->as.s.p = b;
        out->as.s.n = n;
    }
    return 0;
}

void ct_register_meta_cat(void) {
    (void)ct_register_intrinsic("std/meta", "category", bi_category);
    (void)ct_register_intrinsic("std/meta", "fits", bi_fits);
    (void)ct_register_intrinsic("std/meta", "cat_name", bi_cat_name);
}
