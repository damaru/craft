#define _XOPEN_SOURCE 700
#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/diag_int.h"
#include "ct/ct.h"
#include "ct/value.h"
#include "driver/ccdrv.h"
#include "sema/cdecl.h"
#include "sema/cinclude.h"
#include "sema/cinclude_int.h"
#include "sema/prelude.h"
#include "sema/sema.h"
#include "sema/tcfg.h"

/* M2f f11 (+ f09/f10 driven end to end): cinclude_translate over the
   hand-written fixtures in tests/cinclude/inc.

   Q65/Q74: declarations become foreign HirDefs named as §13.3 says (a C
   typedef keeps its name, a tag becomes struct_X/union_X/enum_X, a complete
   aggregate whose members all map is transparent with fields, an incomplete or
   unmappable one is opaque, an enum is its compatible integer type with
   `const` enumerators).
   Q67: an object-like macro becomes a `const`: an integer constant expression
   with its C type, a string literal as str(static), a float macro as a float
   constant expression folded by ct_fold_float when used; the rest is in the
   untranslated list with its reason and header.
   Q86: a declaration whose name is a prelude name (`free`) is in
   skipped_prelude, not in defs.
   Q202: a C aggregate with a vector member is E402 and untranslated. */

static char g_incdir[4096];

static void fixture_dir(void) {
    const char *repo = getenv("CRAFT_REPO");

    if (repo && *repo)
        snprintf(g_incdir, sizeof g_incdir, "%s/compiler/tests/cinclude/inc", repo);
    else
        snprintf(g_incdir, sizeof g_incdir, "../tests/cinclude/inc");
}

static void free_cc(CcInfo *ci) {
    free(ci->path);
    free(ci->name);
    free(ci->version);
}

/* Translates one fixture header by its quoted path.  Returns 0 on success. */
static int translate(Sema *s, const SemaOpts *so, const char *file,
                     CincResult *cr, CIncUntrSet *us) {
    size_t n = strlen(g_incdir) + strlen(file) + 2;
    char *path = xmalloc(n);
    char *real;
    int rc;

    snprintf(path, n, "%s/%s", g_incdir, file);
    real = realpath(path, NULL);
    if (!real) {
        fprintf(stderr, "note: test_cinc_translate: %s not found\n", path);
        free(path);
        return 1;
    }
    memset(cr, 0, sizeof *cr);
    memset(us, 0, sizeof *us);
    rc = cinclude_translate_full(s, real, file, true, so, cr, us, (Pos){ 0, 0 });
    free(real);
    free(path);
    return rc;
}

static HirDef *def_named(Sema *s, const HirDefs *ds, const char *name) {
    Sym sym = intern(s->in, name, strlen(name));

    for (uint32_t i = 0; i < ds->n; i++)
        if (ds->v[i]->name == sym)
            return ds->v[i];
    return NULL;
}

static const CIncUntr *untr_named(Sema *s, const CIncUntrSet *us, const char *name) {
    Sym sym = intern(s->in, name, strlen(name));

    for (uint32_t i = 0; i < us->n; i++)
        if (us->v[i].name == sym)
            return &us->v[i];
    return NULL;
}

static const char *symname(Sema *s, Sym sym) {
    const char *n = intern_str(s->in, sym, NULL);

    return n ? n : "?";
}

static bool is_named(Sema *s, const HirTy *t, const char *name) {
    return t && t->kind == HT_NAME && t->def && t->args.n == 0 &&
           strcmp(symname(s, t->def->name), name) == 0;
}

static bool is_prim(Sema *s, const HirTy *t, const char *name) {
    return is_named(s, t, name) && t->def->kind == DK_PRIM &&
           (t->def->flags & DF_PRELUDE) != 0;
}

/* `ptr(T)` from cmap_types: an HT_NAME whose def is the ptr constructor and
   whose single argument is the pointee. */
static const HirTy *ptr_pointee(const HirTy *t) {
    if (!t || t->kind != HT_NAME || !t->def || !t->def->name)
        return NULL;
    if (t->args.n == 1)
        return t->args.v[0];
    return t->inner;
}

static bool is_ptr_to(Sema *s, const HirTy *t, const char *pointee) {
    const HirTy *in = ptr_pointee(t);

    return t && t->kind == HT_NAME && t->def && t->def->kind == DK_CTOR &&
           is_named(s, in, pointee);
}

