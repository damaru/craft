/* cinctool — drive the C declaration reader (src/sema/cdecl.h) from a shell
   (plan f00 and f20).

   usage: cinctool FILE.h [-I dir]... [-D name[=v]]... [-U name]...
                  [--cc prog] [--names=a,b] [--json] [--text] [--no-macros]

   FILE.h may be written <stdio.h> for the system search path, dir/x.h or x.h
   for a quoted include searched in its own directory first.

   The header is preprocessed through cinc_pp.c (which goes through M6's
   cc_run), lexed by cdecl_lex.c, parsed into declarations by cdecl_parse_*,
   its enumerator and array-bound expressions evaluated by cdecl_ice.c, its
   types sized by cdecl_types.c and mapped to HirTy by cmap_types.c.

   Every reader refusal is reported: the parse's CSkip list (with the kind and
   the reason the reader recorded) and a declaration the mapping refuses are
   both printed, never dropped.  Exit status is 0 when the header was read, 1
   when a reader limit truncated the parse, and 2 for a usage or preprocessor
   failure.

   Output, one line per declaration, skip and macro:

     decl kind=func name=malloc c="void *(size_t)" map=type \
          craft="(usize) -> ptr(void)" file=/usr/include/stdlib.h line=...
     decl kind=enum name=E map=type craft="enum_E" layout=size=4,align=4,complete=yes
     decl kind=enumconst name=EOF value=-1
     skip kind=recovered name= why="a declarator did not parse" file= line=0
     macro name=EOF c="-1" map=ice value=-1

   `--names=a,b` keeps only the declarations, skips and macros of those names;
   `--json` prints each record as one JSON object instead; `--text` dumps the
   preprocessed declaration text first; `--no-macros` reads declarations only,
   without the macro dump, the macro probe or the `#define` records.

   `c` is the C spelling of the declared type, reconstructed from the reader's
   own CType tree (so a spelling this tool prints wrongly is visible against
   gcc); `map` is cmap_ctype's verdict: type / opaque / untranslatable, with
   `why` the reason cmap_ctype gave; `layout` is cdecl_types.c's size, align
   and completeness (or `layout=none` with the reason when the reader has no
   layout for the type).  A `macro` record carries the -dM replacement list in
   `c` and, when the fully expanded body is an integer constant expression
   (Q67), its value; every refusal says why.

   The translated view.  After the reader records the tool runs the real
   translator, cinclude_translate (src/sema/cinclude.c), over the same header
   and prints what it produces:

     xlate kind=fn name=printf craft="(fmt: ptr const c_char, ...) -> c_int" cname=printf
     xlate kind=struct name=struct_Point craft="struct_Point" fields="x: c_int, y: c_int"
     xlate kind=type name=struct_Opaque craft="struct_Opaque"
     xlate kind=alias name=my_int craft="c_int"
     xlate kind=const name=EOF craft="c_int" value=-1
     (a float macro const also prints value=<float>, folded via ct_fold_float)
     prelude-skip kind=fn name=free craft="(p: ptr void) -> void"
     untranslated kind=macro name=MAX hdr=macros.h why="a function-like macro is not translated (Q67)"

   `xlate` is a HirDef cinclude_translate produces (the Craft name is `name`,
   `craft` its signature or type, `fields` a transparent aggregate's fields);
   `prelude-skip` is a declaration whose name the prelude reserves (Q86), kept
   out of the unqualified imports; `untranslated` is a declaration or macro Q67
   or Q74 refuses, with the header and the reason, and `code=402` for the E402
   of a vector aggregate (Q202).  Diagnostics the translator raised are printed
   to stderr.  `--no-macros` keeps macro constants and macro refusals out of
   the translated view as well.

   A summary line goes to stderr: the counts per declaration kind, the mapping
   verdicts, the skip count, the macro count, the translated view's counts,
   whether the reader truncated the parse, and the wall-clock time. */

#define _XOPEN_SOURCE 700
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "base.h"
#include "base/diag_int.h"
#include "base/json.h"
#include "base/strbuf.h"
#include "ct/value.h"
#include "ct/ct.h"
/* ct_const_float_bits defined in src/ct/ct_consts.c (no public header). */
int ct_const_float_bits(Sema *, const HirDef *);
#include "sema/cdecl.h"
#include "sema/cinclude.h"
#include "sema/cinclude_int.h"
#include "sema/hir.h"
#include "sema/prelude.h"
#include "sema/sema.h"
#include "sema/tcfg.h"

/* The interner the C spelling printer needs to name typedefs and tags. */
static Interner *g_in;

/* --------------------------------------------------------- C spelling */

static void dcl_print(Sb *out, const CType *t, const char *name);

static const char *sym_str(Sym s) {
    if (!s || !g_in)
        return "";
    return intern_str(g_in, s, NULL);
}

static void put_quals(Sb *b, CQual q) {
    if (q.c_const)
        sb_puts(b, "const ");
    if (q.c_volatile)
        sb_puts(b, "volatile ");
    if (q.c_restrict)
        sb_puts(b, "restrict ");
}

static void tag_name(Sb *b, const CTag *tag, const char *kw) {
    sb_puts(b, kw);
    sb_putc(b, ' ');
    if (tag && tag->name)
        sb_puts(b, sym_str(tag->name));
    else
        sb_puts(b, "<anon>");
}

/* The base-type spelling of t, without any declarator. */
static void base_str(Sb *b, const CType *t) {
    put_quals(b, t->q);
    switch (t->kind) {
    case CTY_VOID: sb_puts(b, "void"); break;
    case CTY_BOOL: sb_puts(b, "_Bool"); break;
    case CTY_CHAR: sb_puts(b, "char"); break;
    case CTY_SCHAR: sb_puts(b, "signed char"); break;
    case CTY_UCHAR: sb_puts(b, "unsigned char"); break;
    case CTY_SHORT: sb_puts(b, "short"); break;
    case CTY_USHORT: sb_puts(b, "unsigned short"); break;
    case CTY_INT: sb_puts(b, "int"); break;
    case CTY_UINT: sb_puts(b, "unsigned int"); break;
    case CTY_LONG: sb_puts(b, "long"); break;
    case CTY_ULONG: sb_puts(b, "unsigned long"); break;
    case CTY_LONGLONG: sb_puts(b, "long long"); break;
    case CTY_ULONGLONG: sb_puts(b, "unsigned long long"); break;
    case CTY_FLOAT: sb_puts(b, "float"); break;
    case CTY_DOUBLE: sb_puts(b, "double"); break;
    case CTY_LDOUBLE: sb_puts(b, "long double"); break;
    case CTY_INT128: sb_puts(b, "__int128"); break;
    case CTY_STRUCT: tag_name(b, t->tag, "struct"); break;
    case CTY_UNION: tag_name(b, t->tag, "union"); break;
    case CTY_ENUM: tag_name(b, t->tag, "enum"); break;
    case CTY_TYPEDEF:
        if (t->name)
            sb_puts(b, sym_str(t->name));
        else
            sb_puts(b, "<typedef>");
        break;
    case CTY_VECTOR: sb_puts(b, "<vector>"); break;
    case CTY_ERROR: sb_puts(b, "<error>"); break;
    default: sb_puts(b, "<type>"); break;
    }
}

