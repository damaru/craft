/* SIR dump (`--dump-sir`); format in docs/sir.md, "Dump formats".
 *
 * The output is deterministic: only ids, decimal numbers, positions, type
 * text through TyView.print and interned names are written.  Everything is
 * assembled in an Sb and written once, so a dump does not interleave with
 * another stream and leaves no partial line on a write failure.
 *
 * The numeric trap-kind encoding is not carried by a shared header yet; the
 * table below is the mnemonic order of docs/sir.md (`unreachable`, `explicit`,
 * `bounds`, `divzero`, `shift`, `cast`, `requires`, `key`, ...).  The defer
 * record is only forward-declared in sir.h; its three fields are those of
 * sir.h's comment (site, block, exit edge kinds as a BX_* bitmask).
 */

#define _POSIX_C_SOURCE 200809L

#include "tyview.h"
#include "sir.h"
#include "intrin.h"
#include "intern.h"
#include "strbuf.h"
#include "ct/value.h"
#include "check/sig.h"
#include "syntax/ast.h"

#include <stdlib.h>
#include <string.h>

struct SirDeferInfo {
    Pos site;
    SirBlock block;
    uint8_t edges;      /* bit 1 << BldExitKind: fall, break, continue, return, try, goto */
};

typedef struct {
    Sb *sb;
    const TyView *tv;
} Dump;

/* ---- small writers ---- */

static void put_u32(Sb *b, uint32_t v) {
    sb_printf(b, "%u", (unsigned)v);
}

static void put_name(Sb *b, Sym s) {
    const char *p = s ? intern_str_any(s) : NULL;

    if (!p || !p[0])
        sb_putc(b, '-');
    else
        sb_puts(b, p);
}

static void put_pos(Sb *b, Pos p) {
    sb_printf(b, "%u:%u", (unsigned)p.file, (unsigned)p.off);
}

/* A type through the TyView; prints to a memory stream because the vtable
   writes to FILE *. */
static void put_ty(const Dump *d, SirTy t) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f;

    if (!t) {
        sb_putc(d->sb, '-');
        return;
    }
    if (!d->tv || !d->tv->print) {
        sb_puts(d->sb, "?");
        return;
    }
    f = open_memstream(&buf, &len);
    if (!f) {
        sb_puts(d->sb, "?");
        return;
    }
    d->tv->print(d->tv->cx, t, f);
    fclose(f);
    if (buf) {
        sb_putn(d->sb, buf, len);
        free(buf);
    } else {
        sb_puts(d->sb, "?");
    }
}

static void put_pt(Sb *b, SirPt p) {
    if (p == SIR_NONE) {
        sb_putc(b, '-');
        return;
    }
    sb_printf(b, "P%u", (unsigned)p);
}

static void put_block(Sb *b, SirBlock blk) {
    if (blk == SIR_NONE) {
        sb_puts(b, "none");
        return;
    }
    sb_printf(b, "B%u", (unsigned)blk);
}

static void put_loan(Sb *b, SirLoan loan) {
    if (loan == SIR_NONE) {
        sb_putc(b, '-');
        return;
    }
    sb_printf(b, "l%u", (unsigned)loan);
}

static void put_sep(Sb *b, bool *first, const char *sep) {
    if (!*first)
        sb_puts(b, sep);
    *first = false;
}

/* ---- places, operands and constants ---- */

static bool place_is_none(const SirPlace *p) {
    return p->base == PB_LOCAL && p->id == SIR_NONE && p->nproj == 0;
}

static void put_place(Dump *d, const SirPlace *p) {
    Sb *b = d->sb;
    uint32_t i;

    if (!p) {
        sb_putc(b, '-');
        return;
    }
    if (p->base == PB_LOCAL)
        sb_printf(b, "_%u", (unsigned)p->id);
    else if (p->base == PB_GLOBAL)
        sb_printf(b, "g%u", (unsigned)p->id);
    else
        sb_printf(b, "?%u", (unsigned)p->base);
    if (!p->proj)
        return;
    for (i = 0; i < p->nproj; i++) {
        const SirProj *pr = &p->proj[i];

        switch (pr->kind) {
        case PJ_FIELD:
            sb_printf(b, ".%u", (unsigned)pr->idx);
            break;
        case PJ_INDEX:
            if (pr->key == SIR_NONE)
                sb_puts(b, "[*]");
            else
                sb_printf(b, "[_%u]", (unsigned)pr->key);
            break;
        case PJ_DEREF:
            sb_puts(b, ".*");
            break;
        case PJ_DOWNCAST:
            sb_printf(b, "#v%u", (unsigned)pr->idx);
            break;
        default:
            sb_putc(b, '?');
            break;
        }
    }
}