static bool is_ptr_const_to(Sema *s, const HirTy *t, const char *pointee) {
    const HirTy *in = ptr_pointee(t);

    return t && t->kind == HT_NAME && t->def && t->def->kind == DK_CTOR &&
           in && in->kind == HT_CONST && is_named(s, in->inner, pointee);
}

static bool def_const_is(Sema *s, const HirDef *d, const char *prim, int64_t v) {
    return d && d->kind == DK_CONST && is_prim(s, d->as.cnst.ty, prim) &&
           d->as.cnst.cval && d->as.cnst.cval->k == CV_INT &&
           d->as.cnst.cval->as.i == v;
}

static bool diag_has(Sema *s, unsigned code, const char *needle) {
    for (size_t i = 0; i < s->diags->n; i++) {
        const Diag *dg = &s->diags->v[i];

        if (dg->code == code && dg->msg && strstr(dg->msg, needle) != NULL)
            return true;
    }
    return false;
}

static void test_basic(Sema *s, const SemaOpts *so) {
    CincResult cr;
    CIncUntrSet us;
    HirDef *d;

    if (translate(s, so, "basic.h", &cr, &us) != 0) {
        CHECK(0 && "basic.h did not translate");
        return;
    }
    d = def_named(s, &cr.defs, "my_int");
    CHECK(d && d->kind == DK_ALIAS && is_prim(s, d->as.alias.target, "c_int"));
    d = def_named(s, &cr.defs, "my_ulong");
    CHECK(d && d->kind == DK_ALIAS && is_prim(s, d->as.alias.target, "c_ulong"));
    d = def_named(s, &cr.defs, "my_int_alias");
    CHECK(d && d->kind == DK_ALIAS && is_named(s, d->as.alias.target, "my_int"));
    d = def_named(s, &cr.defs, "int4");
    CHECK(d && d->kind == DK_ALIAS && d->as.alias.target &&
          d->as.alias.target->kind == HT_ARRAY &&
          d->as.alias.target->len && d->as.alias.target->len->kind == HX_INT &&
          d->as.alias.target->len->lit.u.i.mag == 4 &&
          is_prim(s, d->as.alias.target->inner, "c_int"));
    d = def_named(s, &cr.defs, "cstr_t");
    CHECK(d && d->kind == DK_ALIAS && is_ptr_const_to(s, d->as.alias.target, "c_char"));

    /* A C function pointer maps to the Craft function-pointer type. */
    d = def_named(s, &cr.defs, "binop_fn");
    CHECK(d && d->kind == DK_ALIAS && d->as.alias.target &&
          d->as.alias.target->kind == HT_FN &&
          d->as.alias.target->args.n == 2 &&
          is_prim(s, d->as.alias.target->args.v[0], "f64") &&
          is_prim(s, d->as.alias.target->args.v[1], "f64") &&
          is_prim(s, d->as.alias.target->inner, "f64"));
    CHECK(untr_named(s, &us, "binop_fn") == NULL);

    /* `typedef struct Pair Pair;` with the tag incomplete: opaque. */
    d = def_named(s, &cr.defs, "Pair");
    CHECK(d && d->kind == DK_FOREIGN_TYPE);
    d = def_named(s, &cr.defs, "struct_Pair");
    CHECK(d && d->kind == DK_FOREIGN_TYPE);

    d = def_named(s, &cr.defs, "add");
    CHECK(d && d->kind == DK_FOREIGN_FN);
    if (d) {
        CHECK((d->flags & DF_FOREIGN) != 0);
        CHECK((d->flags & DF_CINCLUDE) != 0);
        CHECK((d->flags & DF_UNSAFE) != 0);
        CHECK(d->as.fn.cname && strcmp(d->as.fn.cname, "add") == 0);
        CHECK(d->as.fn.params.n == 2);
        CHECK(is_prim(s, d->as.fn.params.v[0]->as.local.ty, "c_int"));
        CHECK(is_prim(s, d->as.fn.params.v[1]->as.local.ty, "c_int"));
        CHECK(is_prim(s, d->as.fn.ret, "c_int"));
        CHECK(d->ast == NULL);         /* not variadic */
    }
    d = def_named(s, &cr.defs, "scale");
    CHECK(d && is_prim(s, d->as.fn.ret, "f64") &&
          is_prim(s, d->as.fn.params.v[0]->as.local.ty, "f64") &&
          is_prim(s, d->as.fn.params.v[1]->as.local.ty, "f32"));
    d = def_named(s, &cr.defs, "greet");
    CHECK(d && is_ptr_const_to(s, d->as.fn.ret, "c_char") &&
          is_ptr_const_to(s, d->as.fn.params.v[0]->as.local.ty, "c_char"));
    d = def_named(s, &cr.defs, "count");
    CHECK(d && d->as.fn.params.n == 2 &&
          is_ptr_to(s, d->as.fn.params.v[0]->as.local.ty, "c_int") &&
          is_prim(s, d->as.fn.params.v[1]->as.local.ty, "c_int"));

    /* the parallel published arrays agree with the reason list */
    CHECK(cr.nuntr == us.n);
    CHECK(cr.nuntr > 0 && cr.untranslated && cr.untranslated_hdr);
    CHECK(cr.macro_hash[0] != 0);
    CHECK(cr.cc_id && strstr(cr.cc_id, "family=") != NULL);
    cinc_untr_free(&us);
}

