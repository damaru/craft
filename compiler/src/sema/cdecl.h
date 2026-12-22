#ifndef SC_SEMA_CDECL_H
#define SC_SEMA_CDECL_H

/* The C declaration reader behind `cinclude` (spec/language.md §3.3, §13.2,
   §13.3, Q65/Q67/Q74/Q202).

   A header is read in four steps, one file each:

     cinc_pp.c        run the configured C compiler's preprocessor through
                      M6's cc_run and produce (a) declaration text, (b) the
                      macro dump and its hash, (c) the fully expanded body of
                      every object-like macro the header defines.
     cdecl_lex.c      turn the declaration text into CTok tokens, with the
                      file and line numbers restored from `# 12 "f.h"`.
     cdecl_parse_*    build CDecl / CType / CTag trees; cdecl_ice.c evaluates
                      the integer constant expressions they hold; cdecl_types.c
                      gives size, alignment and completeness for a TargetCfg.
     cmap_types.c     map a CType to the Craft type of §13.2/§13.3 (HirTy).

   Two rules shape the whole file set.

   * This is a parser for arbitrary system headers.  It never aborts and never
     loops on input it does not understand: every loop consumes a token or
     records CSK_LIMIT and gives up, and every construct it cannot represent
     becomes a CSkip with a reason instead of disappearing silently.
   * Nothing here reports a Craft diagnostic.  Refusing a construct is a
     recorded status (a CSkip, or a CMapKind other than CMAP_TYPE), never an
     E4xx: the mapping is finished by the later files of this area, and what a
     refusal means for a program is decided there, not here.  */

#include "base.h"
#include "arena.h"
#include "intern.h"
#include "sema/hir.h"
#include "sema/tcfg.h"

/* ---------------------------------------------------------------- tokens */

typedef enum CTokKind {
    CTK_EOF, CTK_IDENT, CTK_KEYWORD, CTK_INT, CTK_FLOAT, CTK_STRING, CTK_CHAR,
    CTK_PUNCT,   /* punctuator; .p/.n hold its spelling */
    CTK_LINE,    /* a `# 12 "file.h"` line marker: skipped, sets positions */
    CTK_BAD      /* a byte the C lexer does not know: the parser records it */
} CTokKind;

enum {                                        /* CTok.flags: integer suffixes */
    CTF_LONG = 1, CTF_LLONG = 2, CTF_UNSIGNED = 4, CTF_OVERFLOW = 8
};

typedef struct CTok {
    CTokKind kind;
    const char *p; uint32_t n;                /* spelling, into the text buffer */
    const char *file; uint32_t line, col;     /* position after the line markers */
    uint32_t flags;
    uint64_t ival;                            /* CTK_INT, CTK_CHAR: the value */
    const uint8_t *sval; size_t slen;         /* CTK_STRING: decoded bytes */
} CTok;

typedef struct CLexer CLexer;

/* Lexes `len` bytes of preprocessed C.  Never fails: a byte it cannot use is
   a CTK_BAD token.  `file` names the text itself, for positions before the
   first line marker.  Tokens are arena-allocated and NUL-terminated by one
   extra CTK_EOF token, so *nout counts the real tokens only. */
const CTok *clex_run(Arena *ar, const char *src, size_t len,
                     const char *file, uint32_t *nout);

/* True for a token that is the given punctuator or keyword. */
bool ctok_is(const CTok *t, const char *s);
const char *ctok_kind_name(CTokKind k);

/* ---------------------------------------------------------- the type model */

typedef struct CType CType;
typedef struct CTag CTag;
typedef struct CDecl CDecl;
typedef struct CMember CMember;
typedef struct CEnumVal CEnumVal;
typedef struct CICEEnv CICEEnv;

typedef struct CQual { bool c_const, c_volatile, c_restrict; } CQual;

typedef struct CPos { const char *file; uint32_t line, col; } CPos;