static void params_str(Sb *b, const CType *t) {
    sb_putc(b, '(');
    if (!t->has_proto) {
        /* `int f()`: no prototype.  Printing nothing keeps that meaning. */
    } else {
        for (uint32_t i = 0; i < t->nparams; i++) {
            if (i)
                sb_puts(b, ", ");
            dcl_print(b, t->params[i].ty, NULL);
        }
        if (t->variadic) {
            if (t->nparams)
                sb_puts(b, ", ");
            sb_puts(b, "...");
        }
    }
    sb_putc(b, ')');
}

static void array_bound_str(Sb *b, const CType *t) {
    if (t->flex) {
        /* `T f[]` */
    } else if (!t->len_unknown) {
        sb_printf(b, "%llu", (unsigned long long)t->nelem);
    } else if (t->len_toks && t->nlen_toks) {
        /* The bound is not an ICE this reader evaluates: print the tokens it
           read, so the reader's refusal is visible rather than a made-up 0. */
        for (uint32_t i = 0; i < t->nlen_toks; i++) {
            if (i && t->len_toks[i].kind != CTK_PUNCT && t->len_toks[i - 1].kind != CTK_PUNCT)
                sb_putc(b, ' ');
            sb_putn(b, t->len_toks[i].p, t->len_toks[i].n);
        }
    }
}

/* One declarator, printed inside out: `name` is what the surrounding layers
   have built so far ("" or NULL for an abstract declarator). */
static void dcl_print(Sb *out, const CType *t, const char *name) {
    Sb nm;
    int guard = 0;

    if (!t) {
        sb_puts(out, "<null>");
        return;
    }
    sb_init(&nm);
    sb_puts(&nm, name ? name : "");
    /* Walk the derived layers, growing the declarator text around the name. */
    while (t && guard++ < 256) {
        if (t->kind == CTY_PTR) {
            Sb n2;

            bool paren = t->of && (t->of->kind == CTY_ARRAY || t->of->kind == CTY_FUNC);

            const char *sep = "";

            sb_init(&n2);
            if (paren)
                sb_putc(&n2, '(');
            sb_putc(&n2, '*');
            if (t->q.c_const) { sb_puts(&n2, sep); sb_puts(&n2, "const"); sep = " "; }
            if (t->q.c_volatile) { sb_puts(&n2, sep); sb_puts(&n2, "volatile"); sep = " "; }
            if (t->q.c_restrict) { sb_puts(&n2, sep); sb_puts(&n2, "restrict"); sep = " "; }
            if (sb_len(&nm)) {
                if (*sep)
                    sb_putc(&n2, ' ');      /* `*const p`, but `*p` */
                sb_putn(&n2, sb_str(&nm), sb_len(&nm));
            }
            if (paren)
                sb_putc(&n2, ')');
            sb_free(&nm);
            nm = n2;
            t = t->of;
            continue;
        }
        if (t->kind == CTY_ARRAY) {
            Sb n2;

            sb_init(&n2);
            sb_putn(&n2, sb_str(&nm), sb_len(&nm));
            sb_putc(&n2, '[');
            array_bound_str(&n2, t);
            sb_putc(&n2, ']');
            sb_free(&nm);
            nm = n2;
            t = t->of;
            continue;
        }
        if (t->kind == CTY_FUNC) {
            Sb n2;

            sb_init(&n2);
            sb_putn(&n2, sb_str(&nm), sb_len(&nm));
            params_str(&n2, t);
            sb_free(&nm);
            nm = n2;
            t = t->of;
            continue;
        }
        break;
    }
    if (t) {
        Sb base;

        sb_init(&base);
        base_str(&base, t);
        sb_putn(out, sb_str(&base), sb_len(&base));
        if (sb_len(&nm)) {
            sb_putc(out, ' ');
            sb_putn(out, sb_str(&nm), sb_len(&nm));
        }
        sb_free(&base);
    } else {
        sb_puts(out, "<deep>");
    }
    sb_free(&nm);
}

/* The C spelling of one declaration.  A typedef declaration names the type on
   the left: `typedef int size_t`, not `size_t size_t`. */
static const char *decl_c_str(Sb *b, const CDecl *d) {
    const char *name = sym_str(d->name);

    sb_clear(b);
    switch (d->kind) {
    case CD_TYPEDEF: {
        CType *of = d->ty && d->ty->kind == CTY_TYPEDEF ? d->ty->of : d->ty;

        sb_puts(b, "typedef ");
        dcl_print(b, of, name);
        break;
    }
    case CD_FUNC:
    case CD_VAR:
        dcl_print(b, d->ty, name);
        break;
    case CD_TAG: {
        const char *kw = "struct";

        if (d->ty && d->ty->kind == CTY_UNION)
            kw = "union";
        else if (d->ty && d->ty->kind == CTY_ENUM)
            kw = "enum";
        tag_name(b, d->tag, kw);
        break;
    }
    case CD_ENUM_CONST:
        sb_puts(b, "enum constant");
        break;
    default:
        sb_puts(b, "");
        break;
    }
    return sb_str(b);
}

/* --------------------------------------------------------- output records */

typedef struct Rec {
    const char *rec;        /* "decl" | "skip" | "macro" */
    const char *kind;       /* decl kind, skip kind, "macro" */
    const char *name;
    const char *c;
    const char *map;        /* type | opaque | untranslatable | ice | none */
    const char *craft;
    const char *why;
    bool has_layout;
    uint32_t size, align;
    const char *layout_why;    /* set when the reader has no layout for the type */
    bool complete;
    bool has_value, value_ok;
    int64_t value;
    bool vec;
    bool has_underlying;
    const char *underlying;
    const char *file;
    uint32_t line;
} Rec;

static bool plain(const char *s) {
    if (!s || !*s)
        return false;
    for (; *s; s++)
        if (*s == ' ' || *s == '\t' || *s == '"' || *s == '=' || *s == '\\' || *s == '\n')
            return false;
    return true;
}

static void kv(FILE *out, const char *k, const char *v, bool force_quote) {
    if (!v)
        return;
    if (!force_quote && plain(v)) {
        fprintf(out, " %s=%s", k, v);
        return;
    }
    fprintf(out, " %s=\"", k);
    json_escape(out, v);
    fputc('"', out);
}