static void put_const(Dump *d, const SirConst cv);

static void put_escape(Sb *b, uint32_t cp, char quote) {
    switch (cp) {
    case '\a': sb_puts(b, "\\a"); return;
    case '\b': sb_puts(b, "\\b"); return;
    case '\f': sb_puts(b, "\\f"); return;
    case '\n': sb_puts(b, "\\n"); return;
    case '\r': sb_puts(b, "\\r"); return;
    case '\t': sb_puts(b, "\\t"); return;
    case '\v': sb_puts(b, "\\v"); return;
    case '\\': sb_puts(b, "\\\\"); return;
    default:
        break;
    }
    if (cp == (uint32_t)(unsigned char)quote) {
        sb_putc(b, '\\');
        sb_putc(b, quote);
        return;
    }
    if (cp >= 32 && cp < 127) {
        sb_putc(b, (char)cp);
        return;
    }
    if (cp <= 0xFFu)
        sb_printf(b, "\\x%02x", (unsigned)cp);
    else if (cp <= 0xFFFFu)
        sb_printf(b, "\\u%04x", (unsigned)cp);
    else
        sb_printf(b, "\\U%08x", (unsigned)cp);
}

static void put_const(Dump *d, const SirConst cv) {
    Sb *b = d->sb;
    const struct CtVal *v = cv;

    if (!v) {
        sb_putc(b, '-');
        return;
    }
    switch (v->k) {
    case CV_INT:
        if (v->sgn)
            sb_printf(b, "%lld", (long long)v->as.i);
        else
            sb_printf(b, "%llu", (unsigned long long)(uint64_t)v->as.i);
        break;
    case CV_BOOL:
        sb_puts(b, v->as.b ? "true" : "false");
        break;
    case CV_CHAR:
        sb_putc(b, '\'');
        put_escape(b, (uint32_t)v->as.ch, '\'');
        sb_putc(b, '\'');
        break;
    case CV_STR:
    case CV_BYTES: {
        size_t i;

        sb_putc(b, '"');
        for (i = 0; v->as.s.p && i < v->as.s.n; i++) {
            unsigned char c = (unsigned char)v->as.s.p[i];

            put_escape(b, (uint32_t)c, '"');
        }
        sb_putc(b, '"');
        break;
    }
    case CV_ARRAY:
    case CV_TUPLE:
    case CV_SLICE: {
        size_t i;

        sb_putc(b, '[');
        for (i = 0; v->as.arr.v && i < v->as.arr.n; i++) {
            if (i)
                sb_puts(b, ", ");
            put_const(d, &v->as.arr.v[i]);
        }
        sb_putc(b, ']');
        break;
    }
    case CV_STRUCT: {
        size_t i;

        sb_puts(b, "struct{");
        for (i = 0; v->as.agg.v && i < v->as.agg.n; i++) {
            if (i)
                sb_puts(b, ", ");
            put_const(d, &v->as.agg.v[i]);
        }
        sb_putc(b, '}');
        break;
    }
    case CV_ENUM:
        sb_printf(b, "enum#%u", (unsigned)v->as.agg.variant);
        break;
    case CV_VOID:
        sb_puts(b, "void");
        break;
    case CV_TYPE:
        sb_puts(b, "type");
        break;
    default:
        ctv_print(b, v);
        break;
    }
}

/* A float constant is stored in the SIR constant tree as the IEEE-754
 * binary64 bit pattern of the literal (CtVal has no float kind, see
 * build_operand.c): the operand type says it is a float.  Print the shortest
 * decimal that reads back to the same double, as docs/sir.md specifies. */
static void put_float_const(Dump *d, const SirConst cv) {
    Sb *b = d->sb;
    const struct CtVal *v = cv;
    char buf[64];
    double x = 0.0;
    int prec;

    if (!v || v->k != CV_INT) {
        put_const(d, cv);
        return;
    }
    {
        uint64_t bits = (uint64_t)v->as.i;

        memcpy(&x, &bits, sizeof x);
    }
    for (prec = 1; prec <= 17; prec++) {
        snprintf(buf, sizeof buf, "%.*g", prec, x);
        if (strtod(buf, NULL) == x)
            break;
    }
    if (buf[0] && !strpbrk(buf, ".eE")) {
        size_t n = strlen(buf);

        if (n + 2 < sizeof buf) {
            buf[n] = '.';
            buf[n + 1] = '0';
            buf[n + 2] = '\0';
        }
    }
    sb_puts(b, buf);
}