typedef enum CTyKind {
    /* basic types */
    CTY_VOID, CTY_BOOL, CTY_CHAR, CTY_SCHAR, CTY_UCHAR, CTY_SHORT, CTY_USHORT,
    CTY_INT, CTY_UINT, CTY_LONG, CTY_ULONG, CTY_LONGLONG, CTY_ULONGLONG,
    CTY_FLOAT, CTY_DOUBLE, CTY_LDOUBLE, CTY_INT128,
    /* derived */
    CTY_PTR, CTY_ARRAY, CTY_FUNC,
    /* named */
    CTY_STRUCT, CTY_UNION, CTY_ENUM,   /* .tag is set */
    CTY_TYPEDEF,                       /* .name is the C typedef name, .of the type it denotes */
    /* GCC/Clang extensions */
    CTY_VECTOR,                        /* __attribute__((vector_size(N))) (Q202) */
    CTY_ERROR                          /* a declarator that did not parse */
} CTyKind;

typedef struct CParam {
    CType *ty; Sym name; CPos pos;
} CParam;

struct CType {
    CTyKind kind; CQual q; CPos pos;
    CType *of;            /* PTR/VECTOR: target; ARRAY: element; FUNC: result; TYPEDEF: alias */
    uint64_t nelem;       /* ARRAY: the element count, when it is known */
    bool flex;            /* ARRAY: `T f[]`, a flexible array member */
    bool len_unknown;     /* ARRAY: the size is not an integer constant expression */
    const CTok *len_toks; uint32_t nlen_toks;   /* ARRAY: the `[` ... `]` tokens */
    CParam *params; uint32_t nparams; bool variadic, has_proto;   /* FUNC */
    CTag *tag;            /* STRUCT/UNION/ENUM */
    Sym name;             /* TYPEDEF */
};

struct CMember {
    Sym name;             /* 0 for an anonymous member */
    CType *ty;
    uint32_t bit_width; bool has_bits;       /* bit-field */
    bool anon;            /* an anonymous struct/union member */
    CPos pos;
};

struct CEnumVal {
    Sym name;
    const CTok *toks; uint32_t ntoks; bool has_val;   /* the `= e` tokens, for cdecl_ice.c */
    int64_t val; bool val_ok;                         /* filled by cdecl_ice.c */
    CPos pos;
};

struct CTag {
    Sym name;             /* 0 for an anonymous tag */
    CTyKind kind;         /* CTY_STRUCT, CTY_UNION or CTY_ENUM */
    CPos pos;
    bool complete;        /* a body was seen */
    bool has_bitfield, has_flex, has_vector;   /* Q74 opacity, Q202 untranslatable */
    CMember *members; uint32_t nmembers;
    CEnumVal *vals; uint32_t nvals;
    CType *underlying;    /* the enum's compatible integer type (filled by cdecl_types.c) */
    uint32_t id;          /* declaration order, for stable output */
};

/* ----------------------------------------------------- declarations and skips */

typedef enum CDeclKind {
    CD_VAR, CD_FUNC, CD_TYPEDEF, CD_TAG, CD_ENUM_CONST, CD_STATIC_ASSERT, CD_SKIPPED
} CDeclKind;

enum {                                  /* CDecl.flags */
    CD_STATIC = 1, CD_EXTERN = 2, CD_INLINE = 4, CD_REGISTER = 8, CD_TLS = 16
};

/* Why a construct was dropped.  A refusal, never an error: see the top of this
   file.  The spelling of each kind is cskip_text(). */
typedef enum CSkipKind {
    CSK_NONE, CSK_UNKNOWN_TYPE,   /* `_Complex`, `__float128`, a name not declared */
    CSK_ATTRIBUTE,                /* an attribute with no meaning for the mapping */
    CSK_BODY,                     /* an initialiser or a function body */
    CSK_ASM,                      /* an asm label or a global asm register */
    CSK_STATIC_ASSERT,            /* recorded, not checked */
    CSK_VECTOR,                   /* a GCC/Clang vector type (Q202) */
    CSK_RECOVERED,                /* error recovery threw tokens away */
    CSK_LIMIT,                    /* a nesting or token limit stopped the parser */
    CSK_OTHER
} CSkipKind;

typedef struct CSkip { CSkipKind kind; Sym name; const char *reason; CPos pos; } CSkip;
const char *cskip_text(CSkipKind k);

