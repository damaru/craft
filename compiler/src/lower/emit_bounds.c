/* Emitters for the bounds-check guards produced by sir_bounds_analyze.

   Guards run once in the loop preheader, after the loop's setup statements
   and before the goto to the header.  Each guard tests the unsigned bound
   against the slice length (or the base+extent against it) with the base
   comparison first so the subtraction cannot wrap, traps at the loop
   condition's source position when the check fails, and marks the trap path
   cold/unreachable. */

#include "lower/emit_int.h"
#include "sir/bounds.h"

#include <inttypes.h>
#include <string.h>

static const char *slice_len_expr(Emit *e, const SirBoundsGuard *g) {
    const char *sp = emit_place_text(e, &g->slice);
    const Type *st = emit_place_type(e, &g->slice);

    if (!sp || !st)
        return NULL;
    if (st->kind == TY_SLICE || st->kind == TY_SLICE_MUT ||
        st->kind == TY_STR)
        return em_fmt(e, "(%s).len", sp);
    if (st->kind == TY_ARRAY) {
        uint64_t n = 0;

        if (lv_ty_len_val(st, &n))
            return em_fmt(e, "%" PRIu64 "u", n);
    }
    return NULL;
}

static void emit_one_guard(Emit *e, const SirBoundsGuard *g) {
    const char *len = slice_len_expr(e, g);
    const char *count = emit_operand_text(e, &g->count);
    const char *cond, *idx;
    unsigned line = 1, col = 1;

    if (!len || !count)
        return;
    cw_include(e->cw, "safec_trap.h", true);
    if (g->kind == SIR_BOUNDS_EXTENT) {
        const char *base = emit_local_cname(e, g->base);

        if (!base)
            return;
        cond = em_fmt(e,
                      "SC_UNLIKELY((uint64_t)(%s) != 0 && "
                      "((uint64_t)(%s) > (uint64_t)(%s) || "
                      "(uint64_t)(%s) > (uint64_t)(%s) - (uint64_t)(%s)))",
                      count, base, len, count, len, base);
        idx = em_fmt(e,
                     "((uint64_t)(%s) > (uint64_t)(%s) ? "
                     "(uint64_t)(%s) : (uint64_t)(%s))",
                     base, len, base, len);
    } else {
        cond = em_fmt(e,
                      "SC_UNLIKELY((uint64_t)(%s) != 0 && "
                      "(uint64_t)(%s) > (uint64_t)(%s))",
                      count, count, len);
        idx = em_fmt(e, "(uint64_t)(%s)", len);
    }
    if (!cond || !idx)
        return;
    cw_pos_loc(e->cw, g->pos, NULL, &line, &col);
    if (!line)
        line = 1;
    if (!col)
        col = 1;
    cw_line(e->cw, CW_FUNCS, g->pos);
    em_printf(e, "if (%s) {", cond);
    em_printf(e, "    sc_trap_bounds(%s, %uu, %uu, sc_val_u(%s), (uint64_t)(%s));",
              em_file(e), line, col, idx, len);
    em_printf(e, "    SC_UNREACHABLE();");
    em_printf(e, "}");
}

void emit_bounds_guards(Emit *e, SirBlock blk) {
    const SirBoundsGuard *g;

    if (!e || !e->cw || !e->bounds)
        return;
    for (g = e->bounds->head; g; g = g->next) {
        if (g->at != blk)
            continue;
        emit_one_guard(e, g);
    }
}
