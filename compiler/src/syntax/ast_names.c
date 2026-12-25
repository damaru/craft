#include "ast.h"

#include <stddef.h>
#include <string.h>

typedef struct {
    const char *name;
    const char *slot[7];
} KindRow;

static const KindRow kinds[] = {
#define X(k, dn, a, b, c, d, e, l, l2, aux) { dn, { a, b, c, d, e, l, l2 } },
    AST_KINDS(X)
#undef X
};

const char *nk_name(NodeKind k) {
    if (k == NK_NONE || k >= NK_COUNT)
        return "";
    return kinds[k - 1].name;
}

const char *nk_slot(NodeKind k, int slot) {
    if (k == NK_NONE || k >= NK_COUNT || slot < 0 || slot > 6)
        return "";
    return kinds[k - 1].slot[slot];
}

static const char *const import_names[] = { "", "include", "cinclude" };
static const char *const gparam_names[] = { "", "type", "lifetime", "const" };
static const char *const contract_names[] = { "", "requires", "ensures", "by" };
static const char *const discharge_names[] = { "", "proof", "test", "assume", "check", "runtime", "axiom" };
static const char *const domain_names[] = { "", "all", "range", "sample" };
static const char *const unop_names[] = { "", "neg", "not", "bitnot", "addr", "mutaddr", "deref" };
static const char *const binop_names[] = {
    "", "add", "sub", "mul", "div", "rem", "shl", "shr", "bitand", "bitxor", "bitor",
    "lt", "le", "gt", "ge", "eq", "ne", "land", "lor"
};
static const char *const assign_names[] = {
    "", "set", "add", "sub", "mul", "div", "rem", "and", "or", "xor", "shl", "shr"
};
static const char *const capture_names[] = { "", "move", "ref", "mut" };
static const char *const selop_names[] = { "", "op", "recv", "timeout", "cancelled", "default" };
static const char *const quant_names[] = { "", "exists", "forall" };
static const char *const let_names[] = { "", "const", "var" };
static const char *const asmop_names[] = { "", "in", "out", "inout", "lateout", "const", "clobber", "options" };
/* Indexed by ParseCat, which counts PC_FILE first: 0 = file, 6 = expr,...
   (the leading empty entry this table had shifted every NK_WHEN category
   name by one, so an expression-position `when` dumped as `+block`). */
static const char *const cat_names[] = {
    "file", "item", "items", "stmt", "stmts", "block", "expr", "type", "pattern", "ident",
    "params", "args", "type-args", "constraints", "field-inits", "array-elems", "tuple-elems", "arms"
};

static const char *pick(const char *const *tab, size_t n, unsigned aux) {
    if (aux == 0 || aux >= n)
        return NULL;
    return tab[aux];
}

const char *aux_name(NodeKind k, unsigned aux) {
    if (aux == 0)
        return NULL;
    switch (k) {
    case NK_IMPORT: return pick(import_names, sizeof import_names / sizeof import_names[0], aux);
    case NK_ASM_OP: return pick(asmop_names, sizeof asmop_names / sizeof asmop_names[0], aux);
    case NK_GPARAM: return pick(gparam_names, sizeof gparam_names / sizeof gparam_names[0], aux);
    case NK_CONTRACT:
    case NK_SAT_CONTRACT: return pick(contract_names, sizeof contract_names / sizeof contract_names[0], aux);
    case NK_DISCHARGE: return pick(discharge_names, sizeof discharge_names / sizeof discharge_names[0], aux);
    case NK_DOMAIN: return pick(domain_names, sizeof domain_names / sizeof domain_names[0], aux);
    case NK_UNARY: return pick(unop_names, sizeof unop_names / sizeof unop_names[0], aux);
    case NK_BINARY: return pick(binop_names, sizeof binop_names / sizeof binop_names[0], aux);
    case NK_ASSIGN: return pick(assign_names, sizeof assign_names / sizeof assign_names[0], aux);
    case NK_CAPTURE: return pick(capture_names, sizeof capture_names / sizeof capture_names[0], aux);
    case NK_SELECT_ARM: return pick(selop_names, sizeof selop_names / sizeof selop_names[0], aux);
    case NK_QUANT: return pick(quant_names, sizeof quant_names / sizeof quant_names[0], aux);
    case NK_LET: return pick(let_names, sizeof let_names / sizeof let_names[0], aux);
    /* PC_FILE is 0, so this family is indexed directly (no `0 = none`). */
    case NK_WHEN:
        return aux < sizeof cat_names / sizeof cat_names[0] ? cat_names[aux] : NULL;
    default: return NULL;
    }
}