typedef struct CDecl {
    CDeclKind kind;
    Sym name; CPos pos;
    CType *ty;                       /* CD_VAR/FUNC/TYPEDEF: the declared type (CD_FUNC: CTY_FUNC) */
    uint32_t flags;
    CTag *tag;                       /* CD_TAG: the tag that was declared or completed */
    const CTok *toks; uint32_t ntoks;   /* CD_ENUM_CONST: the `= e` tokens */
    bool has_val;
    int64_t enum_val; bool enum_val_ok;   /* filled by cdecl_ice.c */
    CSkip skip;                      /* CD_SKIPPED */
    CDecl *next;                     /* source order */
} CDecl;

/* One header, read. */
typedef struct CUnit {
    Arena *ar;
    CDecl *decls, *tail; uint32_t ndecls;
    CTag **tags; uint32_t ntags, captags;   /* every tag, in first-seen order */
    CSkip *skips; uint32_t nskips, capskips; /* every refusal, in source order */
    Sym *typedef_names; CType **typedef_types; uint32_t ntypedefs, captypedefs;
    CType **typedef_mark; uint32_t ntypedef_mark, captypedef_mark;   /* scope stack */
    bool truncated;                  /* a limit was hit; the parse is partial */
} CUnit;

CUnit *cunit_new(Arena *ar);

/* -------------------------------------------------------------- the parser */

typedef struct CParse {
    Arena *ar; Interner *in;
    const CTok *t; uint32_t n, i;
    CUnit *u;
    int depth; uint32_t maxdepth;    /* recursion limit: beyond it CSK_LIMIT */
    const CICEEnv *ice;              /* evaluates the array sizes; NULL means "none" */
    const CTok *attr_mode;           /* ATTR_MODE: the mode name the last
                                        cparse_attributes saw */
} CParse;

enum { CPARSE_MAX_DEPTH = 200 };

void   cparse_init(CParse *p, Arena *ar, Interner *in, const CTok *t, uint32_t n, CUnit *u);
void   cparse_run(CParse *p);                 /* every external declaration to EOF */
CDecl *cparse_extern(CParse *p);              /* one external declaration */
CDecl *cdecl_add(CParse *p, CDeclKind kind, CPos pos);   /* append to the unit */
/* The CICEEnv the parser itself offers: enumerators are looked up, sizeof is
   not modelled (cdecl_types.c offers a better one). */
void   cparse_ice_env(CParse *p, CICEEnv *env);

/* The token cursor, cdecl_parse_decl.c. */
const CTok *cparse_peek(CParse *p, uint32_t k);
bool   cparse_at(CParse *p, const char *s);
bool   cparse_accept(CParse *p, const char *s);
bool   cparse_expect(CParse *p, const char *s);
void   cparse_advance(CParse *p);
Sym    cparse_sym(CParse *p, const CTok *t);
CType *ctypedef_lookup(CParse *p, Sym name);
void   ctypedef_add(CParse *p, Sym name, CType *ty);
uint32_t ctypedef_mark(CParse *p);
void   ctypedef_release(CParse *p, uint32_t mark);

/* ---- cdecl_parse_decl.c ---- */
typedef struct CDeclr { CType *ty; Sym name; bool named; CPos pos; } CDeclr;

bool  cparse_is_type_start(CParse *p);
bool  cparse_specs(CParse *p, CType **base, uint32_t *flags, bool *is_typedef);
bool  cparse_declarator(CParse *p, CType *base, CDeclr *out, bool abstract_ok);
CType *cparse_type_name(CParse *p);           /* a type-name (for sizeof, casts) */
CType *ctype_new(CParse *p, CTyKind k);
CType *ctype_ptr(CParse *p, CType *of, CQual q);
CType *ctype_array(CParse *p, CType *of, uint64_t n, bool flex);
CType *ctype_func(CParse *p, CType *ret);
CType *ctype_qual(CParse *p, CType *t, CQual q);   /* adds qualifiers to a basic type */

/* ---- cdecl_parse_agg.c ---- */
CTag *cparse_tag(CParse *p, CTyKind kind, Sym name, CPos pos);   /* look up or create */
void  cparse_tag_body(CParse *p, CTag *tag);                     /* struct/union body */
void  cparse_enum_body(CParse *p, CTag *tag);

