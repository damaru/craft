#include "ct_int.h"

#include "base/intern.h"
#include "driver/target.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "sema/tcfg.h"

static const TargetCfg *tcfg_of(CtCtx *cx) {
    static TargetCfg host;
    static bool init;

    if (cx->sema->opts.tcfg)
        return cx->sema->opts.tcfg;
    if (!init) {
        tcfg_host(&host);
        host.debug = true;               /* spec/lib/target.md: DEBUG defaults to true */
        init = true;
    }
    return &host;
}

static int t_u32(CtCtx *cx, CtVal *out, uint32_t v) {
    (void)cx;
    out->k = CV_INT;
    out->bits = 32;
    out->sgn = false;
    out->as.u = v;
    return 0;
}

static int t_bool(CtCtx *cx, CtVal *out, bool v) {
    (void)cx;
    out->k = CV_BOOL;
    out->as.b = v;
    return 0;
}

/* ARCH/OS/ENDIAN: a CV_ENUM over the enum declaration the constant's declared
 * type names, so `t.OS == t.Os.Linux` compares the same declaration as the
 * variant. */
static const HirDef *enum_of_const(const HirDef *cnst) {
    const HirTy *ty;
    const HirDef *en;
    int depth = 0;

    if (!cnst || cnst->kind != DK_CONST)
        return NULL;
    ty = cnst->as.cnst.ty;
    if (!ty || ty->kind != HT_NAME)
        return NULL;
    en = ty->def;
    while (en && en->kind == DK_ALIAS && en->as.alias.target && depth++ < 16) {
        const HirTy *tg = en->as.alias.target;

        if (!tg || tg->kind != HT_NAME)
            return NULL;
        en = tg->def;
    }
    return en && en->kind == DK_ENUM ? en : NULL;
}

static int t_enum(CtCtx *cx, const CtCall *call, CtVal *out, int idx) {
    const HirDef *en = enum_of_const(call ? call->def : NULL);

    if (!en || idx < 0 || (uint32_t)idx >= en->as.en.variants.n) {
        ct_trap(cx, 601, call ? call->pos : (Pos){ 0, 0 },
                "target constant '%s' has no enum value",
                call && call->in ? call->in->name : "?");
        return 1;
    }
    out->k = CV_ENUM;
    out->as.agg.def = en;
    out->as.agg.variant = (uint32_t)idx;
    out->as.agg.n = 0;
    out->as.agg.v = NULL;
    return 0;
}

/* Every `std/target` constant is registered under its own name and evaluated
 * from the target configuration through `target_const` (`driver/target_caps.c`,
 * the one decoder of spec/lib/target.md §3). */
static int tg_const(CtCtx *cx, const CtCall *call, CtVal *out) {
    TargetConst tc;

    if (!call || !call->in || !call->in->name ||
        !target_const(tcfg_of(cx), call->in->name, &tc)) {
        ct_trap(cx, 601, call ? call->pos : (Pos){ 0, 0 },
                "target constant '%s' is not known",
                call && call->in && call->in->name ? call->in->name : "?");
        return 1;
    }
    switch (tc.kind) {
    case TC_BOOL:   return t_bool(cx, out, tc.v.b);
    case TC_U32:    return t_u32(cx, out, tc.v.u);
    case TC_ARCH:
    case TC_OS:
    case TC_ENDIAN: return t_enum(cx, call, out, tc.v.e);
    }
    ct_trap(cx, 601, call->pos, "target constant '%s' has an unknown kind",
            call->in->name);
    return 1;
}

/* A bodiless `pub const` of a compiler-provided unit whose name is in the CT
 * intrinsic registry: its value is produced by the registered intrinsic with
 * an empty argument list, exactly like a function intrinsic's result. */
int ct_const_intrinsic(CtCtx *cx, HirDef *d, const CtVal **out) {
    const CtIntrinsic *in;
    const char *nm;
    CtCall call;
    CtVal *r;

    if (!cx || !d || d->kind != DK_CONST || d->as.cnst.init)
        return 1;
    if (!d->unit || !d->unit->mod || !d->unit->mod->provided)
        return 1;
    nm = intern_str(cx->sema->in, d->name, NULL);
    in = ct_intrinsic_for(d->unit, nm);
    if (!in)
        return 1;
    call.in = in;
    call.args = NULL;
    call.nargs = 0;
    call.pos = d->pos;
    call.def = d;
    call.node = NULL;
    r = ctv_new(cx, CV_VOID);
    if (in->fn(cx, &call, r))
        return -1;
    ((HirDef *)d)->as.cnst.cval = r;
    d->state = DS_VALUE_DONE;
    *out = r;
    return 0;
}

void ct_register_target(void) {
    static const char *const names[] = {
        "ARCH", "OS", "ENDIAN",
        "PTR_BITS", "USIZE_BITS",
        "HAS_GC", "HAS_THREADS", "HAS_CLOCK", "HAS_LOCK_FREE_ATOMIC64",
        "HOSTED", "DEBUG",
        "HAS_C_SETJMP", "HAS_C_STDIO", "HAS_C_STDLIB", "HAS_C_TIME", "HAS_C_MEM",
        "MATH_BINDING_SYSTEM", "MATH_BINDING_CORE_MATH", "MATH_BINDING_NONE",
        "HAS_ARGS", "HAS_ENV_READ", "HAS_ENV", "HAS_CWD",
        "HAS_SIGNALS", "HAS_SIGNALS_POSIX", "HAS_ENTROPY",
        "HAS_FS_STDC", "HAS_FS", "HAS_SYMLINK", "HAS_PROCESS", "HAS_SHELL",
        "HAS_CLOCK_MONO", "HAS_CLOCK_WALL", "HAS_LOCAL_TZ", "HAS_NET", "HAS_TERM",
    };

    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++)
        (void)ct_register_intrinsic("std/target", names[i], tg_const);
}
