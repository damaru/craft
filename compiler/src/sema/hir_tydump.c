#include "sema/unit_int.h"

#include <stdio.h>
#include <string.h>

#include "base/strbuf.h"
#include "sema/hir_core.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "syntax/ast.h"

/* the Typed HIR dump of Requirement 38. One node per line group,
   S-expression style, two spaces of indentation per nesting of statements and
   arms, every expression suffixed `: TYPE` through ty_fmt. Extension kinds
   print through their registered printer and as `ext#N` otherwise. */

typedef struct Dump {
    Sema *s;
    TyCtx *ctx;
    Sb *sb;
} Dump;

/* ---- extension printer table ---- */

typedef struct ExtPrinter {
    uint32_t kind;
    HirDumpFn fn;
} ExtPrinter;

static ExtPrinter *exts;
static size_t nexts, capexts;

void hir_dump_register_ext(uint32_t kind, HirDumpFn f) {
    for (size_t i = 0; i < nexts; i++)
        if (exts[i].kind == kind) {
            exts[i].fn = f;
            return;
        }
    if (nexts == capexts) {
        size_t cap = capexts ? capexts * 2 : 8;
        ExtPrinter *v = xrealloc(exts, cap * sizeof *v);

        exts = v;
        capexts = cap;
    }
    exts[nexts].kind = kind;
    exts[nexts].fn = f;
    nexts++;
}

static HirDumpFn ext_find(uint32_t kind) {
    for (size_t i = 0; i < nexts; i++)
        if (exts[i].kind == kind)
            return exts[i].fn;
    return NULL;
}

/* ---- small output helpers ---- */

static void put_ind(Dump *d, int n) {
    for (int i = 0; i < n; i++)
        sb_puts(d->sb, "  ");
}

static const char *sym_str(Dump *d, Sym s) {
    return s ? intern_str(d->s->in, s, NULL) : "?";
}

static void put_ty(Dump *d, const Type *t) {
    char buf[512];

    if (!t) {
        sb_putc(d->sb, '?');
        return;
    }
    if (!d->ctx) {
        sb_putc(d->sb, '?');
        return;
    }
    ty_str_buf(d->ctx, t, buf, sizeof buf);
    sb_puts(d->sb, buf);
}

static void put_etype(Dump *d, const HirExpr *e) {
    sb_puts(d->sb, " : ");
    put_ty(d, e ? e->ty : NULL);
    /* borrowck owns the unsafe protocol, but the marker has to be observable at
       typeck or the unchecked builtins look identical to the checked ones. */
    if (e && (e->flags2 & F2_NEEDS_UNSAFE))
        sb_puts(d->sb, " +unsafe");
}

static const char *def_name(Dump *d, const HirDef *def) {
    if (!def || !def->name)
        return "?";
    return sym_str(d, def->name);
}

static void put_local_name(Dump *d, const HirDef *def) {
    if (def && (def->flags & DF_GENERATED))
        sb_putc(d->sb, '$');
    sb_puts(d->sb, def_name(d, def));
    /* Q152: a name an expansion introduced is private to it; showing the
       stamp is what makes two same-spelled binders distinguishable here. */
    if (def && def->hyg)
        sb_printf(d->sb, "#h%u", def->hyg);
}

static const char *unop_sym(unsigned op) {
    switch (op) {
    case UN_NEG: return "-";
    case UN_NOT: return "!";
    case UN_BITNOT: return "~";
    case UN_ADDR: return "&";
    case UN_MUTADDR: return "^";
    case UN_DEREF: return "*";
    default: return "?";
    }
}

static const char *binop_sym(unsigned op) {
    switch (op) {
    case BIN_ADD: return "+";
    case BIN_SUB: return "-";
    case BIN_MUL: return "*";
    case BIN_DIV: return "/";
    case BIN_REM: return "%";
    case BIN_SHL: return "<<";
    case BIN_SHR: return ">>";
    case BIN_BITAND: return "&";
    case BIN_BITXOR: return "^";
    case BIN_BITOR: return "|";
    case BIN_LT: return "<";
    case BIN_LE: return "<=";
    case BIN_GT: return ">";
    case BIN_GE: return ">=";
    case BIN_EQ: return "==";
    case BIN_NE: return "!=";
    case BIN_LAND: return "&&";
    case BIN_LOR: return "||";
    default: return "?";
    }
}