static void rec_print_human(FILE *out, const Rec *r) {
    fprintf(out, "%s", r->rec);
    kv(out, "kind", r->kind, false);
    kv(out, "name", r->name, false);
    kv(out, "c", r->c, true);
    kv(out, "map", r->map, false);
    kv(out, "craft", r->craft, true);
    kv(out, "why", r->why, true);
    if (r->has_layout) {
        fprintf(out, " layout=size=%u,align=%u,complete=%s", r->size, r->align,
                r->complete ? "yes" : "no");
    } else if (r->layout_why) {
        fputs(" layout=none", out);
        kv(out, "layout_why", r->layout_why, true);
    }
    if (r->has_underlying)
        kv(out, "underlying", r->underlying, false);
    if (r->vec)
        fprintf(out, " vec=yes");
    if (r->has_value) {
        if (r->value_ok)
            fprintf(out, " value=%lld", (long long)r->value);
        else
            fprintf(out, " value=none");
    }
    if (r->file && *r->file) {
        kv(out, "file", r->file, false);
        fprintf(out, " line=%u", r->line);
    }
    fputc('\n', out);
}

static void jfield_bool(FILE *out, const char *k, bool v) {
    fprintf(out, ",\"%s\":%s", k, v ? "true" : "false");
}

static void jfield_str(FILE *out, const char *k, const char *v) {
    if (!v)
        return;
    fprintf(out, ",\"%s\":", k);
    json_str(out, v);
}

static void rec_print_json(FILE *out, const Rec *r) {
    fputc('{', out);
    fprintf(out, "\"rec\":");
    json_str(out, r->rec);
    jfield_str(out, "kind", r->kind);
    jfield_str(out, "name", r->name ? r->name : "");
    jfield_str(out, "c", r->c);
    jfield_str(out, "map", r->map);
    jfield_str(out, "craft", r->craft ? r->craft : "");
    jfield_str(out, "why", r->why);
    if (r->has_layout) {
        fprintf(out, ",\"size\":%u,\"align\":%u", r->size, r->align);
        jfield_bool(out, "complete", r->complete);
    }
    jfield_str(out, "layout_why", r->layout_why);
    jfield_str(out, "underlying", r->underlying);
    if (r->vec)
        jfield_bool(out, "vec", true);
    if (r->has_value) {
        if (r->value_ok)
            fprintf(out, ",\"value\":%lld", (long long)r->value);
        else
            fprintf(out, ",\"value\":null");
    }
    jfield_str(out, "file", r->file ? r->file : "");
    if (r->file && *r->file)
        fprintf(out, ",\"line\":%u", r->line);
    fputs("}\n", out);
}

/* ------------------------------------------------------------- the run */

static bool g_json;

static void rec_emit(const Rec *r) {
    if (g_json)
        rec_print_json(stdout, r);
    else
        rec_print_human(stdout, r);
}

typedef struct Counts {
    uint32_t decls, shown;
    uint32_t nvar, nfunc, ntypedef, ntag, nenumconst, nstatic, nskipped;
    uint32_t mapped, opaque, untrans;
    uint32_t layout_ok, layout_fail;
    uint32_t skips, skips_shown;
    uint32_t macros, macro_ice, macro_skip;
    uint32_t xlate, xshown, xprelude, xuntr;
    bool truncated;
} Counts;

static const char *cskip_name(CSkipKind k) {
    switch (k) {
    case CSK_NONE: return "none";
    case CSK_UNKNOWN_TYPE: return "unknown-type";
    case CSK_ATTRIBUTE: return "attribute";
    case CSK_BODY: return "body";
    case CSK_ASM: return "asm";
    case CSK_STATIC_ASSERT: return "static-assert";
    case CSK_VECTOR: return "vector";
    case CSK_RECOVERED: return "recovered";
    case CSK_LIMIT: return "limit";
    case CSK_OTHER: return "other";
    }
    return "other";
}

/* The mapping environment: a named tag or typedef gets a DK_FOREIGN_TYPE the
   way cmap_decls.c will name it, so cmap_ctype reports the §13.3 name
   (struct_X, union_X, enum_X, or the C typedef name itself, Q74) instead of
   "opaque: no declaration was made". */
typedef struct MapCtx {
    Sema *s;
    struct MapDef { char *name; HirDef *def; } *defs;
    uint32_t ndefs, capdefs;
} MapCtx;

static HirDef *map_decl_for(void *ctx, CType *t) {
    MapCtx *mc = ctx;
    Sb nb;
    const char *name;
    HirDef *d;
    Sym sym;

    if (!t)
        return NULL;
    sb_init(&nb);
    if ((t->kind == CTY_STRUCT || t->kind == CTY_UNION || t->kind == CTY_ENUM) &&
        t->tag && t->tag->name) {
        const char *kw = t->kind == CTY_STRUCT ? "struct_"
                         : t->kind == CTY_UNION ? "union_" : "enum_";
        sb_puts(&nb, kw);
        sb_puts(&nb, sym_str(t->tag->name));
    } else if (t->kind == CTY_TYPEDEF && t->name) {
        sb_puts(&nb, sym_str(t->name));
    } else {
        sb_free(&nb);
        return NULL;
    }
    name = sb_str(&nb);
    for (uint32_t i = 0; i < mc->ndefs; i++) {
        if (strcmp(mc->defs[i].name, name) == 0) {
            sb_free(&nb);
            return mc->defs[i].def;
        }
    }
    sym = intern(mc->s->in, name, strlen(name));
    d = hdef_new(mc->s, DK_FOREIGN_TYPE, sym, (Pos){ 0, 0 }, NULL);
    if (mc->ndefs == mc->capdefs) {
        mc->capdefs = mc->capdefs ? mc->capdefs * 2 : 32;
        mc->defs = xrealloc(mc->defs, mc->capdefs * sizeof *mc->defs);
    }
    mc->defs[mc->ndefs].name = xmalloc(strlen(name) + 1);
    strcpy(mc->defs[mc->ndefs].name, name);
    mc->defs[mc->ndefs].def = d;
    mc->ndefs++;
    sb_free(&nb);
    return d;
}

/* The Craft spelling of a mapped HirTy: names, applications, arrays with
   their length, pointers, const, function types and lifetimes.  (hty_str's
   diagnostic printer writes `[<len>]` for an array; the tool prints the
   length, so the walk is repeated here and used everywhere.) */
static const char *dname(Sema *s, const HirDef *d) {
    return (d && d->name) ? intern_str(s->in, d->name, NULL) : "?";
}

