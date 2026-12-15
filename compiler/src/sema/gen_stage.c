#include "sema/gen_hir.h"

#include <stdio.h>
#include <string.h>

#include "driver/pipeline.h"
#include "sema/iface_sats.h"
#include "sema/modules.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/iface_inline.h"

/* M4b B03: the `generics` SemaPlugin, the session's GenCtx and the stage entry.

   The plugin creates one GenCtx per Sema at session init (cmd_check.c installs
   it right after typeck_plugin and before sema_check_unit, so M4's TcGenHooks
   are in place when the typer meets a generic item).  The GenHost this file
   supplies is the one over the merged M2/M3 headers:

     Decl       = const HirDef *   (M2's HirItem, as Type.decl)
     Unit       = const HirUnit *
     decl_unit  = HirDef.unit
     decl_class = genh_def_class   (hir.h's DefKind)
     decl_name  = HirDef.name
     unit_is_prelude = unit_is_compiler_provided (every prelude/ unit is
                  `provided`; prelude.c:265)
     unit_imports = the transitive closure (genh_unit_imports; modules.h's
                  unit_imports is the direct edge only)
     wk         = genh_prelude_decl: req_known_name(k) in prelude_scope, the
                  table wk_get reads (WkId does not name all 27 PreludeReqs)
     unit_name  = the unit's module-relative path ("std/vec.sc", "user.sc")

   gen_hooks_install is B17's gen_hooks.c: it fills M3's TcGenHooks, installs
   them and returns true once the GenCtx holds collected tables (it returns
   false at session init, before any collection -- see gen_install below).
   Two definitions here are stubs owned by B18 and must be deleted when
   gen_driver.c lands:
     gen_check_unit     -> B18's gen_driver.c
     gen_dump_reqs/gen_dump_insts -> B18's gen_driver.c */

/* ---- the per-session record ---- */

typedef struct GenStage {
    Sema *s;
    GenCtx *g;
    GenHost host;
} GenStage;

/* Process-lifetime index Sema* -> GenStage* (the pattern sat_host.c's host_map
   and item_ty.c's table use).  The record itself lives in the Sema's arena; an
   install always replaces the entry for its Sema, so a later Sema that reuses a
   freed address never sees a dangling stage. */
static GenStage **stage_table;
static size_t nstage, capstage;

static GenStage *stage_find(const Sema *s) {
    size_t i;

    if (!s)
        return NULL;
    for (i = 0; i < nstage; i++)
        if (stage_table[i] && stage_table[i]->s == s)
            return stage_table[i];
    return NULL;
}

/* ---- the GenHost over the merged HIR ---- */

static Unit host_decl_unit(void *ud, Decl d) {
    (void)ud;
    return genh_decl_unit(genh_def(d));
}

static DefClass host_decl_class(void *ud, Decl d) {
    (void)ud;
    return genh_def_class(genh_def(d));
}

static Sym host_decl_name(void *ud, Decl d) {
    const HirDef *hd = genh_def(d);

    (void)ud;
    return hd ? hd->name : 0;
}

static bool host_unit_is_prelude(void *ud, Unit u) {
    (void)ud;
    return unit_is_compiler_provided(genh_unit(u));
}

static bool host_unit_imports(void *ud, Unit from, Unit to) {
    (void)ud;
    return genh_unit_imports(genh_unit(from), genh_unit(to));
}

static Decl host_wk(void *ud, uint32_t prelude_req) {
    GenStage *st = ud;

    if (!st || (unsigned)prelude_req >= (unsigned)PR__COUNT)
        return NULL;
    return genh_prelude_decl(st->s, (PreludeReq)prelude_req);
}

static Sym host_unit_name(void *ud, Unit u) {
    GenStage *st = ud;
    const HirUnit *hu = genh_unit(u);
    const char *p = NULL;

    if (!st || !st->s || !hu)
        return 0;
    if (hu->mod) {
        if (hu->mod->rel && hu->mod->rel[0])
            p = hu->mod->rel;
        else if (hu->mod->path && hu->mod->path[0])
            p = hu->mod->path;
    }
    if (!p)
        p = srcmap_path(st->s->map, hu->file);
    if (!p || !p[0])
        return 0;
    return intern(st->s->in, p, strlen(p));
}

/* ---- the plugin ---- */