/* ---- cdecl_parse_skip.c ---- */
enum { ATTR_VECTOR = 1, ATTR_MODE = 2 };      /* cparse_attributes's findings */
/* Consumes __attribute__((...)), __declspec(...), __extension__ and
   __asm__(...) at the cursor; returns ATTR_* bits it recognised.  A
   `mode(MODE)` attribute is reported as ATTR_MODE rather than as a skip,
   with its MODE token left in p->attr_mode for the caller to apply to the
   declared type (cparse_mode_type below). */
uint32_t cparse_attributes(CParse *p);
/* The type a GCC `mode` attribute denotes for `base`, or NULL with *why
   naming the refusal; cparse_mode_fail turns that refusal into the error type
   and a named CSK_ATTRIBUTE skip. */
CType *cparse_mode_type(CParse *p, CType *base, const CTok *mode, const char **why);
CType *cparse_mode_fail(CParse *p, Sym name, CPos pos, const char *why);
bool  cparse_skip_balanced(CParse *p);        /* to the `;` of the current declaration */
void  cparse_recover(CParse *p);
void  cparse_static_assert(CParse *p);
void  cskip_add(CUnit *u, CSkipKind kind, Sym name, const char *reason, CPos pos);
CPos  cpos(CParse *p);
const CTok *cparse_peek(CParse *p, uint32_t k);

/* ---- cdecl_ice.c: C99 6.6 integer constant expressions ---- */

typedef struct CICEEnv {
    void *ctx;
    /* The value of an enumerator named in the expression. */
    bool (*enumerator)(void *ctx, const char *name, size_t n, int64_t *val, bool *uns);
    /* The size and alignment of the type named by `toks`: supplies sizeof(T),
       _Alignof(T) and the width of a cast.  False when the environment cannot
       size that type, which makes the expression "not this reader's ICE". */
    bool (*type_layout)(void *ctx, const CTok *toks, uint32_t n,
                        uint32_t *size, uint32_t *align);
    /* sizeof expr: only the forms this reader can size (a string literal, a
       member path, a plain name) are answered; false means "not constant". */
    bool (*sizeof_expr)(void *ctx, const CTok *toks, uint32_t n, uint64_t *out);
} CICEEnv;

typedef enum CICEStatus {
    CICE_OK,           /* a constant; *out and *uns are set */
    CICE_NOT_CONST,    /* not an integer constant expression (an identifier, a call) */
    CICE_UNSUPPORTED   /* an operator this evaluator deliberately does not model */
} CICEStatus;

CICEStatus cice_eval(const CTok *t, uint32_t n, const CICEEnv *env,
                     int64_t *out, bool *uns);
/* The environment cdecl_types.c offers: enumerators, array bounds and enum
   values are evaluated with the real C sizes of `cfg`. */
void cdecl_ice_env(CICEEnv *env, CParse *p, const TargetCfg *cfg, Arena *ar);

/* ---- cdecl_types.c: size, alignment, completeness (spec/language.md §14.3) ---- */

typedef struct CLayout { uint32_t size, align; } CLayout;

/* Resolves CTY_TYPEDEF chains (and drops qualifiers, which never change a
   size).  Returns a basic or aggregate type, or NULL for a cycle. */
CType *ctype_resolve(CType *t);

bool ctype_complete(const CType *t);
/* False when the size is not a C value this reader models: an incomplete
   type, a function, a bit-field aggregate, a flexible array member, a vector
   (Q202) or `long double` on a target whose layout says nothing about it.
   `why` says which, as static text. */
bool ctype_layout(const TargetCfg *cfg, const CType *t, CLayout *out, const char **why);
/* The width in bits and signedness of an integer type; false for anything else. */
bool ctype_int(const TargetCfg *cfg, const CType *t, uint32_t *bits, bool *sgn);
/* The C integer type an enum maps to: `int` unless a value does not fit
   (C99 6.7.2.2).  Fills tag->underlying on the way. */
CType *ctype_enum_underlying(CParse *p, const TargetCfg *cfg, CTag *tag);

/* ---- cmap_types.c: §13.2/§13.3 to HirTy ---- */

typedef enum CMapKind {
    CMAP_TYPE,           /* .ty is the Craft type */
    CMAP_OPAQUE,         /* only behind ptr/ptr const (Q74) */
    CMAP_UNTRANSLATABLE  /* no Craft type at all; .why says why (Q202 for vectors) */
} CMapKind;