static void hty_sb(Sb *b, Sema *s, const HirTy *t) {
    if (!t) {
        sb_puts(b, "?");
        return;
    }
    switch (t->kind) {
    case HT_ERR: sb_puts(b, "<error>"); break;
    case HT_NAME:
        sb_puts(b, dname(s, t->def));
        if (t->args.n) {
            sb_putc(b, '(');
            for (uint32_t i = 0; i < t->args.n; i++) {
                if (i)
                    sb_puts(b, ", ");
                hty_sb(b, s, t->args.v[i]);
            }
            sb_putc(b, ')');
        }
        break;
    case HT_ARRAY:
        sb_putc(b, '[');
        if (t->len && t->len->kind == HX_INT)
            sb_printf(b, "%llu", (unsigned long long)t->len->lit.u.i.mag);
        else
            sb_putc(b, '?');
        sb_putc(b, ']');
        hty_sb(b, s, t->inner);
        break;
    case HT_SLICE: sb_puts(b, "[]"); hty_sb(b, s, t->inner); break;
    case HT_TUPLE:
        sb_putc(b, '(');
        for (uint32_t i = 0; i < t->args.n; i++) {
            if (i)
                sb_puts(b, ", ");
            hty_sb(b, s, t->args.v[i]);
        }
        sb_putc(b, ')');
        break;
    case HT_FN:
        sb_putc(b, '(');
        for (uint32_t i = 0; i < t->args.n; i++) {
            if (i)
                sb_puts(b, ", ");
            hty_sb(b, s, t->args.v[i]);
        }
        sb_puts(b, ") -> ");
        hty_sb(b, s, t->inner);
        break;
    case HT_RESULT:
        hty_sb(b, s, t->inner);
        sb_puts(b, " or ");
        hty_sb(b, s, t->inner2);
        break;
    case HT_CONST: sb_puts(b, "const "); hty_sb(b, s, t->inner); break;
    case HT_PARAM: sb_puts(b, dname(s, t->def)); break;
    case HT_LIFE: sb_puts(b, t->def ? dname(s, t->def) : "static"); break;
    case HT_HOLE: sb_puts(b, "_"); break;
    case HT_VALUE: sb_puts(b, "<value>"); break;
    case HT_TYPEOF: sb_puts(b, "typeof(...)"); break;
    case HT_REFINE: hty_sb(b, s, t->inner); break;
    case HT_PROP: sb_puts(b, "prop(...)"); break;
    }
}

/* How a CMapRes reads in the record. */
static const char *map_kind_str(CMapKind k) {
    switch (k) {
    case CMAP_TYPE: return "type";
    case CMAP_OPAQUE: return "opaque";
    case CMAP_UNTRANSLATABLE: return "untranslatable";
    }
    return "none";
}

static bool want_name(char **names, uint32_t nnames, const char *name) {
    if (!nnames)
        return true;
    for (uint32_t i = 0; i < nnames; i++)
        if (strcmp(names[i], name) == 0)
            return true;
    return false;
}
/* --names also matches a C tag given by its xlate spelling's suffix: the
   translated view spells the derived struct_X/union_X/enum_X name. */
static bool want_xname(char **names, uint32_t nnames, const char *name) {
    static const char *const pre[] = { "struct_", "union_", "enum_" };
    size_t i;

    if (want_name(names, nnames, name))
        return true;
    for (i = 0; i < sizeof pre / sizeof pre[0]; i++) {
        size_t n = strlen(pre[i]);

        if (strncmp(name, pre[i], n) == 0 &&
            want_name(names, nnames, name + n))
            return true;
    }
    return false;
}


/* ------------------------------------------------ the translated view */

typedef struct XRec {
    const char *kind, *name, *craft, *fields, *cname, *why, *hdr;
    bool has_value, value_quote;
    long long ival;
    const char *sval;
    bool has_fvalue;
    double fval;
    int fbits;
    unsigned code;
} XRec;

static void xrec_emit(const char *rec, const XRec *r) {
    if (g_json) {
        fputc('{', stdout);
        fputs("\"rec\":", stdout);
        json_str(stdout, rec);
        jfield_str(stdout, "kind", r->kind);
        jfield_str(stdout, "name", r->name);
        jfield_str(stdout, "craft", r->craft);
        jfield_str(stdout, "fields", r->fields);
        jfield_str(stdout, "cname", r->cname);
        jfield_str(stdout, "why", r->why);
        jfield_str(stdout, "hdr", r->hdr);
        if (r->has_value) {
            if (r->value_quote)
                jfield_str(stdout, "value", r->sval);
            else
                fprintf(stdout, ",\"value\":%lld", r->ival);
        }
        if (r->has_fvalue) {
            if (r->fbits == 32)
                fprintf(stdout, ",\"value\":%.9g", r->fval);
            else
                fprintf(stdout, ",\"value\":%.17g", r->fval);
        }
        if (r->code)
            fprintf(stdout, ",\"code\":%u", r->code);
        fputs("}\n", stdout);
        return;
    }
    fprintf(stdout, "%s", rec);
    kv(stdout, "kind", r->kind, false);
    kv(stdout, "name", r->name, false);
    kv(stdout, "craft", r->craft, true);
    kv(stdout, "fields", r->fields, true);
    kv(stdout, "cname", r->cname, false);
    kv(stdout, "why", r->why, true);
    kv(stdout, "hdr", r->hdr, false);
    if (r->has_value) {
        if (r->value_quote)
            kv(stdout, "value", r->sval, true);
        else
            fprintf(stdout, " value=%lld", r->ival);
    }
    if (r->has_fvalue) {
        if (r->fbits == 32)
            fprintf(stdout, " value=%.9g", r->fval);
        else
            fprintf(stdout, " value=%.17g", r->fval);
    }
    if (r->code)
        fprintf(stdout, " code=%u", r->code);
    fputc('\n', stdout);
}

static const char *xlate_kind(const HirDef *d) {
    switch (d->kind) {
    case DK_FOREIGN_FN: return "fn";
    case DK_STRUCT: return "struct";
    case DK_UNION: return "union";
    case DK_ALIAS: return "alias";
    case DK_FOREIGN_TYPE: return "type";
    case DK_CONST: return "const";
    case DK_VAR: return "var";
    default: return "def";
    }
}

static void xlate_sig(Sb *b, Sema *s, const HirDef *d) {
    sb_clear(b);
    switch (d->kind) {
    case DK_FOREIGN_FN: {
        const HirDefs *ps = &d->as.fn.params;

        sb_putc(b, '(');
        for (uint32_t i = 0; i < ps->n; i++) {
            const HirDef *p = ps->v[i];

            if (i)
                sb_puts(b, ", ");
            sb_puts(b, dname(s, p));
            sb_puts(b, ": ");
            hty_sb(b, s, p->as.local.ty);
        }
        if (d->ast && (d->ast->flags & NF_VARIADIC)) {
            if (ps->n)
                sb_puts(b, ", ");
            sb_puts(b, "...");
        }
        sb_puts(b, ") -> ");
        hty_sb(b, s, d->as.fn.ret);
        break;
    }
    case DK_ALIAS: hty_sb(b, s, d->as.alias.target); break;
    case DK_FOREIGN_TYPE: sb_puts(b, dname(s, d)); break;
    case DK_CONST:
    case DK_VAR: hty_sb(b, s, d->as.cnst.ty); break;
    default: sb_puts(b, dname(s, d)); break;
    }
}

