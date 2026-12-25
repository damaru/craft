#ifndef SC_SYNTAX_AST_H
#define SC_SYNTAX_AST_H
#include "base.h"
#include "arena.h"
#include "intern.h"
#include "srcmap.h"
#include "diag.h"
#include "tok.h"

typedef uint32_t NodeId;                 /* 0 = none */
typedef uint32_t OriginId;               /* 0 = written where it stands */
typedef struct { FileId file; uint32_t lo, hi; } Span;
typedef struct Node Node;
typedef struct Ast Ast;
typedef struct { const Node *const *v; uint32_t n; } NodeList;
typedef struct { const Token *v; uint32_t n; } TokSlice;

/* ---- node kinds ------------------------------------------------------------------------
   X(kind, dump name, a, b, c, d, e, list, list2, aux family)
   Slot labels name the use of Node.a..e, Node.list and Node.list2 ("" = unused). Children are
   visited in slot order a,b,c,d,e,list,list2 after Node.pragmas; use spans for source order.
   name = Node.name (Sym), val = Node.val, aux = Node.aux (enum family in the last column). */
#define AST_KINDS(X) \
/* file, items */ \
X(NK_FILE,       "file",        "pragma","","","","", "items","",   AUX_NONE) \
X(NK_PRAGMA,     "pragma",      "","","","","", "args","",          AUX_NONE) /* name */ \
X(NK_IMPORT,     "import",      "path","","","","", "","",          AUX_IMPORT) /* name = alias of `use` form or 0 */ \
X(NK_BARE_PATH,  "bare-path",   "","","","","", "","",              AUX_NONE) /* name = "std/vec.craft" verbatim */ \
X(NK_CONST,      "const",       "type","init","","","", "","",      AUX_NONE) /* name; also an implementation member */ \
X(NK_VAR,        "var",         "type","init","","","", "","",      AUX_NONE) \
X(NK_STRUCT,     "struct",      "generics","where","inv","","", "fields","", AUX_NONE) /* NF_INTRINSIC: `struct S;`; inv: optional `where expr;` invariant */ \
X(NK_UNION,      "union",       "generics","where","","","", "fields","", AUX_NONE) \
X(NK_ENUM,       "enum",        "generics","where","underlying","","", "variants","", AUX_NONE) /* underlying: `: T` type or NULL (Q200) */ \
X(NK_FIELD,      "field",       "type","default","","","", "","",     AUX_NONE) /* name; b = default expr */ \
X(NK_VARIANT,    "variant",     "value","","","","", "payload","",  AUX_NONE) /* name; value: `= e` expression or NULL (Q200) */ \
X(NK_TYPE_ALIAS, "type-alias",  "generics","type","","","", "","",  AUX_NONE) \
X(NK_GENERICS,   "generics",    "","","","","", "params","",        AUX_NONE) \
X(NK_GPARAM,     "gparam",      "type","","","","", "bounds","",    AUX_GPARAM) /* name; type for `const N: T`; bounds: lifetimes of `a: lifetime + b` */ \
X(NK_WHERE,      "where",       "","","","","", "constraints","",   AUX_NONE) \
X(NK_CONSTRAINT, "constraint",  "req","","","","", "args","",       AUX_NONE) /* protocol R(args) */ \
X(NK_FN,         "fn",          "head","result","body","where","abi", "params","contracts", AUX_NONE) \
        /* name; head = NK_TYPE_HEAD for methods; body NULL for foreign/intrinsic/protocol ops; \
           abi = NK_STRING for `pub extern "C" fn`; NF_PUB NF_UNSAFE NF_CT NF_DIVERGES NF_VARIADIC \
           NF_FOREIGN NF_EXPORT NF_INTRINSIC NF_REQ_OP; params: NK_PARAM and NK_GPARAM */ \
