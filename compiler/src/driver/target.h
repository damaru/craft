#ifndef SC_DRIVER_TARGET_H
#define SC_DRIVER_TARGET_H

#include "base.h"
#include "base/diag.h"
#include "base/strbuf.h"
#include "driver/ccdrv.h"
#include "driver/paths.h"
#include "sema/tcfg.h"

typedef enum { ARCH_X86, ARCH_X86_64, ARCH_ARM32, ARCH_AARCH64, ARCH_RISCV32, ARCH_RISCV64, ARCH_WASM32, ARCH_OTHER } Arch;
typedef enum { OS_FREESTANDING, OS_LINUX, OS_MACOS, OS_WINDOWS, OS_FREEBSD, OS_NETBSD, OS_OPENBSD, OS_OTHER } OsKind;
typedef enum { END_LITTLE, END_BIG } Endian;

typedef union { bool b; uint32_t u; int e; } TargetVal;                /* e: variant index of Arch, Os, Endian */
typedef struct { enum { TC_BOOL, TC_U32, TC_ARCH, TC_OS, TC_ENDIAN } kind; TargetVal v; } TargetConst;

bool target_load(const Paths *p, const char *name_or_path, TargetCfg *out, Diags *d);
bool target_parse_text(const char *text, size_t n, const char *origin, TargetCfg *io, Diags *d);
bool target_cap(const TargetCfg *c, const char *name);
bool target_const(const TargetCfg *c, const char *name, TargetConst *out);
void target_cc_canon(const CcInfo *cc, Sb *out);
/* the extra configuration-hash inputs (Q201, Q203), next to the compiler
   identity: one renderer per key and the sorted combined form */
void cc_canon_fp(Sb *out, int mode, const char *const *flags, size_t n);
void cc_canon_restrict(Sb *out, bool on);
void cc_canon_extra(Sb *out, int mode, const char *const *flags, size_t n, bool restrict_on);
void target_free(TargetCfg *c);

#endif