static bool operand_missing(const SirOperand *o) {
    if (!o)
        return true;
    if (o->kind == SO_CONST)
        return o->k == NULL && o->ty == NULL;
    if (o->ty == NULL && o->place.nproj == 0 && o->place.proj == NULL)
        return true;
    return place_is_none(&o->place) && o->place.nproj == 0;
}

static void put_operand(Dump *d, const SirOperand *o) {
    Sb *b = d->sb;

    if (operand_missing(o)) {
        sb_putc(b, '-');
        return;
    }
    if (o->kind == SO_CONST) {
        sb_puts(b, "const ");
        if (d->tv && d->tv->kind && o->ty &&
            d->tv->kind(d->tv->cx, o->ty) == STK_FLOAT)
            put_float_const(d, o->k);
        else
            put_const(d, o->k);
        return;
    }
    if (o->kind == SO_COPY)
        sb_puts(b, "copy ");
    else if (o->kind == SO_MOVE)
        sb_puts(b, "move ");
    else {
        sb_printf(b, "?%u ", (unsigned)o->kind);
    }
    put_place(d, &o->place);
    if (o->flags & SOF_DESTRUCT)
        sb_puts(b, " [destruct]");
    if (o->flags & SOF_REBORROW)
        sb_puts(b, " [reborrow]");
}

/* ---- rvalues ---- */

static const char *borrow_word(uint8_t k) {
    switch (k) {
    case SB_SHARED: return "shared";
    case SB_MUT: return "mut";
    case SB_MUT_2PHASE: return "mut-2phase";
    default: return "?";
    }
}

static const char *cast_word(uint8_t k) {
    switch (k) {
    case SCK_NUMERIC: return "numeric";
    case SCK_BORROW_TO_RAW: return "borrow-to-raw";
    case SCK_RAW_TO_BORROW: return "raw-to-borrow";
    case SCK_DYN: return "dyn";
    case SCK_OTHER: return "other";
    default: return "?";
    }
}

static const char *agg_word(uint8_t k) {
    switch (k) {
    case SAG_STRUCT: return "struct";
    case SAG_TUPLE: return "tuple";
    case SAG_ARRAY: return "array";
    case SAG_VARIANT: return "variant";
    default: return "?";
    }
}

static void put_ops(Dump *d, const SirOperand *ops, uint32_t n) {
    bool first = true;
    uint32_t i;

    sb_putc(d->sb, '(');
    for (i = 0; i < n; i++) {
        put_sep(d->sb, &first, ", ");
        put_operand(d, ops ? &ops[i] : NULL);
    }
    sb_putc(d->sb, ')');
}

static void put_rvalue(Dump *d, const SirRvalue *rv) {
    Sb *b = d->sb;

    switch (rv->kind) {
    case RV_USE:
        sb_puts(b, "use ");
        put_operand(d, rv->n > 0 ? &rv->ops[0] : NULL);
        break;
    case RV_REF:
        sb_puts(b, "ref ");
        sb_puts(b, borrow_word(rv->sub));
        sb_putc(b, ' ');
        put_place(d, &rv->place);
        sb_puts(b, " loan=");
        put_loan(b, rv->loan);
        break;
    case RV_UNARY:
        sb_printf(b, "unary op=%u ", (unsigned)rv->sub);
        put_operand(d, rv->n > 0 ? &rv->ops[0] : NULL);
        break;
    case RV_BINARY:
        sb_printf(b, "binary op=%u ", (unsigned)rv->sub);
        put_operand(d, rv->n > 0 ? &rv->ops[0] : NULL);
        sb_puts(b, ", ");
        put_operand(d, rv->n > 1 ? &rv->ops[1] : NULL);
        break;
    case RV_CAST:
        sb_puts(b, "cast ");
        sb_puts(b, cast_word(rv->sub));
        sb_putc(b, ' ');
        put_operand(d, rv->n > 0 ? &rv->ops[0] : NULL);
        break;
    case RV_AGG:
        sb_puts(b, "agg ");
        sb_puts(b, agg_word(rv->sub));
        sb_putc(b, ' ');
        put_ty(d, rv->ty);
        sb_putc(b, ' ');
        put_ops(d, rv->ops, rv->n);
        break;
    case RV_BOX:
        sb_printf(b, "box op=%u traced=%u ", (unsigned)rv->sub, rv->traced ? 1u : 0u);
        put_operand(d, rv->n > 0 ? &rv->ops[0] : NULL);
        break;
    case RV_LEN:
        sb_puts(b, "len ");
        put_place(d, &rv->place);
        break;
    case RV_DISCR:
        sb_puts(b, "discr ");
        put_place(d, &rv->place);
        break;
    case RV_CLOSURE:
        sb_printf(b, "closure c%u ", (unsigned)rv->closure);
        put_ops(d, rv->ops, rv->n);
        break;
    default:
        sb_printf(b, "rv?%u", (unsigned)rv->kind);
        break;
    }
}

