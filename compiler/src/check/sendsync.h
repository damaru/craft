#ifndef SC_CHECK_SENDSYNC_H
#define SC_CHECK_SENDSYNC_H

/* Send/Sync rule engine (spec/concurrency.md §3; compiler/docs/sir.md
 * "Globals, GC and Send/Sync"). Private to the checker: the public entry
 * points are `sendsync_is_send`, `sendsync_is_sync`,
 * `check_register_gen_hooks` and `sendsync_run` in check.h.
 *
 * The structural table is `tab/sendsync.def`. An explicit `unsafe implement
 * Send`/`Sync` is honoured before the structural rule, both through the generics stage's
 * implementation table (for real `Type *` values) and through the TyView
 * `sat` callback (for hand-built SIR in unit tests). An ADT derives
 * `Send`/`Sync` from its fields when every field is `Send`/`Sync`; a
 * component of a row that is never `Send`/`Sync` (`ptr`, `gc`, `Rc`,
 * `RefCell` guards, `JmpBuf`, a GC-carrying aggregate) is a structural
 * opt-out. */

#include "base.h"
#include "sir/sir.h"
#include "sir/tyview.h"
#include "check/check.h"

/* Is T Send/Sync under the TyView TV? On failure *REASON (when non-NULL)
 * names the offending component with static text. */
bool ss_tv_is_send(const TyView *tv, SirTy t, const char **reason);
bool ss_tv_is_sync(const TyView *tv, SirTy t, const char **reason);

/* True when the head ADT of T is named NAME (the library spellings the
 * table classifies: Task, Cell, RefCell, Rc, Ref, RefMut, MutexGuard,
 * ReadGuard, WriteGuard, JmpBuf). */
bool ss_tv_head_is(const TyView *tv, SirTy t, const char *name);

/* Render T through TV->print into BUF (truncating, NUL-terminated). */
void ss_tv_format(const TyView *tv, SirTy t, char *buf, size_t cap);

/* The same question for a type in BODY (the body's TyView, or the real type
 * layer when the view is absent). *REASON names the failing component. */
bool ss_body_type_ok(CheckCx *cx, const SirBody *b, SirTy t, bool want_sync,
                     const char **reason);

/* True when the head ADT of T in BODY is named NAME. */
bool ss_body_head_is(CheckCx *cx, const SirBody *b, SirTy t, const char *name);

/* Format T in BODY into BUF. */
void ss_body_format_type(CheckCx *cx, const SirBody *b, SirTy t, char *buf,
                         size_t cap);

#endif /* SC_CHECK_SENDSYNC_H */