static void test_tags(Sema *s, const SemaOpts *so) {
    CincResult cr;
    CIncUntrSet us;
    HirDef *d;

    if (translate(s, so, "tags.h", &cr, &us) != 0) {
        CHECK(0 && "tags.h did not translate");
        return;
    }
    d = def_named(s, &cr.defs, "struct_Point");
    CHECK(d && d->kind == DK_STRUCT && d->as.agg.fields.n == 2);
    if (d) {
        CHECK(strcmp(symname(s, d->as.agg.fields.v[0]->name), "x") == 0);
        CHECK(is_prim(s, d->as.agg.fields.v[0]->as.field.ty, "c_int"));
        CHECK(strcmp(symname(s, d->as.agg.fields.v[1]->name), "y") == 0);
        CHECK(d->as.agg.members &&
              d->as.agg.members->n == 2);
    }
    d = def_named(s, &cr.defs, "Point");
    CHECK(d && d->kind == DK_ALIAS && is_named(s, d->as.alias.target, "struct_Point"));
    d = def_named(s, &cr.defs, "PointPtr");
    CHECK(d && d->kind == DK_ALIAS && is_ptr_to(s, d->as.alias.target, "struct_Point"));
    d = def_named(s, &cr.defs, "union_Value");
    CHECK(d && d->kind == DK_UNION && d->as.agg.fields.n == 2);
    if (d) {
        CHECK(is_prim(s, d->as.agg.fields.v[0]->as.field.ty, "c_int"));
        CHECK(is_prim(s, d->as.agg.fields.v[1]->as.field.ty, "f32"));
    }
    d = def_named(s, &cr.defs, "struct_Nested");
    CHECK(d && d->kind == DK_STRUCT && d->as.agg.fields.n == 2);
    if (d) {
        const HirTy *arr = d->as.agg.fields.v[1]->as.field.ty;

        CHECK(is_named(s, d->as.agg.fields.v[0]->as.field.ty, "struct_Point"));
        CHECK(arr && arr->kind == HT_ARRAY && arr->len &&
              arr->len->lit.u.i.mag == 2 &&
              is_named(s, arr->inner, "struct_Point"));
    }
    d = def_named(s, &cr.defs, "enum_Color");
    CHECK(d && d->kind == DK_ALIAS && is_prim(s, d->as.alias.target, "c_int"));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "COLOR_RED"), "c_int", 0));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "COLOR_GREEN"), "c_int", 3));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "COLOR_BLUE"), "c_int", 4));
    d = def_named(s, &cr.defs, "Color");
    CHECK(d && d->kind == DK_ALIAS && is_named(s, d->as.alias.target, "enum_Color"));
    d = def_named(s, &cr.defs, "struct_Rect");
    CHECK(d && d->kind == DK_STRUCT && d->as.agg.fields.n == 3);
    if (d) {
        CHECK(is_named(s, d->as.agg.fields.v[0]->as.field.ty, "enum_Color"));
        CHECK(is_prim(s, d->as.agg.fields.v[1]->as.field.ty, "c_ushort"));
        CHECK(is_prim(s, d->as.agg.fields.v[2]->as.field.ty, "c_ushort"));
    }
    d = def_named(s, &cr.defs, "struct_Fwd");
    CHECK(d && d->kind == DK_FOREIGN_TYPE);
    d = def_named(s, &cr.defs, "struct_UsesFwd");
    CHECK(d && d->kind == DK_STRUCT && d->as.agg.fields.n == 1 &&
          is_ptr_to(s, d->as.agg.fields.v[0]->as.field.ty, "struct_Fwd"));
    cinc_untr_free(&us);
}