static void xlate_fields(Sb *b, Sema *s, const HirDef *d) {
    sb_clear(b);
    if (d->kind != DK_STRUCT && d->kind != DK_UNION)
        return;
    for (uint32_t i = 0; i < d->as.agg.fields.n; i++) {
        const HirDef *f = d->as.agg.fields.v[i];

        if (i)
            sb_puts(b, ", ");
        sb_puts(b, dname(s, f));
        sb_puts(b, ": ");
        hty_sb(b, s, f->as.field.ty);
    }
}

static void xlate_def_emit(const char *rec, const HirDef *d, Sema *s) {
    Sb sig, fld;
    XRec x;

    memset(&x, 0, sizeof x);
    sb_init(&sig);
    sb_init(&fld);
    x.kind = xlate_kind(d);
    x.name = dname(s, d);
    xlate_sig(&sig, s, d);
    x.craft = sb_str(&sig);
    xlate_fields(&fld, s, d);
    if (sb_len(&fld))
        x.fields = sb_str(&fld);
    if (d->kind == DK_FOREIGN_FN)
        x.cname = d->as.fn.cname;
    if (d->kind == DK_CONST) {
        if (d->as.cnst.cval) {
            const CtVal *v = d->as.cnst.cval;

            if (v->k == CV_INT) {
                x.has_value = true;
                x.ival = (long long)v->as.i;
            } else if (v->k == CV_STR) {
                x.has_value = true;
                x.value_quote = true;
                x.sval = v->as.s.p;
            }
        } else {
            /* ISS-656: a float macro has no CtVal (Q119); fold it here so the
               translated view prints a checkable value. */
            int bits = ct_const_float_bits(s, d);

            if (bits != 0) {
                uint64_t ieee = 0;

                if (ct_fold_float(s, d->as.cnst.init, bits, &ieee) == 0) {
                    x.has_fvalue = true;
                    x.fbits = bits;
                    if (bits == 32) {
                        uint32_t u = (uint32_t)ieee;
                        float f;

                        memcpy(&f, &u, sizeof f);
                        x.fval = (double)f;
                    } else {
                        double dv;

                        memcpy(&dv, &ieee, sizeof dv);
                        x.fval = dv;
                    }
                }
            }
        }
    }
    xrec_emit(rec, &x);
    sb_free(&sig);
    sb_free(&fld);
}

static void xlate_untr_emit(const CIncUntr *u, Interner *in) {
    XRec x;

    memset(&x, 0, sizeof x);
    x.kind = u->kind;
    x.name = intern_str(in, u->name, NULL);
    x.hdr = u->hdr;
    x.why = u->why;
    x.code = u->code;
    xrec_emit("untranslated", &x);
}

static bool macro_named(const CMacroSet *set, Interner *in, const char *name) {
    if (!name)
        return false;
    for (uint32_t i = 0; i < set->n; i++) {
        const char *mn = intern_str(in, set->v[i].name, NULL);

        if (mn && strcmp(mn, name) == 0)
            return true;
    }
    return false;
}

static void usage(void) {
    fputs("usage: cinctool FILE.h [-I dir]... [-D name[=v]]... [-U name]...\n"
          "               [--cc prog] [--names=a,b] [--json] [--text] [--no-macros]\n"
          "       FILE.h may be written <stdio.h> for the system search path.\n",
          stderr);
}

/* A split header argument: `<h>` is an angle include, `dir/h` a quoted one
   searched in `dir` first, `h` a quoted one searched in the current
   directory first. */
static void split_header(const char *arg, char **header, const char **dir, bool *quoted,
                         char **keep_dir) {
    size_t n = strlen(arg);
    const char *slash;

    *keep_dir = NULL;
    *dir = NULL;
    if (n >= 2 && arg[0] == '<' && arg[n - 1] == '>') {
        *header = xmalloc(n - 1);
        memcpy(*header, arg + 1, n - 2);
        (*header)[n - 2] = 0;
        *quoted = false;
        return;
    }
    *quoted = true;
    slash = strrchr(arg, '/');
    if (slash) {
        size_t dn = (size_t)(slash - arg);

        *keep_dir = xmalloc(dn + 2);
        if (dn == 0) {
            strcpy(*keep_dir, "/");
        } else {
            memcpy(*keep_dir, arg, dn);
            (*keep_dir)[dn] = 0;
        }
        *dir = *keep_dir;
        *header = xmalloc(strlen(slash + 1) + 1);
        strcpy(*header, slash + 1);
        return;
    }
    *keep_dir = xmalloc(2);
    strcpy(*keep_dir, ".");
    *dir = *keep_dir;
    *header = xmalloc(n + 1);
    strcpy(*header, arg);
}

/* cinc_decls and cinc_probe write `#include "<header>"` into a temporary file
   in $TMPDIR and run the preprocessor on it.  A quoted include is searched
   relative to the including file first, so a bare basename would resolve
   against the temp directory, not against `dir`: a same-named file in /tmp
   silently wins and the tool reports the wrong header.  Name the file
   absolutely instead — `dir/header`, resolved by realpath, is unambiguous. */
static char *abs_header(const char *dir, const char *header) {
    size_t n = strlen(dir) + strlen(header) + 2;
    char *p = xmalloc(n);
    char *rp;

    snprintf(p, n, "%s/%s", dir, header);
    rp = realpath(p, NULL);
    free(p);
    return rp;
}

