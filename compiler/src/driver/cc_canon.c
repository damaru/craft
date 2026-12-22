/* the lowering stage's contribution to the resolver's configuration hash: the C-compiler identity
 * text, plus the driver-owned `restrict` and per-unit `fp` keys. The
 * hash itself is iface_config_hash (sema, one implementation); this file
 * only provides deterministic `key=value` text for its extra inputs.
 *
 * The text is key-sorted. target_cc_canon covers the `cc` value: the
 * compiler family, its version and the SHA-256 of its predefined-macro
 * set. The compiler path is deliberately absent, so moving a toolchain
 * does not invalidate interfaces. cc_canon_restrict and cc_canon_fp
 * render the remaining lower keys; cc_canon_extra writes both in sorted
 * order for a caller that builds one hash-input block.
 *
 * target_cc_canon's prototype is frozen in target.h; the two extra
 * renderers are not declared in a header yet ( may not edit headers),
 * so consumers must declare them when they are wired into cmd_compile. */

#include "base.h"
#include "base/strbuf.h"
#include "driver/target.h"
#include "sema/hir.h"

static const char *fam_name(CcFamily f) {
    switch (f) {
    case CC_GCC:   return "gcc";
    case CC_CLANG: return "clang";
    case CC_MSVC:  return "msvc";
    default:       return "unknown";
    }
}

static const char *fp_name(int mode) {
    switch (mode) {
    case FPM_STRICT:   return "strict";
    case FPM_CONTRACT: return "contract";
    case FPM_REASSOC:  return "reassoc";
    default:           return "unknown";
    }
}

static void kv(Sb *out, const char *key, const char *val) {
    sb_puts(out, key);
    sb_putc(out, '=');
    sb_puts(out, val ? val : "");
    sb_putc(out, '\n');
}

void target_cc_canon(const CcInfo *cc, Sb *out) {
    const char *ver = cc && cc->version ? cc->version : "unknown";
    const char *mac = cc && cc->macro_hash[0] ? cc->macro_hash : "";

    kv(out, "family", fam_name(cc ? cc->fam : CC_UNKNOWN));
    kv(out, "macro", mac);
    kv(out, "version", ver);
}

void cc_canon_fp(Sb *out, int mode, const char *const *flags, size_t n) {
    size_t i;

    sb_puts(out, "fp=");
    sb_puts(out, fp_name(mode));
    for (i = 0; i < n; i++) {
        sb_putc(out, ' ');
        sb_puts(out, flags[i] ? flags[i] : "");
    }
    sb_putc(out, '\n');
}

void cc_canon_restrict(Sb *out, bool on) {
    kv(out, "restrict", on ? "on" : "off");
}

void cc_canon_extra(Sb *out, int mode, const char *const *flags, size_t n,
                    bool restrict_on) {
    cc_canon_fp(out, mode, flags, n);
    cc_canon_restrict(out, restrict_on);
}