static void test_opaque(Sema *s, const SemaOpts *so) {
    CincResult cr;
    CIncUntrSet us;
    HirDef *d;
    const CIncUntr *u;

    if (translate(s, so, "opaque.h", &cr, &us) != 0) {
        CHECK(0 && "opaque.h did not translate");
        return;
    }
    d = def_named(s, &cr.defs, "struct_Opaque");
    CHECK(d && d->kind == DK_FOREIGN_TYPE);
    d = def_named(s, &cr.defs, "Opaque");
    CHECK(d && d->kind == DK_FOREIGN_TYPE);
    d = def_named(s, &cr.defs, "OpaquePtr");
    CHECK(d && d->kind == DK_ALIAS && is_ptr_to(s, d->as.alias.target, "struct_Opaque"));
    d = def_named(s, &cr.defs, "opaque_new");
    CHECK(d && d->kind == DK_FOREIGN_FN &&
          is_ptr_to(s, d->as.fn.ret, "struct_Opaque"));
    d = def_named(s, &cr.defs, "opaque_free");
    CHECK(d && is_prim(s, d->as.fn.ret, "void") &&
          is_ptr_to(s, d->as.fn.params.v[0]->as.local.ty, "struct_Opaque"));
    CHECK(def_named(s, &cr.defs, "struct_Bits") &&
          def_named(s, &cr.defs, "struct_Bits")->kind == DK_FOREIGN_TYPE);
    CHECK(def_named(s, &cr.defs, "struct_Flex") &&
          def_named(s, &cr.defs, "struct_Flex")->kind == DK_FOREIGN_TYPE);
    CHECK(def_named(s, &cr.defs, "struct_Wide") &&
          def_named(s, &cr.defs, "struct_Wide")->kind == DK_FOREIGN_TYPE);

    u = untr_named(s, &us, "ld_t");
    CHECK(u && u->why && strstr(u->why, "untranslated") != NULL);
    u = untr_named(s, &us, "v4sf");
    CHECK(u && u->why);
    /* an unmodelled mode makes the reader refuse the typedef outright (a
       named CSK_UNKNOWN_TYPE skip), so no declaration reaches the translator */
    CHECK(untr_named(s, &us, "wide_t") == NULL);
    /* Q202: a struct with a vector member is untranslated with E402. */
    CHECK(def_named(s, &cr.defs, "struct_VecBox") == NULL);
    u = untr_named(s, &us, "struct_VecBox");
    CHECK(u != NULL);
    if (u) {
        CHECK(u->code == 402);
        CHECK(u->why && strstr(u->why, "vector") != NULL);
        CHECK(strcmp(u->hdr, "opaque.h") == 0);
    }
    CHECK(diag_has(s, 402, "VecBox"));
    cinc_untr_free(&us);
}

static void test_enums(Sema *s, const SemaOpts *so) {
    CincResult cr;
    CIncUntrSet us;
    HirDef *d;

    if (translate(s, so, "enums.h", &cr, &us) != 0) {
        CHECK(0 && "enums.h did not translate");
        return;
    }
    d = def_named(s, &cr.defs, "enum_Dir");
    CHECK(d && d->kind == DK_ALIAS && is_prim(s, d->as.alias.target, "c_int"));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "DIR_NONE"), "c_int", 0));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "DIR_UP"), "c_int", 1));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "DIR_DOWN"), "c_int", -1));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "BS_ALL"), "c_int", 7));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "BIG_MIN"), "c_int", -2147483647 - 1));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "BIG_MAX"), "c_int", 2147483647));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "ANON_A"), "c_int", 10));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "ANON_B"), "c_int", 11));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "FLAG_OFF"), "c_int", 5));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "FLAG_ON"), "c_int", 6));
    d = def_named(s, &cr.defs, "Flag");
    CHECK(d && d->kind == DK_ALIAS && is_prim(s, d->as.alias.target, "c_int"));
    cinc_untr_free(&us);
}

