#include "meta_parse.h"

#include <string.h>

#include "ct_int.h"
#include "meta_types.h"
#include "sema/sema.h"
#include "syntax/parser.h"

/* The Cat declaration order of std/meta.craft.  The five categories `parse`
 * accepts are exactly the proposal's closed set (Expr, Type, Stmt, Item,
 * Pattern); the other five variants (Stmts, Items, Block, Ident, None) are
 * refused with E605 rather than parsed, so the category table stays the small
 * one the spec states. */
static const struct {
    const char *name;
    int pc;
    bool supported;
} parse_rows[] = {
    { "Expr",    PC_EXPR,    true  },
    { "Type",    PC_TYPE,    true  },
    { "Stmt",    PC_STMT,    true  },
    { "Stmts",   PC_STMTS,   false },
    { "Item",    PC_ITEM,    true  },
    { "Items",   PC_ITEMS,   false },
    { "Block",   PC_BLOCK,   false },
    { "Pattern", PC_PATTERN, true  },
    { "Ident",   PC_IDENT,   false },
    { "None",    0,          false },
};

static int bi_parse(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *text = call->nargs > 0 ? call->args[0] : NULL;
    const CtVal *catv = call->nargs > 1 ? call->args[1] : NULL;
    uint32_t v;
    int pcat;

    if (!text || text->k != CV_STR) {
        ct_trap(cx, 308, call->pos, "meta.parse() needs a str argument");
        return 1;
    }
    if (!catv || catv->k != CV_ENUM || !catv->as.agg.def) {
        ct_trap(cx, 308, call->pos, "meta.parse() needs a Cat argument");
        return 1;
    }
    {
        HirDef *cat_def = ct_meta_decl(cx->sema, "Cat");

        if (cat_def && catv->as.agg.def != cat_def) {
            ct_trap(cx, 308, call->pos, "meta.parse() needs a Cat argument");
            return 1;
        }
    }
    v = catv->as.agg.variant;
    if (v >= (uint32_t)(sizeof parse_rows / sizeof parse_rows[0])) {
        ct_trap(cx, 308, call->pos, "meta.parse() needs a Cat argument");
        return 1;
    }
    if (!parse_rows[v].supported) {
        ct_trap(cx, 605, call->pos,
                "meta.parse: category Cat.%s is not a parse category "
                "(Expr, Type, Stmt, Item or Pattern)", parse_rows[v].name);
        return 1;
    }
    pcat = parse_rows[v].pc;
    return ct_parse_text(cx, text->as.s.p, text->as.s.n, pcat, call->pos, out);
}

void ct_register_meta_parse(void) {
    (void)ct_register_intrinsic("std/meta", "parse", bi_parse);
}