static uint64_t now_ms(void) {
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return 0;
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

int main(int argc, char **argv) {
    const char *file_arg = NULL;
    const char **incs, **defs, **undefs, **names;
    uint32_t ninc = 0, ndef = 0, nundef = 0, nnames = 0, capnames = 0;
    const char *cc = NULL;
    bool dump_text = false, no_macros = false;
    char *header = NULL, *keep_dir = NULL;
    const char *dir = NULL;
    bool quoted = true;
    Arena *ar;
    Sema *s;
    Interner *in;
    TargetCfg cfg;
    CPPOpts o;
    CPPResult r;
    char err[512];
    CPPStatus pst;
    CParse p;
    CUnit *u;
    CICEEnv env;
    MapCtx mc;
    CMapEnv menv;
    SemaOpts so;
    CincResult cr;
    CIncUntrSet uset;
    CMacroSet mset;
    bool have_mset = false;
    char *rec_name = NULL;
    Counts cnt;
    uint64_t t0;
    int rc = 0;

    memset(&cnt, 0, sizeof cnt);
    memset(&mc, 0, sizeof mc);
    memset(&cr, 0, sizeof cr);
    memset(&uset, 0, sizeof uset);
    memset(&mset, 0, sizeof mset);
    incs = xcalloc((size_t)argc, sizeof *incs);
    defs = xcalloc((size_t)argc, sizeof *defs);
    undefs = xcalloc((size_t)argc, sizeof *undefs);
    /* incs/defs/undefs take at most one slot per argv element, so argc slots
       are an upper bound.  A single --names=a,b holds any number of names,
       so its list grows with the tokens it yields, not with argc. */
    names = NULL;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];

        if (strcmp(a, "--json") == 0) {
            g_json = true;
        } else if (strcmp(a, "--text") == 0) {
            dump_text = true;
        } else if (strcmp(a, "--no-macros") == 0) {
            no_macros = true;
        } else if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            usage();
            rc = 0;
            goto out_args;
        } else if (strcmp(a, "-I") == 0) {
            if (++i >= argc) { usage(); rc = 2; goto out_args; }
            incs[ninc++] = argv[i];
        } else if (strncmp(a, "-I", 2) == 0) {
            incs[ninc++] = a + 2;
        } else if (strcmp(a, "-D") == 0) {
            if (++i >= argc) { usage(); rc = 2; goto out_args; }
            defs[ndef++] = argv[i];
        } else if (strncmp(a, "-D", 2) == 0) {
            defs[ndef++] = a + 2;
        } else if (strcmp(a, "-U") == 0) {
            if (++i >= argc) { usage(); rc = 2; goto out_args; }
            undefs[nundef++] = argv[i];
        } else if (strncmp(a, "-U", 2) == 0) {
            undefs[nundef++] = a + 2;
        } else if (strcmp(a, "--cc") == 0) {
            if (++i >= argc) { usage(); rc = 2; goto out_args; }
            cc = argv[i];
        } else if (strncmp(a, "--cc=", 5) == 0) {
            cc = a + 5;
        } else if (strncmp(a, "--names=", 8) == 0) {
            const char *q = a + 8;

            while (*q) {
                const char *end = strchr(q, ',');
                size_t len = end ? (size_t)(end - q) : strlen(q);

                if (len) {
                    char *copy = xmalloc(len + 1);

                    memcpy(copy, q, len);
                    copy[len] = 0;
                    if (nnames == capnames) {
                        capnames = capnames ? capnames * 2 : 8;
                        names = xrealloc(names, capnames * sizeof *names);
                    }
                    names[nnames++] = copy;
                }
                if (!end)
                    break;
                q = end + 1;
            }
        } else if (a[0] == '-' && a[1]) {
            fprintf(stderr, "cinctool: unknown option %s\n", a);
            usage();
            rc = 2;
            goto out_args;
        } else if (!file_arg) {
            file_arg = a;
        } else {
            fprintf(stderr, "cinctool: more than one header given: %s\n", a);
            usage();
            rc = 2;
            goto out_args;
        }
    }
    if (!file_arg) {
        usage();
        rc = 2;
        goto out_args;
    }
    if (!cc || !*cc) {
        const char *e = getenv("CC");

        cc = e && *e ? e : "cc";
    }
    split_header(file_arg, &header, &dir, &quoted, &keep_dir);
    rec_name = xmalloc(strlen(header) + 1);
    strcpy(rec_name, header);
    if (quoted && dir) {
        char *abs = abs_header(dir, header);

        if (abs) {
            free(header);
            header = abs;
            free(keep_dir);
            keep_dir = NULL;
            dir = NULL;
        }
    }

    t0 = now_ms();
    ar = arena_new();
    tcfg_host(&cfg);
    memset(&so, 0, sizeof so);
    so.cc = cc;
    so.incdirs = incs;
    so.nincdirs = ninc;
    so.defs = defs;
    so.ndefs = ndef;
    so.undefs = undefs;
    so.nundefs = nundef;
    so.tcfg = &cfg;
    so.cflags = (const char **)cfg.cflags;
    so.ncflags = cfg.ncflags;
    s = sema_new(&so);
    /* One interner for the parse and the mapping: cmap_types.c interns the C
       typedef and tag names in Sema's interner, so a Sym made in any other
       one names a different string. */
    in = s->in;
    g_in = in;

    /* 1. the preprocessor half (cinc_pp.c, through M6's cc_run). */
    memset(&o, 0, sizeof o);
    o.cc = cc;
    o.incdirs = incs;
    o.nincdirs = ninc;
    o.defs = defs;
    o.ndefs = ndef;
    o.undefs = undefs;
    o.nundefs = nundef;
    o.cflags = (const char **)cfg.cflags;
    o.ncflags = cfg.ncflags;
    memset(&r, 0, sizeof r);
    err[0] = 0;
    pst = cinc_decls(&o, header, quoted, dir, &r, err, sizeof err);
    if (pst != CPP_OK) {
        fprintf(stderr, "cinctool: %s: preprocessing failed: %s\n", file_arg,
                err[0] ? err : "no detail");
        rc = 2;
        goto out_full;
    }
    if (dump_text)
        fputs(r.text ? r.text : "", stdout);

    /* 2. lex and parse the declarations (cdecl_lex.c, cdecl_parse_*.c). */
    {
        uint32_t ntok = 0;
        const CTok *toks = clex_run(ar, r.text ? r.text : "", r.len, header, &ntok);

        u = cunit_new(ar);
        cparse_init(&p, ar, in, toks, ntok, u);
        cdecl_ice_env(&env, &p, &cfg, ar);
        p.ice = &env;
        cparse_run(&p);
    }
    cnt.truncated = u->truncated;
    if (u->truncated)
        rc = 1;

    /* 2b. every enum tag's compatible integer type (cdecl_types.c): the
       layout and the mapping of an enum read tag->underlying, and it is
       ctype_enum_underlying that fills it. */
    for (uint32_t i = 0; i < u->ntags; i++)
        if (u->tags[i] && u->tags[i]->kind == CTY_ENUM && u->tags[i]->complete)
            (void)ctype_enum_underlying(&p, &cfg, u->tags[i]);

    /* 3. the mapping environment. */
    mc.s = s;
    memset(&menv, 0, sizeof menv);
    menv.ctx = &mc;
    menv.decl_for = map_decl_for;

    /* 4. one record per declaration, in source order. */
    {
        Sb cbuf, sbuf;

        sb_init(&cbuf);
        sb_init(&sbuf);
        for (const CDecl *d = u->decls; d; d = d->next) {
            const char *nm = sym_str(d->name);
            Rec rec;
            CMapRes mr;
            CLayout lo = { 0, 0 };
            const char *lwhy = NULL;

            cnt.decls++;
            memset(&rec, 0, sizeof rec);
            rec.rec = "decl";
            rec.name = nm;
            rec.file = d->pos.file;
            rec.line = d->pos.line;

            switch (d->kind) {
            case CD_VAR: rec.kind = "var"; cnt.nvar++; break;
            case CD_FUNC: rec.kind = "func"; cnt.nfunc++; break;
            case CD_TYPEDEF: rec.kind = "typedef"; cnt.ntypedef++; break;
            case CD_TAG:
                rec.kind = d->ty && d->ty->kind == CTY_UNION ? "union"
                           : d->ty && d->ty->kind == CTY_ENUM ? "enum" : "struct";
                cnt.ntag++;
                break;
            case CD_ENUM_CONST: rec.kind = "enumconst"; cnt.nenumconst++; break;
            case CD_STATIC_ASSERT: rec.kind = "static-assert"; cnt.nstatic++; break;
            case CD_SKIPPED: rec.kind = "skipped"; cnt.nskipped++; break;
            }

            /* --names filters declarations by name. */
            if (!want_name((char **)names, nnames, nm ? nm : ""))
                continue;   /* counted as read in cnt.decls, not shown */
            cnt.shown++;
            rec.c = decl_c_str(&cbuf, d);

            if (d->kind == CD_ENUM_CONST) {
                rec.map = "ice";
                rec.has_value = true;
                rec.value_ok = d->enum_val_ok;
                rec.value = d->enum_val;
            } else if (d->kind == CD_STATIC_ASSERT || d->kind == CD_SKIPPED) {
                rec.map = "skipped";
                rec.why = d->skip.reason;
            } else if (d->kind == CD_FUNC && d->ty && d->ty->kind == CTY_FUNC) {
                /* A C function type itself has no Craft type (cmap_types.c);
                   its parameter and result types are what map.  Report the
                   function as mapped when every one of them maps. */
                CMapKind worst = CMAP_TYPE;
                const char *why = NULL;
                bool vec = false;

                sb_clear(&sbuf);
                sb_putc(&sbuf, '(');
                for (uint32_t i = 0; i < d->ty->nparams; i++) {
                    CMapRes pr = cmap_ctype(s, &cfg, d->ty->params[i].ty, &menv);

                    if (i)
                        sb_puts(&sbuf, ", ");
                    hty_sb(&sbuf, s, pr.ty);
                    if (pr.kind > worst || (pr.kind != CMAP_TYPE && !why)) {
                        if (pr.kind != CMAP_TYPE && !why)
                            why = pr.why;
                        if (pr.kind > worst)
                            worst = pr.kind;
                    }
                    if (pr.vec)
                        vec = true;
                }
                if (d->ty->variadic) {
                    if (d->ty->nparams)
                        sb_puts(&sbuf, ", ");
                    sb_puts(&sbuf, "...");
                }
                sb_puts(&sbuf, ") -> ");
                mr = cmap_ctype(s, &cfg, d->ty->of, &menv);
                hty_sb(&sbuf, s, mr.ty);
                if (mr.kind > worst)
                    worst = mr.kind;
                if (mr.kind != CMAP_TYPE && !why)
                    why = mr.why;
                if (mr.vec)
                    vec = true;
                rec.map = map_kind_str(worst);
                rec.craft = sb_str(&sbuf);
                rec.why = why;
                rec.vec = vec;
            } else if (d->ty) {
                mr = cmap_ctype(s, &cfg, d->ty, &menv);
                rec.map = map_kind_str(mr.kind);
                if (mr.ty) {
                    sb_clear(&sbuf);
                    hty_sb(&sbuf, s, mr.ty);
                    rec.craft = sb_str(&sbuf);
                }
                rec.why = mr.why;
                rec.vec = mr.vec;
                if (ctype_layout(&cfg, d->ty, &lo, &lwhy)) {
                    rec.has_layout = true;
                    rec.size = lo.size;
                    rec.align = lo.align;
                    rec.complete = ctype_complete(d->ty);
                } else {
                    rec.layout_why = lwhy ? lwhy : "no layout";
                }
                if (d->kind == CD_TAG && d->ty->tag && d->ty->tag->kind == CTY_ENUM) {
                    CTag *tag = d->ty->tag;
                    CType *ut = ctype_enum_underlying(&p, &cfg, tag);

                    if (ut) {
                        rec.has_underlying = true;
                        rec.underlying = cmap_prim_name(ut->kind);
                        if (!rec.underlying)
                            rec.underlying = "?";
                    }
                }
            }
            if (rec.map == NULL)
                rec.map = "none";

            if (rec.map && strcmp(rec.map, "type") == 0)
                cnt.mapped++;
            else if (rec.map && strcmp(rec.map, "opaque") == 0)
                cnt.opaque++;
            else if (rec.map && strcmp(rec.map, "untranslatable") == 0)
                cnt.untrans++;
            if (rec.has_layout)
                cnt.layout_ok++;
            else if (rec.layout_why)
                cnt.layout_fail++;
            rec_emit(&rec);
        }
        sb_free(&cbuf);
        sb_free(&sbuf);
    }

    /* 5. every refusal the parser recorded, in source order. */
    cnt.skips = u->nskips;
    for (uint32_t i = 0; i < u->nskips; i++) {
        const CSkip *sk = &u->skips[i];
        const char *nm = sym_str(sk->name);
        Rec rec;

        if (nnames && !want_name((char **)names, nnames, nm ? nm : ""))
            continue;
        cnt.skips_shown++;
        memset(&rec, 0, sizeof rec);
        rec.rec = "skip";
        rec.kind = cskip_name(sk->kind);
        rec.name = nm ? nm : "";
        rec.why = sk->reason;
        rec.file = sk->pos.file;
        rec.line = sk->pos.line;
        rec_emit(&rec);
    }

    /* 6. the header's own macros, and the ICE value Q67 asks for. */
    if (!no_macros) {
        CMacroSet set;

        memset(&set, 0, sizeof set);
        cinc_macros(r.dump, r.base_dump, in, &set);
        if (cinc_probe(&o, header, quoted, dir, &set, err, sizeof err) != CPP_OK) {
            fprintf(stderr, "cinctool: macro probe failed: %s\n", err[0] ? err : "no detail");
            /* keep going: the macros are still reported, without expansions */
            for (uint32_t i = 0; i < set.n; i++)
                free((char *)set.v[i].expanded), set.v[i].expanded = NULL;
        }
        for (uint32_t i = 0; i < set.n; i++) {
            const CMacro *m = &set.v[i];
            const char *nm = sym_str(m->name);
            Rec rec;

            cnt.macros++;
            if (!want_name((char **)names, nnames, nm ? nm : ""))
                continue;
            memset(&rec, 0, sizeof rec);
            rec.rec = "macro";
            rec.name = nm;
            rec.c = m->body;
            if (m->function_like) {
                rec.map = "skipped";
                rec.why = "a function-like macro is not translated (Q67)";
                cnt.macro_skip++;
            } else if (!m->expanded || !*m->expanded) {
                /* cinc_probe's full expansion is what Q67 decides an integer
                   or string macro on; without one there is no value to
                   report, and saying so is the point of the tool. */
                rec.map = "skipped";
                rec.why = "no full expansion from cinc_probe (the macro has none, "
                          "or the preprocessor run did not answer for it)";
                cnt.macro_skip++;
            } else {
                uint32_t nt = 0;
                const CTok *toks = clex_run(ar, m->expanded, strlen(m->expanded), header, &nt);
                int64_t v = 0;
                bool uns = false;
                CICEStatus st = cice_eval(toks, nt, &env, &v, &uns);

                if (st == CICE_OK) {
                    rec.map = "ice";
                    rec.has_value = true;
                    rec.value_ok = true;
                    rec.value = v;
                    cnt.macro_ice++;
                    if (uns)
                        rec.why = "the value is unsigned";
                    /* Cross-check against the -dM replacement list: the two
                       come from two different preprocessor runs, so when both
                       are integer constant expressions they must agree. */
                    {
                        uint32_t nt2 = 0;
                        const CTok *t2 = clex_run(ar, m->body ? m->body : "",
                                                  m->body ? strlen(m->body) : 0,
                                                  header, &nt2);
                        int64_t v2 = 0;
                        bool uns2 = false;

                        if (nt2 && cice_eval(t2, nt2, &env, &v2, &uns2) == CICE_OK &&
                            v2 != v) {
                            /* The two runs disagree: the reader has no value
                               for this macro, so report none rather than the
                               number one of them happened to produce. */
                            rec.map = "skipped";
                            rec.why = "the dump body and the full expansion give "
                                      "different values (cinc_probe)";
                            rec.has_value = false;
                            cnt.macro_ice--;
                            cnt.macro_skip++;
                        }
                    }
                } else {
                    rec.map = "skipped";
                    rec.why = st == CICE_NOT_CONST
                        ? "the macro is not an integer constant expression (C99 6.6)"
                        : "an operator this reader's ICE evaluator does not model";
                    cnt.macro_skip++;
                }
            }
            rec_emit(&rec);
        }
        cinc_macros_free(&set);
    }

    /* 7. the translated view: cinclude_translate (M2f f11) over the same
       header, the Craft declarations and macro constants it produces, the
       prelude-name skips and the untranslated list with reasons. */
    {
        int trc;

        if (no_macros) {
            cinc_macros(r.dump, r.base_dump, in, &mset);
            have_mset = true;
        }
        trc = cinclude_translate_full(s, quoted ? header : NULL, rec_name, quoted,
                                      &so, &cr, &uset, (Pos){ 0, 0 });
        if (trc != 0) {
            fprintf(stderr, "cinctool: %s: cinclude_translate failed (status %d)\n",
                    file_arg, trc);
        } else {
            for (uint32_t i = 0; i < cr.defs.n; i++) {
                const HirDef *d = cr.defs.v[i];
                const char *nm = d ? dname(s, d) : "";

                if (!want_xname((char **)names, nnames, nm))
                    continue;
                if (no_macros && have_mset && d->kind == DK_CONST &&
                    macro_named(&mset, in, nm))
                    continue;
                cnt.xshown++;
                xlate_def_emit("xlate", d, s);
            }
            for (uint32_t i = 0; i < cr.skipped_prelude.n; i++) {
                const HirDef *d = cr.skipped_prelude.v[i];
                const char *nm = d ? dname(s, d) : "";

                if (!want_xname((char **)names, nnames, nm))
                    continue;
                if (no_macros && have_mset && d->kind == DK_CONST &&
                    macro_named(&mset, in, nm))
                    continue;
                xlate_def_emit("prelude-skip", d, s);
            }
            for (uint32_t i = 0; i < uset.n; i++) {
                const char *nm = intern_str(in, uset.v[i].name, NULL);

                if (!want_xname((char **)names, nnames, nm ? nm : ""))
                    continue;
                if (no_macros && have_mset && macro_named(&mset, in, nm))
                    continue;
                xlate_untr_emit(&uset.v[i], in);
            }
        }
        cnt.xlate = cr.defs.n;
        cnt.xprelude = cr.skipped_prelude.n;
        cnt.xuntr = uset.n;
        for (size_t i = 0; i < s->diags->n; i++) {
            const Diag *dg = &s->diags->v[i];

            if (dg->sev == SEV_ERROR)
                fprintf(stderr, "cinctool: %s: error E%u: %s\n", file_arg, dg->code, dg->msg);
        }
    }

    {
        uint64_t ms = now_ms() - t0;

        fprintf(stderr,
                "cinctool: %s: decls=%u shown=%u var=%u func=%u typedef=%u tag=%u "
                "enumconst=%u static_assert=%u mapped=%u opaque=%u untranslatable=%u "
                "layout_ok=%u layout_none=%u skips=%u skips_shown=%u macros=%u ice=%u "
                "macro_skipped=%u xlate=%u xlate_shown=%u prelude_skips=%u untranslated=%u "
                "truncated=%s time_ms=%llu\n",
                file_arg, cnt.decls, cnt.shown, cnt.nvar, cnt.nfunc, cnt.ntypedef, cnt.ntag,
                cnt.nenumconst, cnt.nstatic, cnt.mapped, cnt.opaque, cnt.untrans, cnt.layout_ok,
                cnt.layout_fail, cnt.skips, cnt.skips_shown, cnt.macros, cnt.macro_ice,
                cnt.macro_skip, cnt.xlate, cnt.xshown, cnt.xprelude, cnt.xuntr,
                cnt.truncated ? "yes" : "no", (unsigned long long)ms);
    }

out_full:
    cinc_untr_free(&uset);
    if (have_mset)
        cinc_macros_free(&mset);
    cpp_result_free(&r);
    for (uint32_t i = 0; i < mc.ndefs; i++)
        free(mc.defs[i].name);
    free(mc.defs);
    sema_free(s);
    arena_free(ar);
    free(header);
    free(keep_dir);
    free(rec_name);
out_args:
    for (uint32_t i = 0; i < nnames; i++)
        free((char *)names[i]);
    free(incs);
    free(defs);
    free(undefs);
    free(names);
    fflush(stdout);
    return rc;
}