static void test_macros(Sema *s, const SemaOpts *so) {
    CincResult cr;
    CIncUntrSet us;
    HirDef *d;
    const CIncUntr *u;
    uint64_t bits = 0;
    const CtVal *v = NULL;

    if (translate(s, so, "macros.h", &cr, &us) != 0) {
        CHECK(0 && "macros.h did not translate");
        return;
    }
    CHECK(def_const_is(s, def_named(s, &cr.defs, "CINC_INT"), "c_int", 42));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "CINC_NEG"), "c_int", -7));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "CINC_HEX"), "c_ulong", 16));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "CINC_CHAR"), "c_int", 65));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "CINC_ENUM"), "c_int", 1));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "CINC_SUM"), "c_int", 7));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "CINC_MACRO_OF_MACRO"), "c_int", 43));
    CHECK(def_const_is(s, def_named(s, &cr.defs, "CINC_CAST"), "c_uint", 4294967295LL));

    d = def_named(s, &cr.defs, "CINC_STRING");
    CHECK(d && d->kind == DK_CONST && d->as.cnst.ty &&
          d->as.cnst.ty->kind == HT_NAME &&
          d->as.cnst.ty->def && strcmp(symname(s, d->as.cnst.ty->def->name), "str") == 0 &&
          d->as.cnst.ty->args.n == 1 &&
          d->as.cnst.ty->args.v[0]->kind == HT_LIFE &&
          d->as.cnst.ty->args.v[0]->def == NULL &&        /* str(static) */
          d->as.cnst.cval && d->as.cnst.cval->k == CV_STR &&
          d->as.cnst.cval->as.s.n == 5 &&
          memcmp(d->as.cnst.cval->as.s.p, "hello", 5) == 0);
    d = def_named(s, &cr.defs, "CINC_JOINED");
    CHECK(d && d->as.cnst.cval && d->as.cnst.cval->k == CV_STR &&
          d->as.cnst.cval->as.s.n == 2 &&
          memcmp(d->as.cnst.cval->as.s.p, "ab", 2) == 0);

    /* A float macro is a float constant expression, folded by ct_fold_float
       when the constant is used (Q119): no CtVal at translation, and
       ct_eval_const succeeds through fold_float. */
    d = def_named(s, &cr.defs, "CINC_FLOAT");
    CHECK(d && d->kind == DK_CONST && is_prim(s, d->as.cnst.ty, "f64") &&
          d->as.cnst.cval == NULL &&
          d->as.cnst.init && d->as.cnst.init->kind == HX_FLOAT);
    if (d) {
        CHECK(ct_fold_float(s, d->as.cnst.init, 64, &bits) == 0);
        CHECK(bits == 0x3ff8000000000000ULL);            /* 1.5 */
        CHECK(ct_eval_const(s, d, &v) == 0 && v == NULL);
        CHECK(d->state == DS_VALUE_DONE);
    }
    d = def_named(s, &cr.defs, "CINC_FLOAT32");
    CHECK(d && is_prim(s, d->as.cnst.ty, "f32") && d->as.cnst.cval == NULL &&
          d->as.cnst.init && d->as.cnst.init->kind == HX_FLOAT);
    if (d) {
        CHECK(ct_fold_float(s, d->as.cnst.init, 32, &bits) == 0);
        CHECK(bits == 0x3f000000ULL);                    /* 0.5f */
    }
    d = def_named(s, &cr.defs, "CINC_FLOAT_EXPR");
    CHECK(d && is_prim(s, d->as.cnst.ty, "f64") && d->as.cnst.cval == NULL &&
          d->as.cnst.init && d->as.cnst.init->kind == HX_BINARY);
    if (d) {
        CHECK(ct_fold_float(s, d->as.cnst.init, 64, &bits) == 0);
        CHECK(bits == 0x3fd0000000000000ULL);            /* 0.25 */
    }

    CHECK(def_named(s, &cr.defs, "CINC_EMPTY") == NULL);
    CHECK(def_named(s, &cr.defs, "CINC_FUNC") == NULL);
    CHECK(def_named(s, &cr.defs, "CINC_RUNTIME") == NULL);
    CHECK(def_named(s, &cr.defs, "CINC_LONG_DOUBLE") == NULL);
    CHECK(untr_named(s, &us, "CINC_FUNC") != NULL);
    u = untr_named(s, &us, "CINC_FUNC");
    CHECK(u && u->hdr && strcmp(u->hdr, "macros.h") == 0 &&
          u->why && strstr(u->why, "function-like") != NULL);
    u = untr_named(s, &us, "CINC_LONG_DOUBLE");
    CHECK(u && u->why && strstr(u->why, "long double") != NULL);
    u = untr_named(s, &us, "CINC_RUNTIME");
    CHECK(u && u->why);
    u = untr_named(s, &us, "CINC_EMPTY");
    CHECK(u && u->why);

    d = def_named(s, &cr.defs, "cinc_extern_var");
    CHECK(d && d->kind == DK_VAR && is_prim(s, d->as.cnst.ty, "c_int"));
    cinc_untr_free(&us);
}