static const char *assign_sym(unsigned op) {
    switch (op) {
    case AS_SET: return "=";
    case AS_ADD: return "+=";
    case AS_SUB: return "-=";
    case AS_MUL: return "*=";
    case AS_DIV: return "/=";
    case AS_REM: return "%=";
    case AS_AND: return "&=";
    case AS_OR: return "|=";
    case AS_XOR: return "^=";
    case AS_SHL: return "<<=";
    case AS_SHR: return ">>=";
    default: return "?";
    }
}

static const char *co_sym(CoKind k) {
    switch (k) {
    case CO_NONE: return "none";
    case CO_ADD_CONST: return "add-const";
    case CO_FN_LIT: return "fn-lit";
    case CO_REBORROW: return "reborrow";
    case CO_NULL: return "null";
    case CO_STR_FROM_C: return "str-from-c";
    case CO_DYN: return "dyn";
    }
    return "?";
}

static const char *origin_sym(BorrowOrigin o) {
    switch (o) {
    case BO_USER: return "user";
    case BO_RECV: return "recv";
    case BO_INDEX: return "index";
    case BO_ARG_REBORROW: return "arg-reborrow";
    case BO_DEREF_CALL: return "deref-call";
    }
    return "?";
}

static const char *ibase_sym(IndexBase b) {
    switch (b) {
    case IB_ARRAY: return "array";
    case IB_SLICE: return "slice";
    case IB_STR: return "str";
    case IB_PTR: return "ptr";
    }
    return "?";
}

static const char *tscope_sym(TempScope s) {
    switch (s) {
    case TMP_STMT: return "stmt";
    case TMP_COND: return "cond";
    case TMP_MATCH: return "match";
    case TMP_FOR: return "for";
    }
    return "?";
}

static void dump_expr(Dump *d, const HirExpr *e, int ind);
static void dump_block(Dump *d, const HirBlock *b, int ind);

static void put_string_bytes(Dump *d, const uint8_t *p, size_t n) {
    sb_putc(d->sb, '"');
    for (size_t i = 0; i < n; i++) {
        uint8_t c = p[i];

        if (c == '"' || c == '\\') {
            sb_putc(d->sb, '\\');
            sb_putc(d->sb, (char)c);
        } else if (c >= 32 && c < 127) {
            sb_putc(d->sb, (char)c);
        } else {
            sb_printf(d->sb, "\\x%02x", (unsigned)c);
        }
    }
    sb_putc(d->sb, '"');
}

static void dump_lit(Dump *d, const HirExpr *e) {
    switch (e->kind) {
    case HX_INT:
        sb_printf(d->sb, "(lit %llu", (unsigned long long)e->lit.u.i.mag);
        break;
    case HX_FLOAT:
        sb_printf(d->sb, "(lit %s", e->lit.u.f.text ? e->lit.u.f.text : "0");
        break;
    case HX_STR:
        sb_puts(d->sb, "(lit ");
        put_string_bytes(d, e->lit.u.s.p, e->lit.u.s.n);
        break;
    case HX_CHAR:
        sb_printf(d->sb, "(lit '\\u{%x}'", (unsigned)e->lit.u.ch);
        break;
    case HX_BOOL:
        sb_printf(d->sb, "(lit %s", e->lit.u.b ? "true" : "false");
        break;
    case HX_DURATION:
        sb_printf(d->sb, "(lit %llums", (unsigned long long)e->lit.u.dur_ms);
        break;
    case HX_NULL:
        sb_puts(d->sb, "(null");
        break;
    default:
        sb_puts(d->sb, "(lit");
        break;
    }
    sb_putc(d->sb, ')');
    put_etype(d, e);
}