/* ---- origins, statements, terminators ---- */

static void put_origin(Sb *b, const SirOrigin *org) {
    sb_puts(b, " @");
    put_pos(b, org->pos);
    sb_printf(b, "#%u", (unsigned)org->hir);
    if (org->defer != SIR_NONE)
        sb_printf(b, "^d%u", (unsigned)org->defer);
    if (org->edge != 0)
        sb_printf(b, "/e%u", (unsigned)org->edge);
}

static const char *drop_word(uint8_t k) {
    switch (k) {
    case DROP_SCOPE: return "scope";
    case DROP_TEMP: return "temp";
    case DROP_OVERWRITE: return "overwrite";
    case DROP_EXPLICIT: return "explicit";
    case DROP_INSERTED: return "inserted";
    case DROP_UNBOUND: return "unbound";
    default: return "?";
    }
}

static void put_stmt(Dump *d, const SirStmt *s) {
    Sb *b = d->sb;

    switch (s->kind) {
    case ST_ASSIGN:
        sb_puts(b, "assign ");
        put_place(d, &s->u.assign.dst);
        sb_puts(b, " = ");
        put_rvalue(d, &s->u.assign.rv);
        break;
    case ST_STORAGE_LIVE:
    case ST_STORAGE_DEAD:
        sb_puts(b, s->kind == ST_STORAGE_LIVE ? "storage-live " : "storage-dead ");
        if (s->u.local == SIR_NONE)
            sb_putc(b, '-');
        else
            sb_printf(b, "_%u", (unsigned)s->u.local);
        break;
    case ST_DROP:
        sb_puts(b, "drop ");
        sb_puts(b, drop_word(s->u.drop.dk));
        sb_putc(b, ' ');
        put_place(d, &s->u.drop.place);
        break;
    case ST_FREE:
        sb_puts(b, "free ");
        put_place(d, &s->u.place);
        break;
    case ST_CONSUME:
        sb_puts(b, "consume ");
        put_place(d, &s->u.place);
        break;
    case ST_DEFER_ARM:
        sb_printf(b, "defer-arm %u", (unsigned)s->u.id);
        break;
    case ST_UNSAFE_BEGIN:
        sb_puts(b, "unsafe-begin");
        break;
    case ST_UNSAFE_END:
        sb_puts(b, "unsafe-end");
        break;
    default:
        sb_printf(b, "stmt?%u", (unsigned)s->kind);
        break;
    }
}

static const char *switch_origin_word(uint8_t k) {
    switch (k) {
    case SW_IF: return "if";
    case SW_WHILE: return "while";
    case SW_CFOR: return "cfor";
    case SW_MATCH: return "match";
    case SW_FOR_ITER: return "for-iter";
    case SW_DEFER_ERR: return "defer-err";
    case SW_OTHER: return "other";
    default: return "?";
    }
}

/* The intrinsic table names the dump prints.  The table lives in
   intrin.def; keeping the lookup here means sir_dump links without the
   intrinsic support object and prints exactly intrin_name's spelling. */
static const char *intrin_dump_name(uint16_t id) {
    switch (id) {
#define IN(n, i, f) case i: return n;
#include "intrin.def"
#undef IN
    default:
        return NULL;
    }
}

