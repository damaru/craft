#ifndef SC_DRIVER_UNIT_PIPE_H
#define SC_DRIVER_UNIT_PIPE_H

/* the lowering stage's unit pipeline: steps 5 to 8 of spec/language.md §2.2 after the
 * resolve, ct and typeck stages: borrow check and unsafe check, the
 * registered UP_AFTER_CHECKS hooks, lowering into memory, the registered
 * UP_AFTER_LOWER hooks, then the C write. other stages register their
 * steps through unit_pipe_hook; they never edit unit_pipe.c. */

#include "base.h"
#include "base/arena.h"
#include "base/diag.h"
#include "driver/session.h"
#include "lower/lower.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "sir/sir.h"

struct Summary;

typedef enum { UP_AFTER_CHECKS, UP_AFTER_LOWER } UnitPipePoint;
typedef int (*UnitPipeFn)(Session *s, const SirUnit *u, const LowerOut *lo);

/* The in-memory result of one unit: the C paths written and the lowered
   writers, summary and external-name list. The caller owns the struct; the
   strings live in the session arena. */
typedef struct UnitOut {
    char *c_path;
    char *strict_c_path;
    char *c_buf;
    size_t c_len;
    char *strict_c_buf;
    size_t strict_c_len;
    Cw *cw;
    Cw *strict_cw;
    struct Summary *summary;
    const CExport *exports;
    size_t nexports;
    int fp_mode;
    bool lowered;
    bool skip_c_write; /* serialize C to c_buf/strict_c_buf instead of disk */
} UnitOut;

void unit_pipe_hook(UnitPipePoint at, UnitPipeFn fn);
int unit_compile(Session *s, FileId root, UnitOut *out);
int unit_compile_with(Session *s, FileId root, const char *unit_name,
                      bool write_iface, UnitOut *out);
int unit_compile_rel(Session *s, FileId root, const char *unit_name,
                     const char *unit_rel, bool write_iface, UnitOut *out);
void unit_out_free(UnitOut *out);

/* Run the check and lowering stages on an already loaded unit and write the
   C outputs when an output directory or --emit-c asked for them. Used by
   both `craft compile` (which keeps its Sema for the interface and dumps)
   and unit_compile (the per-unit build entry). */
int unit_pipe_lower(Session *s, Sema *sema, HirUnit *u, UnitOut *out);
int unit_pipe_lower_named(Session *s, Sema *sema, HirUnit *u,
                          const char *unit_name, UnitOut *out);

#endif
