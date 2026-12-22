#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "sema/prelude.h"
#include "sema/scope.h"
#include "sema/sema.h"

/* the resolver's wk_get creates a DK_NONE placeholder for a name the prelude does not
   declare. Every WellKnown field must point at a real declaration, so a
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

/* An enum variant is a member of its enum, not a name in the prelude scope;
   Some/None/Ok/Err are reached through the Option and Result declarations. */
static HirDef *variant_decl(Sema *s, const void *en, const char *name) {
    const HirDef *d = en;
    HirDef *v;

    if (!d || d->kind != DK_ENUM || !d->as.en.members)
        return NULL;
    v = scope_member(d->as.en.members, intern(s->in, name, strlen(name)));
    return v && v->kind == DK_VARIANT ? v : NULL;
}

/* Requirements that have no WkId (the type checker's WellKnown names more than the resolver's table);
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
    wk->req_errfrom = wk_decl(s, WK_ERRFROM, "ErrFrom");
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
    wk->req_into_iter = wk_decl(s, WK_INTOITER, "IntoIter");

    some = variant_decl(s, wk->option, "Some");
    none = variant_decl(s, wk->option, "None");
    ok = variant_decl(s, wk->result, "Ok");
    err = variant_decl(s, wk->result, "Err");
    wk->s_some = variant_sym(some);
    wk->s_none = variant_sym(none);
    wk->s_ok = variant_sym(ok);
    wk->s_err = variant_sym(err);
}