static void dump_pat(Dump *d, const HirPat *p, int ind) {
    if (!p) {
        sb_puts(d->sb, "_");
        return;
    }
    switch (p->kind) {
    case HP_WILD:
        sb_puts(d->sb, "_");
        break;
    case HP_BIND:
        sb_puts(d->sb, "(bind ");
        put_local_name(d, p->def);
        sb_puts(d->sb, " : ");
        put_ty(d, p->ty);
        sb_putc(d->sb, ')');
        break;
    case HP_LIT:
        dump_expr(d, p->lit, ind);
        break;
    case HP_VARIANT:
        sb_puts(d->sb, "(variant ");
        sb_puts(d->sb, def_name(d, p->def));
        for (uint32_t i = 0; i < p->n; i++) {
            sb_putc(d->sb, ' ');
            dump_pat(d, p->kids[i], ind);
        }
        sb_putc(d->sb, ')');
        break;
    case HP_CONST:
        sb_puts(d->sb, "(const ");
        sb_puts(d->sb, def_name(d, p->def));
        sb_putc(d->sb, ')');
        break;
    case HP_TUPLE:
        sb_puts(d->sb, "(tuple");
        for (uint32_t i = 0; i < p->n; i++) {
            sb_putc(d->sb, ' ');
            dump_pat(d, p->kids[i], ind);
        }
        sb_putc(d->sb, ')');
        break;
    case HP_STRUCT:
        sb_puts(d->sb, "(struct ");
        sb_puts(d->sb, def_name(d, p->def));
        for (uint32_t i = 0; i < p->n; i++) {
            sb_puts(d->sb, " ");
            if (p->fnames)
                sb_puts(d->sb, sym_str(d, p->fnames[i]));
            sb_putc(d->sb, '=');
            dump_pat(d, p->kids[i], ind);
        }
        sb_putc(d->sb, ')');
        break;
    case HP_OR:
        sb_puts(d->sb, "(or");
        for (uint32_t i = 0; i < p->n; i++) {
            sb_putc(d->sb, ' ');
            dump_pat(d, p->kids[i], ind);
        }
        sb_putc(d->sb, ')');
        break;
    case HP_RANGE:
        sb_puts(d->sb, "(range ");
        dump_expr(d, p->lit, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, p->lit2, ind);
        sb_putc(d->sb, ')');
        break;
    case HP_REF:
        sb_puts(d->sb, "(ref ");
        dump_pat(d, p->n ? p->kids[0] : NULL, ind);
        sb_putc(d->sb, ')');
        break;
    default:
        sb_printf(d->sb, "(pat#%u)", (unsigned)p->kind);
        break;
    }
}

static void dump_args(Dump *d, const HirExprs *args, int ind) {
    for (uint32_t i = 0; i < args->n; i++) {
        sb_putc(d->sb, ' ');
        dump_expr(d, args->v[i], ind);
    }
}

static void dump_match(Dump *d, const HirExpr *e, int ind) {
    sb_puts(d->sb, "(match ");
    dump_expr(d, e->a, ind);
    for (uint32_t i = 0; i < e->narms; i++) {
        const HirArm *a = &e->arms[i];

        sb_putc(d->sb, '\n');
        put_ind(d, ind + 1);
        sb_puts(d->sb, "arm ");
        dump_pat(d, a->pat, ind + 1);
        if (a->guard) {
            sb_puts(d->sb, " if ");
            dump_expr(d, a->guard, ind + 1);
        }
        sb_puts(d->sb, " => ");
        dump_expr(d, a->body, ind + 1);
    }
    sb_putc(d->sb, '\n');
    put_ind(d, ind);
    sb_putc(d->sb, ')');
}