static void test_funcs(Sema *s, const SemaOpts *so) {
    CincResult cr;
    CIncUntrSet us;
    HirDef *d;

    if (translate(s, so, "funcs.h", &cr, &us) != 0) {
        CHECK(0 && "funcs.h did not translate");
        return;
    }
    /* `size_t` has a Craft primitive of its own (usize); no declaration. */
    CHECK(def_named(s, &cr.defs, "size_t") == NULL);

    d = def_named(s, &cr.defs, "printf_like");
    CHECK(d && d->kind == DK_FOREIGN_FN && d->as.fn.params.n == 1 &&
          d->ast && (d->ast->flags & NF_VARIADIC));
    d = def_named(s, &cr.defs, "fill");
    CHECK(d && d->kind == DK_FOREIGN_FN && d->as.fn.params.n == 3 &&
          is_ptr_to(s, d->as.fn.params.v[0]->as.local.ty, "c_char") &&
          is_ptr_const_to(s, d->as.fn.params.v[1]->as.local.ty, "c_char") &&
          is_prim(s, d->as.fn.params.v[2]->as.local.ty, "usize") &&
          is_prim(s, d->as.fn.ret, "void"));
    d = def_named(s, &cr.defs, "sum4");
    CHECK(d && is_ptr_to(s, d->as.fn.params.v[0]->as.local.ty, "c_int"));
    d = def_named(s, &cr.defs, "register_t");
    CHECK(d && d->kind == DK_ALIAS && is_prim(s, d->as.alias.target, "c_long"));
    d = def_named(s, &cr.defs, "sc_ll_t");
    CHECK(d && d->kind == DK_ALIAS && is_prim(s, d->as.alias.target, "c_longlong"));
    d = def_named(s, &cr.defs, "cint_t");
    CHECK(d && d->kind == DK_ALIAS && is_prim(s, d->as.alias.target, "c_int"));
    d = def_named(s, &cr.defs, "mode_var");
    CHECK(d && d->kind == DK_VAR && is_prim(s, d->as.cnst.ty, "c_int"));
    d = def_named(s, &cr.defs, "twice");
    CHECK(d && d->kind == DK_FOREIGN_FN);           /* static inline: body skipped */

    d = def_named(s, &cr.defs, "apply");
    CHECK(d && d->kind == DK_FOREIGN_FN && d->as.fn.params.n == 3 &&
          d->as.fn.params.v[0]->as.local.ty &&
          d->as.fn.params.v[0]->as.local.ty->kind == HT_FN &&
          d->as.fn.params.v[0]->as.local.ty->args.n == 2 &&
          is_prim(s, d->as.fn.params.v[0]->as.local.ty->args.v[0], "c_int") &&
          is_prim(s, d->as.fn.params.v[0]->as.local.ty->args.v[1], "c_int") &&
          is_prim(s, d->as.fn.params.v[0]->as.local.ty->inner, "c_int"));
    CHECK(untr_named(s, &us, "apply") == NULL);

    /* Q86: a declaration whose name is a prelude name does not enter scope. */
    CHECK(def_named(s, &cr.defs, "free") == NULL);
    d = def_named(s, &cr.skipped_prelude, "free");
    CHECK(d && d->kind == DK_FOREIGN_FN);
    cinc_untr_free(&us);
}

