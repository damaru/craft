#include "harness.h"
#include "base/diag_int.h"
#include "sema/prelude.h"
#include "sema/scope.h"
#include "sema/sema.h"

#include <string.h>

/* The C99 library table is a compiler-provided unit (Q73).  Load the prelude
   the way prelude_load does, find prelude/c99.craft, and check that a chosen set
   of entries carries the §13.2 Craft types.  It must not push any name into
   the prelude scope: the table only checks declarations and selects headers. */

static HirDef *tbl_item(Sema *s, Module *m, const char *name) {
    return scope_member(m->unit->scope, intern(s->in, name, strlen(name)));
}

/* A name type with no arguments: c_int, usize, f64, void, FILE. */
static bool is_name(Sema *s, const HirTy *t, const char *n) {
    return t && t->kind == HT_NAME && t->def && t->args.n == 0 &&
           strcmp(intern_str(s->in, t->def->name, NULL), n) == 0;
}

/* A word-prefix type such as ptr or const: hir_build_ty keeps the word in
   the prefix node because the operator is not recoverable otherwise. */
static bool is_word(Sema *s, const HirTy *t, const char *w) {
    return t && t->kind == HT_NAME && t->ast && t->ast->kind == NK_TY_PREFIX &&
           t->ast->name &&
           strcmp(intern_str(s->in, t->ast->name, NULL), w) == 0;
}

/* ptr T or ptr const T. */
static bool is_ptr_to(Sema *s, const HirTy *t, bool cst, const char *n) {
    if (!is_word(s, t, "ptr") || t->args.n != 1)
        return false;
    if (cst)
        return t->args.v[0]->kind == HT_CONST && is_name(s, t->args.v[0]->inner, n);
    return is_name(s, t->args.v[0], n);
}

enum TySpec { T_INT, T_USIZE, T_F64, T_VOID, T_PTR_VOID, T_PTR_FILE,
              T_PTR_CONST_CHAR, T_PTR_CHAR };

static bool match(Sema *s, const HirTy *t, enum TySpec k) {
    switch (k) {
    case T_INT:            return is_name(s, t, "c_int");
    case T_USIZE:          return is_name(s, t, "usize");
    case T_F64:            return is_name(s, t, "f64");
    case T_VOID:           return is_name(s, t, "void");
    case T_PTR_VOID:       return is_ptr_to(s, t, false, "void");
    case T_PTR_FILE:       return is_ptr_to(s, t, false, "FILE");
    case T_PTR_CONST_CHAR: return is_ptr_to(s, t, true, "c_char");
    case T_PTR_CHAR:       return is_ptr_to(s, t, false, "c_char");
    }
    return false;
}

static void want_fn(Sema *s, Module *m, const char *name, enum TySpec ret,
                    enum TySpec p0) {
    HirDef *d = tbl_item(s, m, name);

    CHECK(d != NULL);
    if (!d)
        return;
    CHECK_EQ_INT(d->kind, DK_FN);
    CHECK((d->flags & DF_UNSAFE) != 0);          /* every call is unsafe (§13.3) */
    CHECK((d->flags & DF_PUB) == 0);             /* table brings no name into scope */
    CHECK(match(s, d->as.fn.ret, ret));
    CHECK(d->as.fn.params.n >= 1);
    if (d->as.fn.params.n >= 1)
        CHECK(match(s, d->as.fn.params.v[0]->as.local.ty, p0));
}

int main(void) {
    Sema *s = sema_new(NULL);
    Module *m = NULL;

    if (prelude_load(s) == 0) {
        /* run outside the source tree: nothing to compare against */
        sema_free(s);
        TEST_MAIN_END()
    }
    for (uint32_t i = 0; i < s->nmods; i++)
        if (s->mods[i]->rel && strcmp(s->mods[i]->rel, "c99.craft") == 0)
            m = s->mods[i];
    CHECK(m != NULL);
    if (!m) {
        sema_free(s);
        TEST_MAIN_END()
    }
    CHECK(m->provided);
    CHECK(m->unit && m->unit->provided);

    /* No E116 (bodiless declaration outside a provided unit) and no E209
       (prelude-name clash); also no other error from this file. */
    for (size_t i = 0; i < s->diags->n; i++) {
        Diag *d = &s->diags->v[i];

        if (d->sev != SEV_ERROR || !m->unit || d->at.file != m->unit->file)
            continue;
        CHECK(d->code != 116);
        CHECK(d->code != 209);
        CHECK(0 && "c99.craft must check without errors");
    }

    /* <stdio.h>: printf's result and first parameter, FILE as opaque type. */
    want_fn(s, m, "printf", T_INT, T_PTR_CONST_CHAR);
    want_fn(s, m, "fprintf", T_INT, T_PTR_FILE);
    want_fn(s, m, "snprintf", T_INT, T_PTR_CHAR);
    want_fn(s, m, "fopen", T_PTR_FILE, T_PTR_CONST_CHAR);
    want_fn(s, m, "putchar", T_INT, T_INT);
    {
        HirDef *d = tbl_item(s, m, "FILE");

        CHECK(d != NULL);
        if (d) {
            CHECK_EQ_INT(d->kind, DK_FOREIGN_TYPE);
            CHECK((d->flags & DF_FOREIGN) != 0);
        }
    }

    /* <stdlib.h> / <string.h> pointer results and size_t. */
    want_fn(s, m, "malloc", T_PTR_VOID, T_USIZE);
    want_fn(s, m, "free", T_VOID, T_PTR_VOID);
    want_fn(s, m, "memset", T_PTR_VOID, T_PTR_VOID);
    want_fn(s, m, "strlen", T_USIZE, T_PTR_CONST_CHAR);
    want_fn(s, m, "strcmp", T_INT, T_PTR_CONST_CHAR);

    /* <math.h>: C double is f64 (§13.2). */
    want_fn(s, m, "sqrt", T_F64, T_F64);
    want_fn(s, m, "pow", T_F64, T_F64);

    /* <ctype.h>. */
    want_fn(s, m, "isdigit", T_INT, T_INT);
    want_fn(s, m, "toupper", T_INT, T_INT);

    /* Q73: the table brings no name into scope. */
    CHECK(scope_member(prelude_scope(s), intern(s->in, "printf", 6)) == NULL);

    sema_free(s);
    TEST_MAIN_END()
}
