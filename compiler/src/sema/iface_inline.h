#ifndef SC_SEMA_IFACE_INLINE_H
#define SC_SEMA_IFACE_INLINE_H

/* the `@inline` section of a `.crafti` interface (decisions language §2.1, rules.md C.5).

   The section writes the checked HIR body of every exported function an
   importer may instantiate or unfold:
     - every `pub` generic function and method (`as.fn.gen.params` or a
       `type` parameter among `as.fn.params` is non-empty);
     - every `pub` function or method that passes rules.md C.5.
   `comptime fn` bodies stay in `@decls` (`ctfn` records, sema), so they
   are not repeated here; generic aggregate declarations have no body.

   The section is registered with the resolver's section registry
   (`iface_register_kind("@inline", iface_inline_write, iface_inline_read)`).
   Registration is idempotent so the generics plugin install can call it once per
   session and a test may call it too. While the generics stage's import wiring is still a
   stub the pipeline registers the kind but no interface is written after the
   plugin install, so existing interfaces are byte-identical (the writer emits
   nothing when the unit has no eligible body).

   RECORD GRAMMAR (canonical one-line s-expressions):
     SECTION:= (@inline RECORD...)
     RECORD:= (fn "REL" NAME (body BODY))
              | (method "REL" NAME [(self NAME)] (body BODY))
     REL is the defining unit's display path (`sci_module_rel`).

   BODY, expressions, statements, patterns and DEF references follow the
   HIR s-expression forms documented at the top of `iface_inline.c`; types
   and const terms reuse the resolver's `sci_ty.c` forms. A reader materialises each
   BODY into HIR in the Sema arena. Because `sci_read` dispatches registered
   sections before `exports_from_sci` builds the module's stubs (and passes
   Module = NULL), the read callback parses/validates the section and queues
   it; `iface_inline_attach` (or a direct read with a Module that already
   has `exp`) links the bodies onto the exported `HirDef.as.fn.body` before
   the importing unit is type-checked. the generics stage's import path calls
   `iface_inline_attach(s, m)` right after `exports_from_sci` for each import,
   and lower reads the resulting `HirDef.as.fn.body`. */

#include "base.h"
#include "hir.h"
#include "sexp.h"
#include "strbuf.h"

/* Register `@inline` with the resolver's section registry; 0 on success (also when
   already registered by this translation unit), -1 when the registry
   rejected the name. */
int iface_inline_register(void);

/* The registry callbacks (`IfaceWriteFn` / `IfaceReadFn`). */
int iface_inline_write(Sema *, const HirUnit *, Sb *out);
int iface_inline_read(Sema *, Module *, const SexpNode *section);

/* Link bodies read from `m`'s interface onto the export stubs of `m`
   (`exports_from_sci` must have run). Returns how many bodies were attached;
   a malformed stored body leaves that function without a body. Idempotent. */
uint32_t iface_inline_attach(Sema *, Module *);

/* The body recorded for exported function `name` of `m`, or NULL. Attaches
   pending bodies first. */
HirBlock *iface_inline_body(Sema *, Module *, Sym name);

/* Public imported pragma(inline) functions with an attached interface body. */
const struct HirDef **iface_inline_imported(Sema *, const struct HirUnit *, uint32_t *out_n);

/* True when `d` is one of the functions the `@inline` section records: a
   `pub` non-foreign function/method with a body that is either generic or
   C.5-admissible (rules.md C.5). */
bool iface_inline_exported(Sema *, const HirDef *d);

#endif
