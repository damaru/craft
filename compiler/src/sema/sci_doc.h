#ifndef SC_SEMA_SCI_DOC_H
#define SC_SEMA_SCI_DOC_H

/* Layout of a parsed `.crafti` interface.
 *
 * `interface.h` keeps `Sci` opaque; this header is the internal contract
 * shared by the reader (`sci_read.c`), the staleness rules (`stale.c`) and,
 * later, `exports.c`. All pointers live in the owning `Sema` arena and in
 * the interface document's own arena, which the reader makes part of it.
 *
 * A section the linked milestones do not know is not interpreted: its exact
 * bytes stay in `Sci.doc` (`sexp_section_at`/`raw`), so a writer can emit it
 * unchanged (Requirement 13). Known non-sema sections are dispatched through
 * the registry below. */

#include "base.h"
#include "cinclude.h"
#include "interface.h"
#include "sci_sections.h"
#include "sexp.h"

/* The interface format version this compiler understands. A `(sci N)` line
   with any other N makes the interface stale (Q189). */
#define SC_SCI_VERSION ((uint32_t)SCI_VERSION)

/* Why `sci_stale` found an interface stale (Requirement 12), in test order.
   The numbers are stable: build plans report them. */
enum { SW_NONE = 0, SW_SRC, SW_IMPORT, SW_CFG, SW_EMBED, SW_INCLUDE, SW_CINC,
       SW_MISSING, SW_VERSION };

typedef struct SciImport {
    const char *name;       /* import path as written */
    const char *root;       /* recorded search root: "file" | "include" | "std" */
    const char *rel;        /* recorded path relative to that root */
    const char *sci_path;   /* in-memory path of the imported interface, or NULL */
    char sci_hash[65];      /* recorded hash of that interface */
    bool quoted;            /* quoted or bare search form */
} SciImport;

typedef struct SciEmbed { const char *rel; int root_kind; uint64_t len; char sha[65]; } SciEmbed;

struct Sci {
    SexpDoc *doc;
    bool version_known;
    uint32_t version;
    char build_id[128];             /* recorded compiler build ID */
    const char *unit_rel;           /* the unit's display path */
    bool provided;                  /* a compiler-provided unit */
    char source_hash[65];           /* recorded hash of the unit's source */
    char config_hash[65];           /* recorded configuration hash */
    CfgKV *cfgkv; uint32_t ncfgkv;  /* recorded extra configuration keys */
    SciImport *imports; uint32_t nimports;
    SciEmbed *embeds; uint32_t nembeds;
    CincRec *cincs; uint32_t ncincs;
};

/* A registered additional section (decision). `name` is stored without
   the leading `@`; the registry accepts either spelling on registration. */
typedef struct IfaceKind {
    const char *name;
    IfaceWriteFn write;
    IfaceReadFn read;
} IfaceKind;

/* Whole-document rewrite (sema item 3b): regenerate the sections this
   compiler owns for `u`, then copy every other section of `prev` verbatim
   from its recorded raw text, so a rewrite never drops what a later
   milestone wrote. `prev` may be NULL (plain write). */
int               sci_write_doc(Sema *, const HirUnit *, const Sci *prev, FILE *);

size_t            iface_kind_count(void);
const IfaceKind  *iface_kind_at(size_t i);
const IfaceKind  *iface_kind_find(const char *name);

#endif