static const char *trap_word(uint8_t k) {
    switch (k) {
    case 0: return "unreachable";
    case 1: return "explicit";
    case 2: return "bounds";
    case 3: return "divzero";
    case 4: return "shift";
    case 5: return "cast";
    case 6: return "requires";
    case 7: return "key";
    case 8: return "overflow";
    case 9: return "alloc";
    case 10: return "drop";
    case 11: return "divoverflow";
    case 12: return "remzero";
    case 13: return "removerflow";
    default: return NULL;
    }
}

static void put_callee(Dump *d, const SirCallee *c) {
    Sb *b = d->sb;
    bool first = true;
    uint32_t i;

    switch (c->kind) {
    case CL_FN:
        sb_puts(b, "fn decl=");
        put_u32(b, c->decl);
        if (c->ntargs > 0) {
            sb_puts(b, " targs=(");
            for (i = 0; i < c->ntargs; i++) {
                put_sep(b, &first, ", ");
                put_ty(d, c->targs ? c->targs[i] : NULL);
            }
            sb_putc(b, ')');
        }
        if (c->is_unsafe)
            sb_puts(b, " unsafe");
        if (c->diverges)
            sb_puts(b, " diverges");
        break;
    case CL_INTRINSIC: {
        const char *nm = intrin_dump_name(c->intrinsic);

        sb_puts(b, "intrin ");
        sb_puts(b, nm ? nm : "?");
        break;
    }
    case CL_INDIRECT:
        sb_puts(b, "indirect ");
        put_operand(d, &c->fnval);
        break;
    default:
        sb_printf(b, "callee?%u", (unsigned)c->kind);
        break;
    }
}

static void put_term(Dump *d, const SirTerm *t) {
    Sb *b = d->sb;
    bool first = true;
    uint32_t i;

    switch (t->kind) {
    case TM_GOTO:
        sb_puts(b, "goto ");
        put_block(b, t->u.go);
        break;
    case TM_SWITCH:
        sb_puts(b, "switch ");
        put_operand(d, &t->u.sw.discr);
        sb_puts(b, " origin=");
        sb_puts(b, switch_origin_word(t->u.sw.origin_kind));
        sb_printf(b, " cond=%u whole=%u loop=", (unsigned)t->u.sw.cond,
                  (unsigned)t->u.sw.cond_whole);
        if (t->u.sw.loop == SIR_NONE)
            sb_putc(b, '-');
        else
            put_u32(b, t->u.sw.loop);
        sb_puts(b, " cases=(");
        for (i = 0; i < t->u.sw.ncase; i++) {
            put_sep(b, &first, ", ");
            if (t->u.sw.cases)
                sb_printf(b, "%lld -> ", (long long)t->u.sw.cases[i].value);
            else
                sb_puts(b, "- -> ");
            put_block(b, t->u.sw.cases ? t->u.sw.cases[i].target : SIR_NONE);
        }
        sb_puts(b, ") else ");
        put_block(b, t->u.sw.otherwise);
        break;
    case TM_CALL:
        sb_puts(b, "call ");
        put_callee(d, &t->u.call.callee);
        sb_puts(b, " args=");
        put_ops(d, t->u.call.args, t->u.call.nargs);
        sb_puts(b, " dest=");
        if (place_is_none(&t->u.call.dest))
            sb_putc(b, '-');
        else
            put_place(d, &t->u.call.dest);
        sb_puts(b, " target=");
        put_block(b, t->u.call.target);
        sb_puts(b, " activate=(");
        first = true;
        for (i = 0; i < t->u.call.nact; i++) {
            put_sep(b, &first, ", ");
            put_loan(b, t->u.call.act ? t->u.call.act[i] : SIR_NONE);
        }
        sb_putc(b, ')');
        break;
    case TM_RETURN:
        sb_puts(b, "return");
        break;
    case TM_TRAP: {
        const char *w = trap_word(t->u.trap.trap_kind);

        sb_puts(b, "trap ");
        if (w)
            sb_puts(b, w);
        else
            sb_printf(b, "trap%u", (unsigned)t->u.trap.trap_kind);
        sb_putc(b, ' ');
        put_operand(d, &t->u.trap.msg);
        break;
    }
    default:
        sb_printf(b, "term?%u", (unsigned)t->kind);
        break;
    }
}

/* ---- body sections ---- */