static void dump_core(Dump *d, const HirExpr *e, int ind) {
    const HirCore *c = hir_core(e);

    switch (e->kind) {
    case HK_COERCE:
        sb_puts(d->sb, "(coerce ");
        sb_puts(d->sb, co_sym(c ? c->u.coerce.co_kind : CO_NONE));
        sb_putc(d->sb, ' ');
        dump_expr(d, c ? c->u.coerce.operand : e->a, ind);
        sb_putc(d->sb, ')');
        break;
    case HK_REQCALL:
        sb_puts(d->sb, "(reqcall ");
        if (c && c->u.reqcall.req)
            sb_puts(d->sb, def_name(d, (const HirDef *)c->u.reqcall.req));
        else
            sb_putc(d->sb, '?');
        sb_putc(d->sb, '.');
        sb_puts(d->sb, sym_str(d, c ? c->u.reqcall.op : 0));
        if (c && c->u.reqcall.flags) {
            uint32_t f = c->u.reqcall.flags;

            sb_putc(d->sb, ' ');
            if (f & RQ_SWAP) sb_puts(d->sb, "swap ");
            if (f & RQ_NEGATE) sb_puts(d->sb, "negate ");
            if (f & RQ_ORDER_AB) sb_puts(d->sb, "order-ab ");
            if (f & RQ_USER_WRITTEN) sb_puts(d->sb, "user-written ");
            if (f & RQ_DYN) sb_puts(d->sb, "dyn ");
            /* the loop left a trailing space; drop it */
            d->sb->n--;
            d->sb->p[d->sb->n] = '\0';
        }
        if (c)
            dump_args(d, &c->u.reqcall.args, ind);
        sb_putc(d->sb, ')');
        break;
    case HK_BORROW_CORE:
        sb_printf(d->sb, "(borrow %s %s ",
                  c && c->u.borrow.excl ? "excl" : "shared",
                  c ? origin_sym(c->u.borrow.origin) : "?");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ')');
        break;
    case HK_DEREF_BI:
        sb_puts(d->sb, "(deref ");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ')');
        break;
    case HK_INDEX_BI:
        sb_printf(d->sb, "(index %s ", c ? ibase_sym(c->u.index.base) : "?");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, c ? c->u.index.key : e->b, ind);
        sb_putc(d->sb, ')');
        break;
    case HK_VIEW:
        sb_puts(d->sb, "(view ");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, c ? c->u.view.lo : e->b, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, c ? c->u.view.hi : e->c, ind);
        sb_putc(d->sb, ')');
        break;
    case HK_TEMP:
        sb_printf(d->sb, "(temp %s ", c ? tscope_sym(c->u.temp.scope) : "?");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ')');
        break;
    case HK_FIELD_TUPLE:
        sb_printf(d->sb, "(tfield %u ", c ? c->u.field.field : e->op);
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ')');
        break;
    case HK_VARIANT:
        sb_puts(d->sb, "(variant ");
        if (c && c->u.variant.decl)
            sb_puts(d->sb, def_name(d, (const HirDef *)c->u.variant.decl));
        else
            sb_puts(d->sb, sym_str(d, e->name));
        if (c)
            sb_printf(d->sb, "#%u", c->u.variant.variant);
        dump_args(d, &e->list, ind);
        sb_putc(d->sb, ')');
        break;
    case HK_CLOSURE_CORE:
        sb_puts(d->sb, "(closure");
        if (e->block) {
            dump_block(d, e->block, ind + 1);
            sb_putc(d->sb, '\n');
            put_ind(d, ind);
        }
        sb_putc(d->sb, ')');
        break;
    default:
        sb_printf(d->sb, "(core#%u)", (unsigned)e->kind);
        break;
    }
    put_etype(d, e);
}