X(NK_TYPE_HEAD,  "type-head",   "generics","","","","", "params","", AUX_NONE) /* name */ \
X(NK_PARAM,      "param",       "type","","","","", "","",          AUX_NONE) /* name; NF_VAR, NF_REST (type = category) */ \
X(NK_CONTRACT,   "contract",    "expr","","","","", "","",          AUX_CONTRACT) /* expr: expr | closure | discharge */ \
X(NK_DISCHARGE,  "discharge",   "arg","","","","", "","",           AUX_DISCHARGE) /* name = ident of proof(x)/check(x); arg: string | domain */ \
X(NK_DOMAIN,     "domain",      "lo","hi","","","", "","",          AUX_DOMAIN) /* test domain; NF_INCL for..= */ \
X(NK_EXTERN,     "extern",      "","","","","", "members","",       AUX_NONE) /* name = "C" */ \
X(NK_FOREIGN_TYPE,"foreign-type","","","","","", "","",             AUX_NONE) /* name */ \
X(NK_REQUIREMENT,"protocol", "generics","where","","","", "members","", AUX_NONE) /* name; members: NK_FN (NF_REQ_OP), NK_LAW */ \
X(NK_LAW,        "law",         "prop","discharge","","","", "params","", AUX_NONE) /* name; discharge NULL inside a protocol */ \
X(NK_SATISFY,    "implement",     "generics","where","req","","", "args","members", AUX_NONE) /* NF_UNSAFE; req = NK_PATH; args = types; members: NK_CONST, NK_SAT_LAW, NK_SAT_CONTRACT */ \
X(NK_SAT_LAW,    "sat-law",     "prop","discharge","","","", "params","", AUX_NONE) /* name */ \
X(NK_SAT_CONTRACT,"sat-contract","discharge","","","","", "","",    AUX_CONTRACT) /* requires | ensures */ \
X(NK_TEST,       "test",        "name","body","","","", "","",      AUX_NONE) /* name: any expression (normally NK_STRING); sema reports E212/E213 */ \
X(NK_WHEN,       "when",        "cond","then","else","","", "","",  AUX_CAT) /* then/else: NK_TOKTREE; else may be NK_WHEN */ \
X(NK_ITEM_CALL,  "item-call",   "call","","","","", "","",          AUX_NONE) /* `postfix_level;` at item level */ \
X(NK_DERIVE,     "derive",      "","","","","", "paths","",         AUX_NONE) /* `derive(path,...)` item attribute */ \
X(NK_ITEM_ATTR,  "item-attr",   "call","","","","", "","",          AUX_NONE) /* attached `path!(...)` item macro */ \
X(NK_TOKTREE,    "toktree",     "","","","","", "","",              AUX_NONE) /* Node.toks */ \
/* types */ \
X(NK_PATH,       "path",        "","","","","", "segments","",      AUX_NONE) /* name = "a.b.c"; segments: NK_IDENT */ \
X(NK_TY_APP,     "ty-app",      "head","","","","", "args","",      AUX_NONE) /* head: NK_PATH */ \
X(NK_TY_ARRAY,   "ty-array",    "len","elem","","","", "","",       AUX_NONE) \
X(NK_TY_SLICE,   "ty-slice",    "elem","","","","", "","",          AUX_NONE) \
X(NK_TY_TUPLE,   "ty-tuple",    "","","","","", "elems","",         AUX_NONE) \
X(NK_TY_FN,      "ty-fn",       "result","","","","", "params","",  AUX_NONE) \
X(NK_TY_RESULT,  "ty-result",   "ok","err","","","", "","",         AUX_NONE) \
X(NK_TY_HOLE,    "ty-hole",     "","","","","", "","",              AUX_NONE) \
X(NK_TY_TYPEOF,  "ty-typeof",   "expr","","","","", "","",          AUX_NONE) /* typeof(e) in type position (Q199); expr is a value expression */ \
X(NK_TY_REFINE,  "ty-refine",   "base","pred","","","", "","",      AUX_NONE) /* { x: T | P(x) } refinement type; name = binder */ \
X(NK_TY_PROP,    "ty-prop",     "pred","","","","", "","",          AUX_NONE) /* prop(P) erased proof witness type */ \
X(NK_LIFETIME,   "lifetime",    "","","","","", "","",              AUX_NONE) /* name = "static" */ \
X(NK_DYN_BOUND,  "dyn-bound",   "","","","","", "bounds","",        AUX_NONE) /* NK_PATH | NK_LIFETIME */ \
/* expressions */ \
X(NK_INT,        "int",         "","","","","", "","",              AUX_NONE) /* name, val; NF_OVERFLOW, NF_NEG (patterns) */ \
X(NK_FLOAT,      "float",       "","","","","", "","",              AUX_NONE) /* name = source text */ \
X(NK_DURATION,   "duration",    "","","","","", "","",              AUX_NONE) /* val = ms */ \
X(NK_CHAR,       "char",        "","","","","", "","",              AUX_NONE) /* val = scalar */ \
X(NK_STRING,     "string",      "","","","","", "","",              AUX_NONE) /* name = decoded bytes; NF_RAW */ \
X(NK_BOOL,       "bool",        "","","","","", "","",              AUX_NONE) /* val 0|1 */ \
X(NK_NULL,       "null",        "","","","","", "","",              AUX_NONE) \
X(NK_IDENT,      "ident",       "","","","","", "","",              AUX_NONE) /* name */ \
X(NK_SPLICE,     "splice",      "","","","","", "","",              AUX_NONE) /* name; only from parse_tokens */ \
X(NK_UNARY,      "unary",       "operand","","","","", "","",       AUX_UNOP) \
X(NK_BINARY,     "binary",      "lhs","rhs","","","", "","",        AUX_BINOP) \
X(NK_CAST,       "cast",        "expr","type","","","", "","",      AUX_NONE) \
X(NK_DOT,        "dot",         "base","","","","", "","",          AUX_NONE) /* name = field or method */ \
X(NK_TUPLE_FIELD,"tuple-field", "base","","","","", "","",          AUX_NONE) /* val = index */ \
X(NK_INDEX,      "index",       "base","index","","","", "","",     AUX_NONE) \
X(NK_RANGE_INDEX,"range-index", "base","lo","hi","","", "","",      AUX_NONE) /* lo/hi may be NULL; NF_INCL */ \
X(NK_RANGE,      "range",       "lo","hi","","","", "","",          AUX_NONE) /* for-in iterables; NF_INCL */ \
X(NK_CALL,       "call",        "callee","","","","", "args","",    AUX_NONE) /* args: expr | NK_TYPE_ARG */ \
X(NK_TYPE_ARG,   "type-arg",    "type","","","","", "","",          AUX_NONE) \
X(NK_TRY,        "try",         "operand","","","","", "","",       AUX_NONE) \
X(NK_OR,         "or",          "lhs","fallback","","","", "","",   AUX_NONE) \
X(NK_OR_ELSE,    "or-else",     "lhs","binder","handler","","", "","", AUX_NONE) /* binder: pattern or NULL */ \
X(NK_STRUCT_LIT, "struct-lit",  "type","base","","","", "inits","",    AUX_NONE) /* type: ident/dot/call expr; b = `..base` expr; val = 1 for trailing `..` */ \
X(NK_FIELD_INIT, "field-init",  "value","","","","", "","",         AUX_NONE) /* name */ \
X(NK_TUPLE,      "tuple",       "","","","","", "elems","",         AUX_NONE) \
X(NK_ARRAY_LIT,  "array",       "","","","","", "elems","",         AUX_NONE) /* NF_ZERO_FILL: trailing `..` */ \
X(NK_CLOSURE,    "closure",     "result","body","","","", "params","captures", AUX_NONE) /* NF_HAS_CAPTURES */ \
X(NK_CAPTURE,    "capture",     "","","","","", "","",              AUX_CAPTURE) /* name */ \
X(NK_IF,         "if",          "cond","then","else","","", "","",  AUX_NONE) /* else: NK_IF | NK_BLOCK */ \
X(NK_MATCH,      "match",       "scrutinee","","","","", "arms","", AUX_NONE) \
X(NK_ARM,        "arm",         "pattern","guard","body","","", "","", AUX_NONE) /* NF_DEFAULT: pattern NULL; NF_EXPR_ARM: body is an expr */ \
X(NK_BLOCK,      "block",       "tail","","","","", "stmts","",     AUX_NONE) /* NF_TAIL on the tail when block-bodied */ \
X(NK_UNSAFE,     "unsafe",      "","body","","","", "","",          AUX_NONE) \
X(NK_SCOPE,      "scope",       "timeout","body","","","", "","",   AUX_NONE) \
X(NK_START,      "start",       "operand","","","","", "","",       AUX_NONE) \
X(NK_SPAWN,      "spawn",       "operand","","","","", "","",       AUX_NONE) \
X(NK_SELECT,     "select",      "","","","","", "arms","",          AUX_NONE) \
X(NK_SELECT_ARM, "select-arm",  "pattern","op","body","","", "","", AUX_SELOP) /* op: call, or timeout duration */ \
X(NK_QUOTE,      "quote",       "body","","","","", "","",          AUX_NONE) /* body: NK_TOKTREE */ \
X(NK_QUANT,      "quantifier",  "type","body","","","", "","",      AUX_QUANT) /* name = binder */ \
X(NK_SIZEOF,     "sizeof",      "type","","","","", "","",          AUX_NONE) \
X(NK_ALIGNOF,    "alignof",     "type","","","","", "","",          AUX_NONE) \
X(NK_DYN_LIST,   "dyn-list",    "","","","","", "elems","",         AUX_NONE) \
X(NK_DYN_MAP,    "dyn-map",     "","","","","", "entries","",       AUX_NONE) \
X(NK_MAP_ENTRY,  "map-entry",   "key","value","","","", "","",      AUX_NONE) \
/* statements */ \
X(NK_LET,        "let",         "binder","type","init","","", "","", AUX_LET) /* binder: pattern kinds BIND/WILD/TUPLE */ \
X(NK_ASSIGN,     "assign",      "place","value","","","", "","",    AUX_ASSIGNOP) \
X(NK_EXPR_STMT,  "expr-stmt",   "expr","","","","", "","",          AUX_NONE) \
X(NK_RETURN,     "return",      "value","","","","", "","",         AUX_NONE) \
X(NK_BREAK,      "break",       "","","","","", "","",              AUX_NONE) /* name = label or 0 */ \
X(NK_CONTINUE,   "continue",    "","","","","", "","",              AUX_NONE) /* name = label or 0 */ \
X(NK_DEFER,      "defer",       "body","","","","", "","",          AUX_NONE) /* name = binder of `defer (e)`; NF_ERR_DEFER */ \
X(NK_GOTO,       "goto",        "","","","","", "","",              AUX_NONE) /* name */ \
X(NK_LABEL,      "label",       "stmt","","","","", "","",          AUX_NONE) /* name */ \
X(NK_ASM,        "asm",         "","","","","", "operands","",      AUX_NONE) /* operands[0] = NK_STRING; rest: NK_ASM_OP | expr */ \
X(NK_ASM_OP,     "asm-op",      "expr","","","","", "items","",     AUX_ASMOP) /* name = reg/class; NF_RAW = physical reg string */ \
X(NK_WHILE,      "while",       "cond","body","","","decreases", "","", AUX_NONE) \
X(NK_FOR_IN,     "for-in",      "iter","body","binder","","decreases", "","", AUX_NONE) /* name = simple loop variable; binder: pattern; iter: NK_RANGE | expr */ \
/* patterns (NK_PAT_BIND, NK_PAT_WILD, NK_PAT_TUPLE also serve as let binders) */ \
X(NK_PAT_WILD,   "pat-wild",    "","","","","", "","",              AUX_NONE) \
X(NK_PAT_BIND,   "pat-bind",    "","","","","", "","",              AUX_NONE) /* name: binding or unit variant/constant */ \
X(NK_PAT_LIT,    "pat-lit",     "lit","","","","", "","",           AUX_NONE) /* NK_INT (NF_NEG) | NK_CHAR | NK_BOOL | NK_STRING */ \
X(NK_PAT_RANGE,  "pat-range",   "lo","hi","","","", "","",          AUX_NONE) /* always inclusive */ \
X(NK_PAT_VARIANT,"pat-variant", "path","","","","", "args","",      AUX_NONE) /* NF_BARE: no parentheses */ \
X(NK_PAT_STRUCT, "pat-struct",  "path","","","","", "fields","",    AUX_NONE) /* NF_REST: ends in `..` */ \
X(NK_FIELD_PAT,  "field-pat",   "pattern","","","","", "","",       AUX_NONE) /* name; pattern NULL = shorthand */ \
X(NK_PAT_TUPLE,  "pat-tuple",   "","","","","", "elems","",         AUX_NONE) \
X(NK_PAT_OR,     "pat-or",      "","","","","", "alts","",          AUX_NONE) \
/* result of parse_tokens for sequence categories */ \
X(NK_SEQ,        "seq",         "","","","","", "elems","",         AUX_NONE) \
X(NK_ERROR,      "error",       "","","","","", "","",              AUX_NONE) /* skipped range after a syntax error; never in a returned tree */ \
X(NK_THEOREM,    "theorem",     "","","","","", "items","",          AUX_NONE) /* name; items: the desugared NK_LAW and (with a body) NK_FN */