static void put_body_flags(Sb *b, uint32_t flags) {
    bool first = true;

    if (flags & BODY_UNSAFE_FN) {
        sb_puts(b, "unsafe-fn");
        first = false;
    }
    if (flags & BODY_DIVERGES) {
        if (!first)
            sb_putc(b, ',');
        sb_puts(b, "diverges");
        first = false;
    }
    if (flags & BODY_GENERIC) {
        if (!first)
            sb_putc(b, ',');
        sb_puts(b, "generic");
        first = false;
    }
    if (flags & BODY_CLOSURE) {
        if (!first)
            sb_putc(b, ',');
        sb_puts(b, "closure");
        first = false;
    }
    if (first)
        sb_putc(b, '-');
}

static void put_local_flags(Sb *b, uint16_t flags) {
    static const struct { uint16_t bit; const char *name; } tab[] = {
        { LF_ARG, "arg" },
        { LF_RET, "ret" },
        { LF_VAR, "var" },
        { LF_TEMP, "temp" },
        { LF_OWNER, "owner" },
        { LF_NEEDS_DROP, "needs-drop" },
        { LF_COPY, "copy" },
        { LF_EXCL_VIEW, "excl-view" },
        { LF_GC_CARRYING, "gc-carrying" },
        { LF_UPVAR, "upvar" },
    };
    size_t i;
    bool first = true;

    for (i = 0; i < sizeof tab / sizeof tab[0]; i++) {
        if (!(flags & tab[i].bit))
            continue;
        if (!first)
            sb_putc(b, ',');
        sb_puts(b, tab[i].name);
        first = false;
    }
    if (first)
        sb_putc(b, '-');
}

static const char *loan_flavor_word(uint8_t k) {
    switch (k) {
    case LV_USER: return "user";
    case LV_RECV: return "recv";
    case LV_INDEX: return "index";
    case LV_ARG_REBORROW: return "arg-reborrow";
    case LV_DEREF_CALL: return "deref-call";
    case LV_CAPTURE: return "capture";
    case LV_TASK_CAPTURE: return "task-capture";
    case LV_GUARD: return "guard";
    case LV_TEMP_BORROW: return "temp-borrow";
    default: return "?";
    }
}

static const char *recv_word(uint8_t r) {
    switch (r) {
    case 0: return "none";
    case 1: return "value";
    case 2: return "ref";
    case 3: return "mut";
    case 4: return "own";
    default: return "none";
    }
}

/* Bits of SirDeferInfo.edges: one per BldExitKind value. */
static void put_defer_edges(Sb *b, uint8_t edges) {
    static const char *const words[] = { "fall", "break", "continue", "return", "try", "goto" };
    bool first = true;
    unsigned i;

    if (!edges) {
        sb_putc(b, '-');
        return;
    }
    for (i = 0; i < sizeof words / sizeof words[0]; i++) {
        if (!(edges & (1u << i)))
            continue;
        if (!first)
            sb_putc(b, ',');
        sb_puts(b, words[i]);
        first = false;
    }
    if (first)
        sb_printf(b, "%u", (unsigned)edges);
}

static void put_body(Dump *d, const SirBody *body);