static void dump_expr(Dump *d, const HirExpr *e, int ind) {
    if (!e) {
        sb_puts(d->sb, "_");
        return;
    }
    switch (e->kind) {
    case HX_INT: case HX_FLOAT: case HX_STR: case HX_CHAR:
    case HX_BOOL: case HX_NULL: case HX_DURATION:
        dump_lit(d, e);
        return;
    case HX_LOCAL:
        sb_puts(d->sb, "(local ");
        put_local_name(d, e->def);
        switch (hir_use_mode(e)) {
        case UM_COPY: sb_puts(d->sb, " copy"); break;
        case UM_MOVE: sb_puts(d->sb, " move"); break;
        default: break;
        }
        sb_putc(d->sb, ')');
        break;
    case HX_DEF:
        sb_puts(d->sb, "(def ");
        sb_puts(d->sb, def_name(d, e->def));
        sb_putc(d->sb, ')');
        break;
    case HX_QUAL:
        sb_puts(d->sb, "(qual ");
        sb_puts(d->sb, def_name(d, e->def));
        sb_putc(d->sb, ')');
        break;
    case HX_MEMBER:
        sb_puts(d->sb, "(member ");
        dump_expr(d, e->a, ind);
        if (e->name) {
            sb_putc(d->sb, ' ');
            sb_puts(d->sb, sym_str(d, e->name));
        } else {
            sb_printf(d->sb, " .%u", (unsigned)e->op);
        }
        sb_putc(d->sb, ')');
        break;
    case HX_TYPE:
        sb_puts(d->sb, "(type ");
        put_ty(d, e->ty);
        sb_putc(d->sb, ')');
        break;
    case HX_UNARY:
        sb_puts(d->sb, "(unop ");
        sb_puts(d->sb, unop_sym(e->op));
        sb_putc(d->sb, ' ');
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_BINARY:
        sb_puts(d->sb, "(binop ");
        sb_puts(d->sb, binop_sym(e->op));
        sb_putc(d->sb, ' ');
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, e->b, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_CAST:
        sb_puts(d->sb, "(cast ");
        dump_expr(d, e->a, ind);
        sb_puts(d->sb, " as ");
        put_ty(d, e->ty);
        sb_putc(d->sb, ')');
        break;
    case HX_INDEX:
        sb_puts(d->sb, "(index ");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, e->b, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_SLICEOP:
        sb_puts(d->sb, "(slice ");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, e->b, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, e->c, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_CALL:
        sb_puts(d->sb, "(call ");
        dump_expr(d, e->a, ind);
        dump_args(d, &e->list, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_CLOSURE:
        sb_puts(d->sb, "(closure (");
        for (uint32_t i = 0; i < e->params.n; i++) {
            if (i)
                sb_puts(d->sb, ", ");
            put_local_name(d, e->params.v[i]);
        }
        sb_puts(d->sb, ")");
        if (e->block) {
            dump_block(d, e->block, ind + 1);
            sb_putc(d->sb, '\n');
            put_ind(d, ind);
        }
        sb_putc(d->sb, ')');
        break;
    case HX_ARRAY:
        sb_puts(d->sb, "(array");
        dump_args(d, &e->list, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_TUPLE:
        sb_puts(d->sb, "(tuple");
        dump_args(d, &e->list, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_STRUCTLIT:
        sb_puts(d->sb, "(structlit ");
        put_ty(d, e->ty);
        for (uint32_t i = 0; i < e->list.n; i++) {
            sb_putc(d->sb, ' ');
            if (e->fnames)
                sb_puts(d->sb, sym_str(d, e->fnames[i]));
            sb_putc(d->sb, '=');
            dump_expr(d, e->list.v[i], ind);
        }
        sb_putc(d->sb, ')');
        break;
    case HX_BORROW:
        sb_puts(d->sb, "(borrow ");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_DEREF:
        sb_puts(d->sb, "(deref ");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_OR:
        sb_puts(d->sb, "(or ");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, e->b, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_ORELSE:
        sb_puts(d->sb, "(orelse ");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, e->b, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_TRY:
        sb_puts(d->sb, "(try ");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_IF:
        sb_puts(d->sb, "(if ");
        dump_expr(d, e->a, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, e->b, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, e->c, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_MATCH:
        dump_match(d, e, ind);
        break;
    case HX_BLOCK:
        sb_puts(d->sb, "(block");
        dump_block(d, e->block, ind + 1);
        sb_putc(d->sb, '\n');
        put_ind(d, ind);
        sb_putc(d->sb, ')');
        break;
    case HX_SIZEOF:
        sb_puts(d->sb, "(sizeof ");
        put_ty(d, e->ty);
        sb_putc(d->sb, ')');
        break;
    case HX_ALIGNOF:
        sb_puts(d->sb, "(alignof ");
        put_ty(d, e->ty);
        sb_putc(d->sb, ')');
        break;
    case HX_QUOTE:
        sb_puts(d->sb, "(quote)");
        break;
    case HX_CTVAL:
        sb_puts(d->sb, "(ctval)");
        break;
    case HX_CTBYTES:
        sb_puts(d->sb, "(ctbytes)");
        break;
    case HX_OTHER:
        sb_printf(d->sb, "(other %s)", nk_name((NodeKind)e->other));
        break;
    case HX_ERR:
        sb_puts(d->sb, "(error)");
        break;
    default:
        if (e->kind >= HK_EXT_BASE) {
            HirDumpFn fn = ext_find(e->kind);

            if (fn)
                fn((struct Sb *)(void *)d->sb, e);
            else
                sb_printf(d->sb, "(ext#%u)", (unsigned)e->kind);
        } else if (e->kind >= HK_COERCE && e->kind <= HK_CLOSURE_CORE) {
            dump_core(d, e, ind);
            return;
        } else {
            sb_printf(d->sb, "(expr#%u)", (unsigned)e->kind);
        }
        break;
    }
    put_etype(d, e);
}

/* ---- statements ---- */

static void dump_stmt(Dump *d, const HirStmt *st, int ind) {
    if (!st) {
        sb_puts(d->sb, "_");
        return;
    }
    switch (st->kind) {
    case HS_EXPR:
        dump_expr(d, st->e, ind);
        break;
    case HS_LET:
        sb_puts(d->sb, (st->def && (st->def->flags & DF_MUTABLE)) ? "var " : "let ");
        if (st->pat)
            dump_pat(d, st->pat, ind);
        else
            sb_puts(d->sb, "_");
        sb_puts(d->sb, " : ");
        /* A destructuring declaration has no single def: the type is the
           pattern's, which dump_pat already prints per binder. */
        put_ty(d, st->def ? st->def->ty : (st->pat ? st->pat->ty : NULL));
        if (st->init) {
            sb_puts(d->sb, " = ");
            dump_expr(d, st->init, ind);
        }
        break;
    case HS_ASSIGN:
        sb_puts(d->sb, "(assign ");
        sb_puts(d->sb, assign_sym(st->op));
        sb_putc(d->sb, ' ');
        dump_expr(d, st->e, ind);
        sb_putc(d->sb, ' ');
        dump_expr(d, st->init, ind);
        sb_putc(d->sb, ')');
        break;
    case HS_RETURN:
        sb_puts(d->sb, "return");
        if (st->e) {
            sb_putc(d->sb, ' ');
            dump_expr(d, st->e, ind);
        }
        break;
    case HS_IF:
        sb_puts(d->sb, "if ");
        dump_expr(d, st->e, ind);
        dump_block(d, st->then, ind + 1);
        if (st->els) {
            sb_putc(d->sb, '\n');
            put_ind(d, ind);
            sb_puts(d->sb, "else");
            dump_block(d, st->els, ind + 1);
        }
        break;
    case HS_WHILE:
        sb_puts(d->sb, "while ");
        dump_expr(d, st->e, ind);
        dump_block(d, st->then, ind + 1);
        break;
    case HS_FOR:
        sb_puts(d->sb, "(for ");
        dump_expr(d, st->e, ind);
        dump_block(d, st->then, ind + 1);
        sb_putc(d->sb, ')');
        break;
    case HS_MATCH:
        dump_expr(d, st->e, ind);
        break;
    case HS_BREAK:
        sb_puts(d->sb, "break");
        if (st->def) {
            sb_putc(d->sb, ' ');
            sb_puts(d->sb, def_name(d, st->def));
        }
        break;
    case HS_CONTINUE:
        sb_puts(d->sb, "continue");
        break;
    case HS_DEFER:
        sb_puts(d->sb, "defer");
        dump_block(d, st->then, ind + 1);
        break;
    case HS_UNSAFE:
        sb_puts(d->sb, "unsafe");
        dump_block(d, st->then, ind + 1);
        break;
    case HS_ASM:
    case HS_GOTO:
        sb_puts(d->sb, "goto");
        break;
    case HS_LABEL:
        sb_puts(d->sb, "label ");
        sb_puts(d->sb, def_name(d, st->def));
        /* The labelled statement lives in `then`; it is part of the tree and
           must appear in the dump, or a labelled loop is invisible. */
        dump_block(d, st->then, ind + 1);
        break;
    case HS_BLOCK:
        sb_puts(d->sb, "(block");
        dump_block(d, st->then, ind + 1);
        sb_putc(d->sb, ')');
        break;
    case HS_ITEM:
        sb_puts(d->sb, "(item ");
        sb_puts(d->sb, def_name(d, st->def));
        sb_putc(d->sb, ')');
        break;
    case HS_WHEN_CT:
        sb_puts(d->sb, "(when)");
        break;
    default:
        sb_printf(d->sb, "(stmt#%u)", (unsigned)st->kind);
        break;
    }
}

static void dump_block(Dump *d, const HirBlock *b, int ind) {
    if (!b)
        return;
    for (uint32_t i = 0; i < b->stmts.n; i++) {
        sb_putc(d->sb, '\n');
        put_ind(d, ind);
        dump_stmt(d, b->stmts.v[i], ind);
    }
    if (b->tail) {
        sb_putc(d->sb, '\n');
        put_ind(d, ind);
        dump_expr(d, b->tail, ind);
    }
}

/* ---- items ---- */

static void dump_unit_item(Dump *d, const HirDef *it);

static void dump_fn(Dump *d, const HirDef *fn) {
    sb_printf(d->sb, "%s %s(", fn->kind == DK_CTFN ? "comptime fn" : "fn", def_name(d, fn));
    for (uint32_t i = 0; i < fn->as.fn.params.n; i++) {
        const HirDef *p = fn->as.fn.params.v[i];

        if (i)
            sb_puts(d->sb, ", ");
        sb_puts(d->sb, def_name(d, p));
        sb_puts(d->sb, ": ");
        put_ty(d, p->ty);
    }
    sb_puts(d->sb, ")");
    if (fn->ty && fn->ty->kind == TY_FN) {
        sb_puts(d->sb, " -> ");
        put_ty(d, fn->ty->elem);
    } else {
        sb_puts(d->sb, " -> ?");
    }
    dump_block(d, fn->as.fn.body, 1);
    sb_putc(d->sb, '\n');
}

static void dump_agg(Dump *d, const HirDef *it, const char *kw) {
    sb_printf(d->sb, "%s %s\n", kw, def_name(d, it));
    for (uint32_t i = 0; i < it->as.agg.fields.n; i++) {
        const HirDef *f = it->as.agg.fields.v[i];

        sb_puts(d->sb, "  ");
        sb_puts(d->sb, def_name(d, f));
        sb_puts(d->sb, " : ");
        put_ty(d, f->ty);
        sb_putc(d->sb, '\n');
    }
}

static void dump_enum(Dump *d, const HirDef *it) {
    sb_printf(d->sb, "enum %s\n", def_name(d, it));
    for (uint32_t i = 0; i < it->as.en.variants.n; i++) {
        const HirDef *v = it->as.en.variants.v[i];

        sb_puts(d->sb, "  variant ");
        sb_puts(d->sb, def_name(d, v));
        if (v->as.variant.payload.n) {
            sb_puts(d->sb, "(");
            for (uint32_t k = 0; k < v->as.variant.payload.n; k++) {
                if (k)
                    sb_puts(d->sb, ", ");
                put_ty(d, v->as.variant.payload.v[k]
                             ? v->as.variant.payload.v[k]->ty : NULL);
            }
            sb_putc(d->sb, ')');
        }
        sb_putc(d->sb, '\n');
    }
}

static void dump_unit_item(Dump *d, const HirDef *it) {
    if (!it)
        return;
    switch (it->kind) {
    case DK_FN:
    case DK_CTFN:
    case DK_METHOD:
    case DK_FOREIGN_FN:
        dump_fn(d, it);
        break;
    case DK_STRUCT:
        dump_agg(d, it, "struct");
        break;
    case DK_UNION:
        dump_agg(d, it, "union");
        break;
    case DK_ENUM:
        dump_enum(d, it);
        break;
    case DK_ALIAS:
        sb_printf(d->sb, "alias %s = ", def_name(d, it));
        put_ty(d, it->ty);
        sb_putc(d->sb, '\n');
        break;
    case DK_CONST:
    case DK_VAR:
        sb_printf(d->sb, "%s %s : ", it->kind == DK_CONST ? "const" : "var",
                  def_name(d, it));
        put_ty(d, it->ty);
        if (it->as.cnst.init) {
            sb_puts(d->sb, " = ");
            dump_expr(d, it->as.cnst.init, 0);
        }
        sb_putc(d->sb, '\n');
        break;
    case DK_LAW:
        sb_printf(d->sb, "law %s %s\n", def_name(d, it),
                  it->as.law.mode ? intern_str(d->s->in, it->as.law.mode, NULL) : "open");
        break;
    case DK_TEST:
        sb_printf(d->sb, "test %s\n", def_name(d, it));
        break;
    default:
        break;
    }
}

void hir_dump_typed(Sema *s, const HirUnit *u, FILE *out) {
    Tc *tc;
    Sb sb;
    Dump d;

    if (!s || !u || !out)
        return;
    tc = tc_for_sema(s);
    sb_init(&sb);
    d.s = s;
    d.ctx = tc ? tc->tctx : NULL;
    d.sb = &sb;
    for (uint32_t i = 0; i < u->items.n; i++)
        dump_unit_item(&d, u->items.v[i]);
    fputs(sb_str(&sb), out);
    sb_free(&sb);
}
