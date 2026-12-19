/* ==========================================================================
 * M6c1 c42: the lowering entry point (`lower_unit`), its option/diagnostic
 * plumbing and the two registration hooks the emitter exposes to later
 * milestones.
 * ========================================================================== */

#include "lower/emit_int.h"
#include "lower/mono.h"

#include <string.h>

#include "check/check.h"
#include "driver/session.h"
#include "sema/generics.h"

/* M10 replaces the entry wrapper for test mode through this pointer.  M6c2
   supplies the default `main` lowering; while it is NULL the unit emitter
   owns the default entry shape. */
static MainEmitFn g_main_emitter;

void lower_set_main_emitter(MainEmitFn fn) {
    g_main_emitter = fn;
}

MainEmitFn lower_get_main_emitter(void) {
    return g_main_emitter;
}

static const char *unit_display_path(const LowerOpts *o, const HirUnit *hu) {
    const char *p = o ? o->display_path : NULL;

    if (p && p[0])
        return p;
    if (hu && hu->mod) {
        if (hu->mod->rel && hu->mod->rel[0])
            return hu->mod->rel;
        if (hu->mod->path && hu->mod->path[0])
            return hu->mod->path;
    }
    return "<input>";
}

static const char *unit_canon_path(const HirUnit *hu, const char *fallback) {
    if (hu && hu->mod) {
        if (hu->mod->rel && hu->mod->rel[0])
            return hu->mod->rel;
        if (hu->mod->path && hu->mod->path[0])
            return hu->mod->path;
    }
    return fallback;
}

static const SrcMap *unit_srcmap(const LowerOpts *o) {
    if (o && o->chk && o->chk->s)
        return o->chk->s->map;
    return NULL;
}

static TyCtx *unit_tyctx(const LowerOpts *o) {
    if (o && o->chk && o->chk->tc)
        return o->chk->tc;
    if (o && o->gen)
        return o->gen->tc;
    return NULL;
}

static Cw *unit_writer(Arena *a, const SrcMap *sm, const char *display,
                       const char *canon, TyCtx *tc, const LayoutModel *model,
                       bool line_directives) {
    Cw *w = cw_new(a, sm, display, line_directives);

    ctype_bind(w, tc, canon);
    cw_set_model(w, model);
    cw_set_hir_units(w, true);
    return w;
}

int lower_unit(const LowerOpts *o, const SirUnit *u, Arena *a, Diags *d,
               LowerOut *out) {
    TargetCfg hostcfg;
    const TargetCfg *cfg;
    LayoutModel *model;
    const HirUnit *hu;
    const SrcMap *sm;
    TyCtx *tc;
    const char *display, *canon;
    Cw *cw, *strict = NULL;
    Emit e;
    bool relaxed, ok;
    int rc = 0;

    if (!out)
        return 1;
    memset(out, 0, sizeof *out);
    if (!o || !u || !a)
        return 1;

    cfg = o->cfg;
    if (!cfg) {
        tcfg_host(&hostcfg);
        cfg = &hostcfg;
    }
    hu = lv_s_unit_hir(u);
    sm = unit_srcmap(o);
    tc = unit_tyctx(o);
    display = unit_display_path(o, hu);
    canon = unit_canon_path(hu, display);
    model = arena_alloc(a, sizeof *model);
    if (!model)
        return 1;
    layout_model_from(cfg, model);

    cw = unit_writer(a, sm, display, canon, tc, model, o->line_directives);
    relaxed = hu && hu->fp_mode != FPM_STRICT;
    if (relaxed)
        strict = unit_writer(a, sm, display, canon, tc, model,
                             o->line_directives);

    emit_unit_ctx_init(&e, o, u, a, cw, strict, d, model);
    e.cfg = cfg;
    e.cw = cw;
    e.cw_main = cw;
    e.strict_cw = strict;
    e.cw_strict = strict;
    e.display_path = display;

    ok = emit_sir_unit(&e);
    if (!ok || e.failed || e.errors > 0 ||
        (d && diags_count(d, SEV_ERROR) > 0))
        rc = 1;

    out->cw = cw;
    out->strict_cw = strict;
    out->sum = e.sum ? e.sum : summary_new(a);
    out->exports = e.exports;
    out->nexports = e.nexports;
    emit_unit_ctx_done(&e);
    return rc;
}