static void test_preproc(Sema *s, const SemaOpts *so) {
    static const char *defs_on[] = { "CINC_WITH_EXTRA=1", "CINC_LEVEL=2" };
    SemaOpts on = *so;
    CincResult cr;
    CIncUntrSet us;
    HirDef *d;

    if (translate(s, so, "preproc.h", &cr, &us) != 0) {
        CHECK(0 && "preproc.h did not translate");
        return;
    }
    CHECK(def_named(s, &cr.defs, "cinc_plain") != NULL);
    CHECK(def_named(s, &cr.defs, "cinc_present") != NULL);
    CHECK(def_named(s, &cr.defs, "cinc_extra") == NULL);
    CHECK(def_named(s, &cr.defs, "cinc_high") == NULL);
    CHECK(def_const_is(s, def_named(s, &cr.defs, "CINC_DEFINED_BY_H"), "c_int", 7));
    /* included from basic.h: its declarations are translated, including the
       function-pointer typedef. */
    CHECK(def_named(s, &cr.defs, "my_int") != NULL);
    CHECK(def_named(s, &cr.defs, "add") != NULL);
    CHECK(def_named(s, &cr.defs, "binop_fn") != NULL);
    CHECK(untr_named(s, &us, "binop_fn") == NULL);
    cinc_untr_free(&us);

    on.defs = defs_on;
    on.ndefs = 2;
    if (translate(s, &on, "preproc.h", &cr, &us) != 0) {
        CHECK(0 && "preproc.h with -D did not translate");
        return;
    }
    CHECK(def_named(s, &cr.defs, "cinc_extra") != NULL);
    CHECK(def_named(s, &cr.defs, "cinc_high") != NULL);
    CHECK(def_named(s, &cr.defs, "cinc_plain") == NULL);
    d = def_named(s, &cr.defs, "cinc_extra");
    CHECK(d && d->kind == DK_FOREIGN_FN);
    cinc_untr_free(&us);
}

static void test_cb(Sema *s, const SemaOpts *so) {
    CincResult cr;
    CIncUntrSet us;
    HirDef *d, *tag;
    const HirDef *f;

    if (translate(s, so, "cinc_cb.h", &cr, &us) != 0) {
        CHECK(0 && "cinc_cb.h did not translate");
        return;
    }
    /* function-pointer typedef, including a variadic callback */
    d = def_named(s, &cr.defs, "cinc_event_cb");
    CHECK(d && d->kind == DK_ALIAS && d->as.alias.target &&
          d->as.alias.target->kind == HT_FN &&
          d->as.alias.target->args.n == 2 &&
          is_prim(s, d->as.alias.target->inner, "c_int"));
    CHECK(d && d->cname && strcmp(d->cname, "cinc_event_cb") == 0);
    d = def_named(s, &cr.defs, "cinc_log_cb");
    CHECK(d && d->kind == DK_ALIAS && d->as.alias.target &&
          d->as.alias.target->kind == HT_FN &&
          d->as.alias.target->variadic);
    /* typedef of an anonymous union keeps the typedef's exact C name */
    d = def_named(s, &cr.defs, "cinc_frame_union");
    CHECK(d && d->kind == DK_UNION && d->as.agg.fields.n == 2);
    CHECK(d && d->cname && strcmp(d->cname, "cinc_frame_union") == 0);
    CHECK(d && (d->as.agg.fields.v[0]->flags & DF_PUB) != 0);
    /* a named C struct keeps its C tag spelling in generated C */
    d = def_named(s, &cr.defs, "struct_cinc_callbacks");
    CHECK(d && d->kind == DK_STRUCT && d->as.agg.fields.n == 2);
    CHECK(d && d->cname && strcmp(d->cname, "struct cinc_callbacks") == 0);
    tag = def_named(s, &cr.defs, "struct_cinc_settings");
    CHECK(tag && tag->kind == DK_STRUCT &&
          tag->cname && strcmp(tag->cname, "struct cinc_settings") == 0);
    /* nested anonymous union field maps to a synthesized, public union */
    d = def_named(s, &cr.defs, "cinc_anon_holder");
    CHECK(d && d->kind == DK_STRUCT && d->as.agg.fields.n == 2);
    if (d && d->as.agg.fields.n == 2) {
        f = d->as.agg.fields.v[0];
        CHECK(f->as.field.ty && f->as.field.ty->kind == HT_NAME &&
              f->as.field.ty->def && f->as.field.ty->def->kind == DK_UNION &&
              f->as.field.ty->def->as.agg.fields.n == 2);
    }
    /* the forwarding function-like macro becomes a foreign function with the
       macro's parameters and the forwarded result */
    d = def_named(s, &cr.defs, "cinc_take");
    CHECK(d && d->kind == DK_FOREIGN_FN && d->as.fn.params.n == 2);
    CHECK(d && d->as.fn.cname && strcmp(d->as.fn.cname, "cinc_take") == 0);
    if (d && d->as.fn.params.n == 2) {
        CHECK(d->as.fn.params.v[0]->as.local.ty &&
              d->as.fn.params.v[0]->as.local.ty->kind == HT_NAME &&
              d->as.fn.params.v[0]->as.local.ty->def &&
              strcmp(symname(s, d->as.fn.params.v[0]->as.local.ty->def->name),
                     "cinc_event_cb") == 0);
        CHECK(is_prim(s, d->as.fn.params.v[1]->as.local.ty, "c_int"));
        CHECK(is_prim(s, d->as.fn.ret, "c_int"));
    }
    d = def_named(s, &cr.defs, "cinc_setting_default");
    CHECK(d && d->kind == DK_FOREIGN_FN && d->as.fn.params.n == 1);
    CHECK(untr_named(s, &us, "cinc_take") == NULL);
    CHECK(untr_named(s, &us, "cinc_setting_default") == NULL);
    cinc_untr_free(&us);
}