static void gen_install(Sema *s) {
    Tc *tc;
    GenStage *st;
    size_t i;

    if (!s)
        return;
    /* M4b B11: the `@sats` section of the `.sci` registry.  Registration is
       once per process (idempotent here); B10's `iface_inline_register()`
       belongs right before this call once `iface_inline.c` lands. */
    (void)iface_sats_register();
    tc = tc_for_sema(s);
    st = arena_alloc(s->arena, sizeof *st);
    st->s = s;
    st->host.ud = st;
    st->host.decl_unit = host_decl_unit;
    st->host.decl_class = host_decl_class;
    st->host.decl_name = host_decl_name;
    st->host.unit_is_prelude = host_unit_is_prelude;
    st->host.unit_imports = host_unit_imports;
    st->host.wk = host_wk;
    st->host.unit_name = host_unit_name;
    st->g = gen_new(s->arena, tc ? tc->tctx : NULL, s->in, s->diags, &st->host);
    if (!st->g)
        return;
    st->g->tcx = tc;
    /* M4b B03/B17: M4's TcGenHooks, the SatHost and the ParamOracle go in
       together, and only once gen_hooks_install reports them installed.  The
       SatHost replaces M3's sat_simple host (tc.c), which answers `satisfy`
       from the HIR directly; M4's host answers from the requirement tables,
       and those are empty at session init (collection is the generics stage's
       job), so installing the host here would turn every `satisfy` in the
       existing suite into an E505.  gen_hooks_install (gen_hooks.c, B17)
       therefore returns false until the GenCtx holds collected tables: this
       call leaves M3's host in place, and B18's driver calls it again after
       collection, when sat_host_install (which registers the ParamOracle too,
       and is idempotent) goes in. */
    if (gen_hooks_install(st->g))
        (void)sat_host_install(st->g);
    /* M4b B32: register the `@inline` interface section with M2's registry.
       Registration is idempotent, so a session installs it once and a test
       may call it too; no interface is written while gen_check_unit is a
       stub, so existing `.sci` files stay byte-identical. */
    (void)iface_inline_register();

    for (i = 0; i < nstage; i++)
        if (stage_table[i] && stage_table[i]->s == s) {
            stage_table[i] = st;
            return;
        }
    if (nstage == capstage) {
        size_t cap = capstage ? capstage * 2 : 4;
        GenStage **nv = xrealloc(stage_table, cap * sizeof *nv);

        stage_table = nv;
        capstage = cap;
    }
    stage_table[nstage++] = st;
}

const SemaPlugin generics_plugin = { "generics", gen_install };

/* ---- gen_ctx / gen_set_hooks ---- */

GenCtx *gen_ctx(Sema *s) {
    GenStage *st = stage_find(s);

    return st ? st->g : NULL;
}

/* M5 replaces the permissive default `send_sync` answer from its own plugin
   install (`gen_set_hooks(gen_ctx(sema), &hooks)`).  A NULL callback keeps the
   default gen_new installed. */
void gen_set_hooks(GenCtx *g, const GenHooks *h) {
    if (!g || !h || !h->send_sync)
        return;
    g->hooks = *h;
}

/* ---- stubs owned by B18 (delete each when gen_driver.c lands) ---- */

/* M4b B18: gen_driver.c defines all three for real -- gen_check_unit runs
   collect generics, collect requirements, collect satisfactions + coherence,
   the declaration rules, the satisfaction checks, wf, bodies; gen_dump_reqs
   and gen_dump_insts write the two sorted golden formats.  Until then the
   stage is a no-op that links and prints nothing. */
uint32_t gen_check_unit(GenCtx *g, Unit u) {
    (void)g;
    (void)u;
    return 0;
}

void gen_dump_reqs(GenCtx *g, FILE *out) {
    (void)g;
    (void)out;
}

void gen_dump_insts(GenCtx *g, FILE *out) {
    (void)g;
    (void)out;
}

/* ---- the stage ---- */

int stage_generics_unit(Sema *s, HirUnit *u, bool dump_reqs, bool dump_insts) {
    GenCtx *g;
    uint32_t errs;

    if (!s || !u)
        return 0;
    g = gen_ctx(s);
    if (!g)
        return 0;                     /* the plugin was not installed for s */
    errs = gen_check_unit(g, genh_unit_handle(u));
    if (errs)
        return (int)errs;
    if (dump_reqs)
        gen_dump_reqs(g, stdout);
    if (dump_insts)
        gen_dump_insts(g, stdout);
    return 0;
}

/* The `generics` row of pipeline.c's Stage table, after `parse`.  pipeline.c
   drives M1's parse-only modes (--parse-only, --dump-ast, --dump-tokens), where
   no unit is resolved or typed, so the row is a no-op; the real generics stage
   is stage_generics_unit, which cmd_check.c calls after M3's typeck.  The row
   keeps the stage order of docs/plans/compiler-m4-generics-requirements.md
   (resolve, ct, check, typeck, generics, borrowck) visible in the one table
   docs/architecture.md names. */
int stage_generics_pipeline(Session *s, FileId root) {
    (void)s;
    (void)root;
    return 0;
}