typedef struct CMapRes {
    CMapKind kind;
    HirTy *ty;
    const char *why;     /* static text for OPAQUE and UNTRANSLATABLE */
    bool vec;            /* the C type or a member of it is a vector (Q202) */
} CMapRes;

typedef struct CMapEnv {
    void *ctx;
    /* The declaration the mapping named for a tag or a typedef: a
       DK_FOREIGN_TYPE for an opaque type, a DK_STRUCT/DK_ENUM for a
       translated one.  NULL means the caller has no declaration for it yet,
       and the mapping reports CMAP_OPAQUE. */
    HirDef *(*decl_for)(void *ctx, CType *t);
} CMapEnv;

/* The Craft primitive for a C basic type, or NULL when there is none:
   "c_int" for CTY_INT, "usize" for a size_t typedef, and so on. */
const char *cmap_prim_name(CTyKind k);
HirDef *cmap_prim(Sema *s, CTyKind k);
/* The Craft name for a C typedef name of <stdint.h> and friends ("size_t" ->
   "usize", "int32_t" -> "i32"), or NULL. */
const char *cmap_stdint_name(const char *cname);

CMapRes cmap_ctype(Sema *s, const TargetCfg *cfg, CType *t, const CMapEnv *env);

/* ------------------------------------------- cinc_pp.c: the preprocessor */

typedef struct CPPOpts {
    const char *cc;                    /* the C compiler driver: M6's --cc */
    const char **incdirs; uint32_t nincdirs;    /* -I, in order */
    const char **defs; uint32_t ndefs;          /* -D NAME[=VALUE] */
    const char **undefs; uint32_t nundefs;      /* -U NAME */
    const char **cflags; uint32_t ncflags;      /* the target's own C flags */
} CPPOpts;

typedef struct CPPResult {
    char *text; size_t len;            /* the preprocessed declarations */
    char *dump;                        /* -dM of the header under the same flags */
    char *base_dump;                   /* -dM of no header: the predefined macros */
    char macro_hash[65];               /* SHA-256 of base_dump, sorted (Q158) */
    int status;                        /* the C compiler's exit status */
} CPPResult;

typedef enum CPPStatus { CPP_OK, CPP_CC_FAILED, CPP_TMP_FAILED } CPPStatus;

/* Preprocesses `#include <header>` (or "header", searched in `dir` first) for
   declarations, and collects the macro dumps.  The three runs use the same
   flags as the C compiler that will compile the output (Q67). */
CPPStatus cinc_decls(const CPPOpts *o, const char *header, bool quoted, const char *dir,
                     CPPResult *out, char *errbuf, size_t errn);
void cpp_result_free(CPPResult *r);

/* One object-like or function-like macro the header defines. */
typedef struct CMacro {
    Sym name;
    const char *text; size_t text_len; /* the spelling, as the dump prints it */
    const char *body;                  /* the -dM replacement list, as written */
    bool function_like;
    uint32_t nparams;
    char **params;                     /* function-like parameter names, malloced */
    const char *expanded;              /* the fully expanded body, from cinc_probe */
} CMacro;

typedef struct CMacroSet { CMacro *v; uint32_t n; } CMacroSet;

/* The macros `dump` defines that `base_dump` does not: the header's own.
   The set owns its strings; release it with cinc_macros_free. */
void cinc_macros(const char *dump, const char *base_dump, Interner *in, CMacroSet *out);
void cinc_macros_free(CMacroSet *set);

/* The fully expanded body of every object-like macro in `set`, in one
   preprocessor run over a generated probe file (Q67).  A macro whose
   expansion the preprocessor refuses keeps expanded == NULL. */
CPPStatus cinc_probe(const CPPOpts *o, const char *header, bool quoted, const char *dir,
                     CMacroSet *set, char *errbuf, size_t errn);

/* The hash of the predefined macro set under the cinclude flags: a different
   compiler, -D, -U or -I that changes a predefined macro makes it differ, and
   the interface stale (Requirement 33, Q158). */
CPPStatus cinc_macro_hash(const CPPOpts *o, char out[65], char *errbuf, size_t errn);

#endif