typedef enum NodeKind { NK_NONE = 0,
#define X(k, dn, a, b, c, d, e, l, l2, aux) k,
    AST_KINDS(X)
#undef X
    NK_COUNT } NodeKind;

/* ---- aux enum families (Node.aux) ---- */
typedef enum { IMP_INCLUDE = 1, IMP_CINCLUDE } ImportKind;
typedef enum { GP_TYPE = 1, GP_LIFETIME, GP_CONST } GParamKind;
typedef enum { CT_REQUIRES = 1, CT_ENSURES, CT_BY } ContractKind;
typedef enum { DIS_PROOF = 1, DIS_TEST, DIS_ASSUME, DIS_CHECK, DIS_RUNTIME, DIS_AXIOM } DischargeKind;
typedef enum { DOM_ALL = 1, DOM_RANGE, DOM_SAMPLE } DomainKind;
typedef enum { UN_NEG = 1, UN_NOT, UN_BITNOT, UN_ADDR, UN_MUTADDR, UN_DEREF } UnOp;
typedef enum { BIN_ADD = 1, BIN_SUB, BIN_MUL, BIN_DIV, BIN_REM, BIN_SHL, BIN_SHR,
               BIN_BITAND, BIN_BITXOR, BIN_BITOR, BIN_LT, BIN_LE, BIN_GT, BIN_GE, BIN_EQ, BIN_NE,
               BIN_LAND, BIN_LOR } BinOp;
