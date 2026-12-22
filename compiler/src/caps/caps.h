#ifndef SC_CAPS_CAPS_H
#define SC_CAPS_CAPS_H

#include "base.h"
#include "arena.h"
#include "diag.h"
#include "driver/sumry.h"
#include "sema/tcfg.h"

/* link capability sets, leaf/intrinsic classifiers, transitive SCC closure,
 * and E214 diagnostics (spec/bindings.md §1.4, §3.6; Q171, Q172). */

typedef uint32_t CapSet;

#define CAPB(c)       (1u << (unsigned)(c))
#define CAPS_FAMILIES (CAPB(CAP_OS) | CAPB(CAP_FS) | CAPB(CAP_PROC) | CAPB(CAP_NET) | CAPB(CAP_TIME))
#define CAPS_TARGET_C (CAPB(CAP_C_SETJMP) | CAPB(CAP_C_STDIO) | CAPB(CAP_C_STDLIB) | CAPB(CAP_C_TIME))

const char *cap_name(Cap c);
bool        cap_parse(const char *s, size_t n, Cap *out);
CapSet      caps_selected(const TargetCfg *cfg);

Cap         capmap_leaf(const char *cname);
CapSet      capmap_intrinsic(uint16_t intrin_id);

typedef struct CapClose CapClose;
CapClose   *caps_close(const Summary *unit, const Summary *const *imported,
                       size_t nimp, Arena *a);
CapSet      caps_closed(const CapClose *cc, const char *cname);

void        capmsg_e214(Diags *d, Pos at, const char *item, CapSet missing,
                        const TargetCfg *cfg);

#endif
