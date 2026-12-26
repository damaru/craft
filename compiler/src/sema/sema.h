#ifndef SC_SEMA_SEMA_H
#define SC_SEMA_SEMA_H

#include "base.h"
#include "syntax/ast.h"
#include "hir.h"

typedef struct Expansion Expansion;
typedef struct CtVal CtVal;
struct TargetCfg;
struct CcInfo;

typedef struct SemaOpts {
    const char **incdirs; uint32_t nincdirs; const char *std_dir; const char *out_dir;
    const char *cache_root; const char *build_dir; bool no_cache, no_write_iface;
    const char *root_dir;              /* canonical project root for module rel paths */
    const char *cc; const char **cflags; uint32_t ncflags;
    const char **defs; uint32_t ndefs; const char **undefs; uint32_t nundefs;
    const char **embed_allow; uint32_t nembed_allow; uint64_t embed_max;
    uint64_t fuel; bool no_rebuild, force, test_mode, trace_io, json;
    uint32_t ct_eval_depth; uint64_t ct_nodes;   /* meta.parse/meta.eval limits (0 = default) */
    int stop_after;
    struct TargetCfg *tcfg;
    const struct CcInfo *cc_info;
    const struct SemaPlugin *plugins; uint32_t nplugins;
} SemaOpts;

typedef struct SemaPlugin { const char *name; void (*install)(Sema *); } SemaPlugin;

typedef struct SemaHooks {
    int  (*eval_when)(Sema *, const Node *when, HirScope *scope, uint32_t seq, bool *take);
    int  (*expand)(Sema *, struct Expansion *x);
    int  (*eval_const)(Sema *, HirDef *cnst, const struct CtVal **out);
    int  (*eval_len)(Sema *, const HirExpr *, uint64_t *out);
    int  (*item_type)(Sema *, HirDef *);
    int  (*expr_width)(Sema *, const HirExpr *, int *bits, bool *sgn);
    void (*dump_hir)(Sema *, const HirUnit *, FILE *);
    void (*free_sema)(Sema *);
} SemaHooks;

typedef enum Need { NEED_DECLARED, NEED_SIG, NEED_BODY, NEED_VALUE, NEED_TYPE } Need;

struct HygEntry;

struct Sema {
    SemaOpts opts;
    Arena *arena;
    Interner *in;
    SrcMap *map;
    Diags *diags;
    Ast *ast;
    SemaHooks hooks;
    HirUnit **units; uint32_t nunits, capunits;
    struct HygEntry *hyg; uint32_t nhyg, caphyg;
    struct Module **mods; uint32_t nmods, capmods;
    struct HirScope *prelude;
    struct HirScope *ct_defsite;    /* definition-site scope while an expansion result is built */
    struct Module *unit_stack[64]; uint32_t nunit_stack;
    /* Building a `const` initialiser: a `comptime fn` call whose value is not an
       expression is left for the compile-time evaluator instead of E605. */
    bool ct_const_init;
    /* Building an array-length expression. A `comptime fn` call there is left in the
       HIR instead of being expanded during the build: the length is a
       compile-time evaluation that belongs to type elaboration, where the
       items it names have their HIR and a type demanded from it is either
       available or a genuine demand cycle (E606, spec/language.md §2.2). */
    bool in_array_len;
    /* One diagnostic per (code, position, text). The same syntax can be
       diagnosed on more than one path -- `meta.type_of`'s argument is built
       by the body build, again to take its type value, and again to check it,
       so one unresolved name reached sema_diag three times. Identity is
       exact (same code, same span, same formatted message), so a genuinely
       distinct second error is still reported. */
    struct SemaSeenDiag { unsigned code; FileId file; uint32_t off; char *msg; }
        *seen; uint32_t nseen, capseen;
    /* `@inline` records read from an imported interface (the
       callback `sci_read` dispatches gets no Module), waiting for
       `iface_inline_attach` to link them onto the export stubs. Owned by
       `iface_inline.c`, arena-allocated, NULL until a section is read. */
    struct IfaceInlineQ *iface_inline;
    /* `@sats` records read from an interface and not yet attached to
       a module (iface_sats.c: the `SatsQueue` behind this pointer). NULL
       until the first `@sats` section is read; `iface_sats_attach` drains it
       right after the interface load. */
    void *iface_sats;
    /* Temporary cache root created lazily under --no-cache or read-only cache
       fallback; removed and freed in sema_free. */
    char *temp_cache_dir;
};

Ast   *sema_ast(Sema *);
Sema  *sema_new(const SemaOpts *);
void   sema_set_hooks(Sema *, const SemaHooks *);
void   sema_free(Sema *);
HirUnit *sema_load_main(Sema *, const char *path);
int    sema_check_unit(Sema *, HirUnit *);
int    demand(Sema *, HirDef *, Need, Pos at);
void   sema_diag(Sema *, Severity, unsigned code, Pos at, uint32_t hyg, const char *fmt, ...);
/* Attach one note per expansion frame to an already-emitted diagnostic:
   user <- macro1 <- macro2, each at its own call site. sema_diag calls this
   for a diagnostic that carries a hygiene id; the typer calls it for a node
   inside spliced code, whose diagnostics it raises without one. */
void   sema_note_chain(Sema *, DiagId, uint32_t hyg);

#endif