typedef enum { AS_SET = 1, AS_ADD, AS_SUB, AS_MUL, AS_DIV, AS_REM, AS_AND, AS_OR, AS_XOR,
               AS_SHL, AS_SHR } AssignOp;
typedef enum { CAP_MOVE = 1, CAP_REF, CAP_MUT } CaptureKind;     /* `x`, `&x`, `^x` */
typedef enum { SEL_OP = 1, SEL_RECV, SEL_TIMEOUT, SEL_CANCELLED, SEL_DEFAULT } SelectOp; /* SEL_RECV: `pat = op` */
typedef enum { Q_EXISTS = 1, Q_FORALL } QuantKind;
typedef enum { LET_CONST = 1, LET_VAR } LetKind;
typedef enum { ASM_IN = 1, ASM_OUT, ASM_INOUT, ASM_LATEOUT, ASM_CONST, ASM_CLOBBER, ASM_OPTIONS } AsmOpKind;
/* syntactic category of NK_WHEN branches and parse_tokens (same enum as ParseCat) */

/* ---- flags (Node.flags): one bit each, global names ---- */
enum {
    NF_PUB = 1u << 0,       NF_UNSAFE = 1u << 1,     NF_CT = 1u << 2,         /* comptime fn (or its alias fn @) */
    NF_DIVERGES = 1u << 3,  NF_VARIADIC = 1u << 4,   NF_FOREIGN = 1u << 5,    /* extern member */
    NF_EXPORT = 1u << 6,    NF_INTRINSIC = 1u << 7,  NF_REQ_OP = 1u << 8,
    NF_VAR = 1u << 9,       NF_REST = 1u << 10,      NF_INCL = 1u << 11,
    NF_PAREN = 1u << 12,    NF_NEG = 1u << 13,       NF_ZERO_FILL = 1u << 14,
    NF_ERR_DEFER = 1u << 15,NF_DEFAULT = 1u << 16,   NF_EXPR_ARM = 1u << 17,
    NF_HAS_CAPTURES = 1u << 18, NF_FILE_PRAGMA = 1u << 19, NF_SUGAR = 1u << 20,
    NF_BARE = 1u << 21,     NF_OVERFLOW = 1u << 22,  NF_RAW = 1u << 23,
    NF_TAIL = 1u << 24,     NF_DYNAMIC = 1u << 25,   NF_REST_SPLICE = 1u << 26, /* reserved for sema */
    NF_OUT = 1u << 27, /* NK_GPARAM: `out` output type parameter of a protocol */
    NF_USING = 1u << 28, /* NK_PARAM / NK_LET: scoped capability parameter or `provide` binding */
    NF_MACRO_CALL = 1u << 29, /* NK_CALL written with the `callee!(...)` macro-bang sugar */
    NF_GHOST = 1u << 30       /* ghost parameter, field, generic index, or local binding */
};