static void test_cinc_rec(Sema *s, const SemaOpts *so) {
    CincResult cr;
    CIncUntrSet us;
    CincRec rec;
    SemaOpts o = *so;
    const char *incs[1];
    size_t pn = strlen(g_incdir) + 9;
    char *path = xmalloc(pn);
    char *real;

    snprintf(path, pn, "%s/basic.h", g_incdir);
    real = realpath(path, NULL);
    free(path);
    if (!real)
        return;
    incs[0] = g_incdir;
    o.incdirs = incs;
    o.nincdirs = 1;
    if (translate(s, &o, "basic.h", &cr, &us) != 0) {
        free(real);
        return;
    }
    cinclude_fill_rec(s, &o, g_incdir, real, "basic.h", true, &cr, &rec);
    CHECK(rec.name && strcmp(rec.name, "basic.h") == 0);
    CHECK(rec.quoted);
    CHECK_EQ_INT(rec.root_kind, 0);                 /* the unit's own directory */
    CHECK(rec.rel && strcmp(rec.rel, "basic.h") == 0);
    CHECK_EQ_INT(strlen(rec.sha), 64);
    CHECK(rec.macros[0] != 0);
    CHECK(strcmp(rec.macros, cr.macro_hash) == 0);

    /* without the unit directory the header is found through -I */
    cinclude_fill_rec(s, &o, NULL, real, "basic.h", true, &cr, &rec);
    CHECK_EQ_INT(rec.root_kind, 1);
    CHECK(rec.rel && strcmp(rec.rel, "basic.h") == 0);
    free(real);
    cinc_untr_free(&us);
}

int main(void) {
    SemaOpts so;
    TargetCfg cfg;
    CcInfo ci;
    const char *cc = getenv("CC");
    Sema *s;

    fixture_dir();
    memset(&ci, 0, sizeof ci);
    if (!cc || !*cc)
        cc = "cc";
    if (!cc_probe(cc, &ci, NULL)) {
        fprintf(stderr, "note: test_cinc_translate skipped: no C compiler '%s'\n", cc);
        free_cc(&ci);
        TEST_MAIN_END()
    }
    memset(&so, 0, sizeof so);
    tcfg_host(&cfg);
    so.cc = cc;
    so.tcfg = &cfg;
    so.cc_info = (const struct CcInfo *)(const void *)&ci;
    so.cflags = (const char **)cfg.cflags;
    so.ncflags = cfg.ncflags;
    s = sema_new(&so);
    if (prelude_load(s) == 0) {
        fprintf(stderr, "note: test_cinc_translate skipped: prelude not found\n");
        sema_free(s);
        free_cc(&ci);
        TEST_MAIN_END()
    }

    test_basic(s, &so);
    test_tags(s, &so);
    test_opaque(s, &so);
    test_enums(s, &so);
    test_macros(s, &so);
    test_funcs(s, &so);
    test_preproc(s, &so);
    test_cb(s, &so);
    test_cinc_rec(s, &so);

    sema_free(s);
    free_cc(&ci);
    TEST_MAIN_END()
}
