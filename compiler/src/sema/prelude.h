#ifndef SC_SEMA_PRELUDE_H
#define SC_SEMA_PRELUDE_H

#include "hir.h"

HirScope *prelude_scope(Sema *);
/* Q204 reserved-name classes. */
typedef enum ReservedClass { RS_NONE, RS_ALWAYS, RS_TYPEPOS, RS_PRAGMA } ReservedClass;
ReservedClass prelude_reserved(Sema *, Sym);
bool prelude_is_reserved(Sema *, Sym);
HirDef *prelude_prim(Sema *, Sym);
int  prelude_load(Sema *);
/* SHA-256 of the toolchain prelude/laws.craft (64 hex chars, or 64 '0's when
   unavailable).  Shared by interface writing and proof metadata so every
   unit records the same prelude identity, including interface rebuilds. */
bool prelude_sha256(Sema *, char out[65]);


typedef enum WkId { WK_OPTION, WK_SOME, WK_NONE, WK_RESULT, WK_OK, WK_ERR, WK_ERRFROM, WK_COPY, WK_ZEROABLE, WK_DROP,
                    WK_PARTIALEQ, WK_EQ, WK_PARTIALORD, WK_ORD, WK_ITERATOR, WK_INTOITER, WK_INDEX, WK_INDEXMUT,
                    WK_DEREF, WK_DEREFMUT, WK_ASSLICE, WK_INTEGER, WK_SEND, WK_SYNC, WK_TASK, WK_CANCELLED,
                    WK_COUNT } WkId;
HirDef *wk_get(Sema *, WkId);

#endif