struct Node {
    uint16_t kind;                 /* NodeKind */
    uint16_t aux;                  /* per-kind enum, see AST_KINDS */
    uint32_t flags;                /* NF_* */
    NodeId   id;                   /* nonzero, unique in the Ast */
    OriginId org;                  /* 0 unless made by ast_splice_clone */
    Span     span;
    Sym      name;                 /* identifier, operator word, literal text/bytes; 0 = none */
    uint64_t val;                  /* NK_INT, NK_CHAR, NK_DURATION, NK_BOOL, NK_TUPLE_FIELD */
    const Node *a, *b, *c, *d, *e;
    NodeList list, list2, pragmas;
    TokSlice toks;                 /* NK_TOKTREE only */
};

typedef struct Origin { Span quote; Span call; OriginId parent; Sym macro; } Origin;
typedef struct Words {             /* pre-interned contextual words */
    Sym protocol, implement, theorem, comptime, macro, requires, ensures, by, old, decreases,
        where, timeout, pragma, lifetime, exists, forall, diverges, select, cancelled,
        proof, assume, check, all, sample, dynamic;
} Words;

Ast *ast_new(Arena *arena, Interner *in, SrcMap *sm, Diags *diags);
void ast_free(Ast *ast);                                   /* frees the id table; arena is the caller's */
Arena *ast_arena(const Ast *ast);        Interner *ast_interner(const Ast *ast);
SrcMap *ast_srcmap(const Ast *ast);      Diags *ast_diags(const Ast *ast);
const Words *ast_words(const Ast *ast);
const Node *ast_node(const Ast *ast, NodeId id);           /* NULL if out of range */
NodeId ast_max_id(const Ast *ast);

