#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "sema/prelude.h"
#include "sema/scope.h"
#include "sema/sema.h"

/* M2's wk_get creates a DK_NONE placeholder for a name the prelude does not
   declare.  Every WellKnown field must point at a real declaration, so a
   placeholder is an internal error that names the prelude gap instead of a
   silent zero that the typer would misread later. */
static HirDef *wk_decl(Sema *s, WkId id, const char *name) {
    HirDef *d = wk_get(s, id);

    if (!d || d->kind == DK_NONE) {
        sema_diag(s, SEV_ERROR, E_399, (Pos){ 0, 0 }, 0,
                  "internal error: missing prelude declaration '%s'", name);
        return NULL;
    }
    return d;
}

/* Requirements that have no WkId (M3's WellKnown names more than M2's table);
   they are plain prelude names. */
static HirDef *pre_decl(Sema *s, const char *name) {
    HirDef *d = scope_member(prelude_scope(s), intern(s->in, name, strlen(name)));

    if (!d || d->kind == DK_NONE) {
        sema_diag(s, SEV_ERROR, E_399, (Pos){ 0, 0 }, 0,
                  "internal error: missing prelude declaration '%s'", name);
        return NULL;
    }
    return d;
}

static Sym variant_sym(HirDef *v) {
    return v ? v->name : 0;
}

void prelude_wk_fill(Sema *s, WellKnown *wk) {
    HirDef *ok, *err, *some, *none;

    if (!wk)
        return;
    memset(wk, 0, sizeof *wk);
    if (!s)
        return;

    wk->option = wk_decl(s, WK_OPTION, "Option");
    wk->result = wk_decl(s, WK_RESULT, "Result");

    wk->req_copy = wk_decl(s, WK_COPY, "Copy");
    wk->req_zeroable = wk_decl(s, WK_ZEROABLE, "Zeroable");
    wk->req_integer = wk_decl(s, WK_INTEGER, "Integer");
    wk->req_drop = wk_decl(s, WK_DROP, "Drop");
    wk->req_errfrom = wk_decl(s, WK_ERRFROM, "ErrorFrom");
    wk->req_partial_eq = wk_decl(s, WK_PARTIALEQ, "PartialEq");
    wk->req_partial_ord = wk_decl(s, WK_PARTIALORD, "PartialOrd");
    wk->req_index = wk_decl(s, WK_INDEX, "Index");
    wk->req_index_ref = pre_decl(s, "IndexRef");
    wk->req_index_mut = wk_decl(s, WK_INDEXMUT, "IndexMut");
    wk->req_index_set = pre_decl(s, "IndexSet");
    wk->req_as_slice = wk_decl(s, WK_ASSLICE, "AsSlice");
    wk->req_as_slice_mut = pre_decl(s, "AsSliceMut");
    wk->req_as_str = pre_decl(s, "AsStr");
    wk->req_deref = wk_decl(s, WK_DEREF, "Deref");
    wk->req_deref_mut = wk_decl(s, WK_DEREFMUT, "DerefMut");
    wk->req_iterator = wk_decl(s, WK_ITERATOR, "Iterator");
    wk->req_into_iter = wk_decl(s, WK_INTOITER, "IntoIterator");

    some = wk_decl(s, WK_SOME, "Some");
    none = wk_decl(s, WK_NONE, "None");
    ok = wk_decl(s, WK_OK, "Ok");
    err = wk_decl(s, WK_ERR, "Err");
    wk->s_some = variant_sym(some);
    wk->s_none = variant_sym(none);
    wk->s_ok = variant_sym(ok);
    wk->s_err = variant_sym(err);
}