static void put_body(Dump *d, const SirBody *body) {
    Sb *b = d->sb;
    const SirSig *sig = body->sig;
    bool first = true;
    uint32_t i;

    sb_puts(b, "fn ");
    put_name(b, body->name);
    sb_printf(b, " decl=%u at=", (unsigned)body->decl);
    put_pos(b, body->pos);
    sb_puts(b, " entry=");
    put_block(b, body->entry);
    sb_printf(b, " locals=%u args=%u blocks=%u points=%u flags=",
              (unsigned)body->nlocals, (unsigned)body->nargs,
              (unsigned)body->nblocks, (unsigned)body->npoints);
    put_body_flags(b, body->flags);
    sb_putc(b, '\n');

    sb_puts(b, "  sig recv=");
    sb_puts(b, recv_word(sig ? sig->recv : 0));
    sb_puts(b, " params=(");
    for (i = 0; i < (sig ? sig->nparam : 0); i++) {
        put_sep(b, &first, ", ");
        put_ty(d, sig->param ? sig->param[i] : NULL);
    }
    sb_puts(b, ") ret=");
    put_ty(d, sig ? sig->ret : NULL);
    sb_printf(b, " diverges=%u unsafe=%u\n",
              sig && sig->diverges ? 1u : 0u, sig && sig->is_unsafe ? 1u : 0u);

    for (i = 0; i < body->nlocals; i++) {
        const SirLocalDecl *l = &body->locals[i];

        sb_printf(b, "  local _%u ", (unsigned)i);
        put_name(b, l->name);
        sb_puts(b, " : ");
        put_ty(d, l->ty);
        sb_puts(b, " flags=");
        put_local_flags(b, l->flags);
        sb_putc(b, '\n');
    }

    for (i = 0; i < body->nglobals; i++) {
        const SirGlobal *g = &body->globals[i];
        HirId hid = SIR_NONE;

        if (g->decl)
            hid = g->decl->ast ? g->decl->ast->id : 0;
        sb_printf(b, "  global g%u ", (unsigned)i);
        put_name(b, g->name);
        sb_puts(b, " : ");
        put_ty(d, g->ty);
        sb_puts(b, g->is_var ? " var decl=" : " const decl=");
        put_u32(b, hid);
        sb_puts(b, " at=");
        put_pos(b, g->pos);
        sb_putc(b, '\n');
    }

    for (i = 0; i < body->nloans; i++) {
        const SirLoanInfo *l = &body->loans[i];

        sb_printf(b, "  loan l%u ", (unsigned)i);
        sb_puts(b, borrow_word(l->kind));
        sb_puts(b, " flavor=");
        sb_puts(b, loan_flavor_word(l->flavor));
        sb_puts(b, " place=");
        put_place(d, &l->place);
        sb_puts(b, " reserve=");
        put_pt(b, l->reserve);
        sb_puts(b, " activate=");
        put_pt(b, l->activate);
        put_origin(b, &l->org);
        sb_putc(b, '\n');
    }

    for (i = 0; i < body->ndefers; i++) {
        const struct SirDeferInfo *df = body->defers ? &body->defers[i] : NULL;

        sb_printf(b, "  defer d%u at=", (unsigned)i);
        if (df)
            put_pos(b, df->site);
        else
            sb_putc(b, '-');
        sb_puts(b, " block=");
        put_block(b, df ? df->block : SIR_NONE);
        sb_puts(b, " edges=");
        put_defer_edges(b, df ? df->edges : 0);
        sb_putc(b, '\n');
    }

    for (i = 0; i < body->nclosures; i++) {
        const SirBody *cl = body->closures ? body->closures[i] : NULL;

        sb_printf(b, "  closure c%u ", (unsigned)i);
        put_name(b, cl ? cl->name : 0);
        sb_putc(b, '\n');
    }

    for (i = 0; i < body->nblocks; i++) {
        const SirBlockData *bd = &body->blocks[i];
        uint32_t j;

        sb_printf(b, "  block B%u first=", (unsigned)i);
        put_pt(b, bd->first);
        if (bd->flags & BF_LOOP_HEADER)
            sb_puts(b, " loop-header");
        if (bd->flags & BF_INSERTED)
            sb_puts(b, " inserted");
        sb_putc(b, '\n');
        for (j = 0; j < bd->nstmt; j++) {
            SirPt pt = bd->first == SIR_NONE ? SIR_NONE : bd->first + j;

            sb_puts(b, "    ");
            put_pt(b, pt);
            sb_puts(b, ": ");
            put_stmt(d, &bd->stmt[j]);
            if (bd->stmt[j].flags & SF_UNSAFE)
                sb_puts(b, " [unsafe]");
            put_origin(b, &bd->stmt[j].org);
            sb_putc(b, '\n');
        }
        {
            SirPt pt = bd->first == SIR_NONE ? SIR_NONE : bd->first + bd->nstmt;

            sb_puts(b, "    ");
            put_pt(b, pt);
            sb_puts(b, ": ");
            put_term(d, &bd->term);
            if (bd->term.flags & SF_UNSAFE)
                sb_puts(b, " [unsafe]");
            put_origin(b, &bd->term.org);
            sb_putc(b, '\n');
        }
    }
    sb_puts(b, "end\n");

    for (i = 0; i < body->nclosures; i++) {
        const SirBody *cl = body->closures ? body->closures[i] : NULL;

        if (cl) {
            Dump child;

            child.sb = d->sb;
            child.tv = cl->tv ? cl->tv : d->tv;
            put_body(&child, cl);
        }
    }
}

void sir_dump(FILE *out, const SirBody *body) {
    Sb b;
    Dump d;

    if (!out || !body)
        return;
    sb_init(&b);
    d.sb = &b;
    d.tv = body->tv;
    put_body(&d, body);
    if (b.p && b.n)
        (void)fwrite(b.p, 1, b.n, out);
    sb_free(&b);
}