const char *nk_name(NodeKind k);         /* dump name */
const char *nk_slot(NodeKind k, int slot);   /* slot 0..4 = a..e, 5 = list, 6 = list2; "" if unused */
const char *aux_name(NodeKind k, unsigned aux);  /* symbolic name or NULL */
const char *node_text(const Ast *ast, Sym s);    /* NUL-terminated, never NULL (empty for 0) */

OriginId ast_origin_new(Ast *ast, Span quote, Span call, OriginId parent, Sym macro);
const Origin *ast_origin(const Ast *ast, OriginId id);
const Node *ast_splice_clone(Ast *ast, const Node *n, OriginId org);   /* deep copy, fresh ids */
typedef struct SpliceBind { Sym name; const Node *node; NodeList list; } SpliceBind;  /* node, or list for Q152 list positions */
const Node *ast_splice_subst(Ast *ast, const Node *tmpl, OriginId org, const SpliceBind *binds, size_t n);
                                     /* clone tmpl with org; NK_SPLICE named in binds replaced by the bound node/list:
                                        first use inserted as is, every further use as ast_splice_clone (no shared nodes) */
Pos node_pos(const Node *n);                               /* {file, span.lo} */
Pos node_call_pos(const Ast *ast, const Node *n);          /* outermost call site, or node_pos if org == 0 */
DiagId ast_diag(const Ast *ast, Severity sev, unsigned code, const Node *at, const char *fmt, ...);
                                     /* diag_add at the node, plus diag_note at node_call_pos when org != 0 */

typedef int (*AstVisitFn)(const Node *n, int depth, void *ud);   /* return nonzero to skip children */
void ast_children(const Node *n, void (*f)(const Node *child, const char *slot, void *ud), void *ud);
void ast_visit(const Node *root, AstVisitFn pre, AstVisitFn post, void *ud);

enum { DUMP_IDS = 1, DUMP_SPANS = 2 };
void ast_dump(FILE *out, const Ast *ast, const Node *root, unsigned opts);
#endif
