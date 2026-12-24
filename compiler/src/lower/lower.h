#ifndef SC_LOWER_LOWER_H
#define SC_LOWER_LOWER_H

/* lower lowering entry points and shared emission context (D2, D3). */

#include "base.h"
#include "base/arena.h"
#include "base/diag.h"
#include "driver/ccdrv.h"
#include "lower/cwriter.h"
#include "lower/view.h"
#include "sema/tcfg.h"
#include "sema/types.h"
#include "sir/sir.h"

struct GenCtx;
struct CheckCx;
struct HirDef;
struct HirExpr;
struct Summary;

typedef struct Emit Emit;
typedef struct Mono Mono;

typedef struct LowerOpts {
    const TargetCfg *cfg;
    const CcInfo *cc;
    bool line_directives, test_mode, bounds_checks;
    bool restrict_off;
    const char *display_path;
    bool (*discharged)(void *cx, uint32_t call_id);
    void *discharged_cx;
    struct GenCtx *gen;
    struct CheckCx *chk;
} LowerOpts;

typedef struct {
    const char *name;
    Type *ty;
    bool pub;
    const char *src_name;   /* source test name, for craft test's table */
    const char *file;       /* source file shown in failure locations */
    uint32_t line;
    bool is_test;
} CExport;

typedef struct LowerOut {
    Cw *cw;
    Cw *strict_cw;
    struct Summary *sum;
    const CExport *exports;
    size_t nexports;
} LowerOut;

int lower_unit(const LowerOpts *o, const SirUnit *u, Arena *a, Diags *d, LowerOut *out);

/* lowers the whole unit into `e`'s writers in memory. */
bool emit_sir_unit(Emit *e);

typedef void (*MainEmitFn)(Emit *e, const char *main_cname);
void lower_set_main_emitter(MainEmitFn fn);
MainEmitFn lower_get_main_emitter(void);

typedef bool (*ConstInitFn)(Emit *e, const struct HirExpr *init, const Type *ty);
void lower_register_const_init(ConstInitFn fn);

void emit_printf(Emit *e, const char *fmt, ...);
const char *emit_type_name(Emit *e, Type *t);
void emit_drop(Emit *e, const Type *t, const char *place);

#endif
