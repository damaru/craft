#include "ct_int.h"

#include "sema/sema.h"
#include "sema/tcfg.h"

static const TargetCfg *tcfg_of(CtCtx *cx) {
    static TargetCfg host;
    static bool init;

    if (cx->sema->opts.tcfg)
        return cx->sema->opts.tcfg;
    if (!init) {
        tcfg_host(&host);
        init = true;
    }
    return &host;
}

static int t_u64(CtCtx *cx, CtVal *out, uint64_t v) {
    out->k = CV_INT;
    out->bits = 64;
    out->sgn = false;
    out->as.i = (int64_t)v;
    (void)cx;
    return 0;
}

static int t_bool(CtCtx *cx, CtVal *out, bool v) {
    (void)cx;
    out->k = CV_BOOL;
    out->as.b = v;
    return 0;
}

#define TARGET_FN(name) static int tg_##name(CtCtx *cx, const CtCall *c, CtVal *out) { (void)c;

#define TARGET_END }
TARGET_FN(ptr_bits) return t_u64(cx, out, tcfg_of(cx)->ptr_bits); TARGET_END
TARGET_FN(usize_bits) return t_u64(cx, out, tcfg_of(cx)->usize_bits); TARGET_END
TARGET_FN(os_linux) return t_bool(cx, out, tcfg_of(cx)->os == 1); TARGET_END
TARGET_FN(arch_x86_64) return t_bool(cx, out, tcfg_of(cx)->arch == 1); TARGET_END
TARGET_FN(big_endian) return t_bool(cx, out, tcfg_of(cx)->endian == 1); TARGET_END

void ct_register_target(void) {
    (void)ct_register_intrinsic("std/target", "ptr_bits", tg_ptr_bits);
    (void)ct_register_intrinsic("std/target", "usize_bits", tg_usize_bits);
    (void)ct_register_intrinsic("std/target", "os_linux", tg_os_linux);
    (void)ct_register_intrinsic("std/target", "arch_x86_64", tg_arch_x86_64);
    (void)ct_register_intrinsic("std/target", "big_endian", tg_big_endian);
}
