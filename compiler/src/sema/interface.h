#ifndef SC_SEMA_INTERFACE_H
#define SC_SEMA_INTERFACE_H

#include "base.h"
#include "strbuf.h"
#include "hir.h"
#include "tcfg.h"

typedef struct SexpNode SexpNode;

typedef struct Sci Sci;
typedef struct Exports { HirScope *pub; HirDefs hidden; HirDefs ctclosure; HirScope *defscope; } Exports;
typedef struct StaleWhy { int reason; const char *what; } StaleWhy;

int      sci_write(Sema *, const HirUnit *, FILE *);
Sci     *sci_read(Sema *, const char *path, const char *text, size_t len);
Sci     *sci_read_into(Sema *, const char *path, const char *text, size_t len, Arena *doc_arena);
Exports *exports_from_sci(Sema *, Module *, const Sci *);
bool     sci_stale(Sema *, const Module *, const Sci *, StaleWhy *why);
int      ensure_current(Sema *, Module *, Pos at);
Sci     *iface_load(Sema *, const char *path);
Sci     *iface_load_into(Sema *, const char *path, Arena *doc_arena);
Sci     *iface_load_header(Sema *, const char *path);
char    *iface_path_for(const Sema *, const Module *);

typedef struct CfgKV { const char *k, *v; } CfgKV;
void     iface_config_hash(const TargetCfg *, const CfgKV *extra, uint32_t n, char out[65]);

typedef int  (*IfaceWriteFn)(Sema *, const HirUnit *, Sb *out);
typedef int  (*IfaceReadFn)(Sema *, Module *, const struct SexpNode *section);
int  iface_register_kind(const char *section, IfaceWriteFn, IfaceReadFn);

#endif
