#ifndef SAFEC_AST_H
#define SAFEC_AST_H

#include <stddef.h>
#include <stdio.h>

typedef struct Diag {
    int line;
    int code;      /* E1xx number of a syntax error (spec/language.md 15.2) */
    char msg[256];
} Diag;

typedef struct Block Block;
typedef struct Arena {
    Block *head;
} Arena;

void *arena_alloc(Arena *ar, size_t n);
char *arena_strndup(Arena *ar, const char *p, size_t n);
void arena_free(Arena *ar);
_Noreturn void die(const char *msg);
char *read_text(const char *path, size_t *len);

typedef enum Kind {
    I_PROGRAM, I_CONST, I_STRUCT, I_FIELD, I_FN, I_EXTERN, I_PARAM,
    I_CALL, I_WHEN, I_LAW,
    /* G5: items of grammar.md 2.1-2.4 the back end does not model; ast_gate rejects them (E499).
       Keep I_VAR..I_GENERICS contiguous (ast.c names them in WHAT_ITEM). */
    I_VAR, I_ENUM, I_UNION, I_TYPEDEF, I_METHOD, I_IMPORT, I_REQ, I_SATISFY, I_LAWDECL, I_TEST,
    I_EXPORT, I_FOREIGN_TYPE, I_PRAGMA, I_GENERICS,
    /* G5: parts of those items (never gated on their own) */
    I_VARIANT, I_WHERE, I_CONSTRAINT, I_CONTRACT, I_DISCHARGE,
    T_NAME, T_CTOR, T_SLICE, T_ARRAY, T_LIFE, T_LIFETIME,
    T_QUAL, T_APP, T_TUPLE, T_FN, T_RESULT, T_HOLE, T_CONST, T_DYN,
    E_NUM, E_STR, E_BOOL, E_NULL, E_ID, E_UN, E_BIN, E_CAST, E_DOT,
    E_INDEX, E_SLICE, E_CALL, E_QUOTE, E_SPLICE, E_LAMBDA, E_ARRLIT, E_SLIT, E_FINIT,
    S_BLOCK, S_DECL, S_RETURN, S_WHILE, S_IF, S_MATCH, S_ARM, S_UNSAFE,
    S_ASSIGN, S_EXPR, S_FOR, S_WHEN, S_BREAK, S_CONTINUE,
    X_UNSUPPORTED, X_OR, X_OR_ELSE, X_TRY,
    /* G7: expression forms of grammar.md 2.8-2.10 the back end does not model; ast_gate rejects them
       (E499). Keep X_TUPLE..X_PAT contiguous (ast.c names them in WHAT_EXPR). */
    X_TUPLE, X_CLOSURE, X_TYPEARG, X_GSLIT, X_MCALL, X_START, X_SPAWN, X_SELECT, X_SELARM,
    X_DYNLIST, X_DYNMAP, X_PAT,
    N_KINDS
} Kind;

typedef struct Node Node;

/* Where a spliced node came from: the quote and the call site (AC-18.4). */
typedef struct Org {
    const char *qfile;
    int qline;
    const char *cfile;
    int cline;
} Org;

typedef struct NodeList {
    Node **v;
    int n;
    int cap;
} NodeList;

/*
 * Slots per kind (dumped as "a: ", "b: ", "c: " and "- " for list items):
 *   I_PROGRAM  list: items
 *   I_CONST    s: name          a: type          b: init expr
 *   I_STRUCT   s: name          list: I_FIELD
 *   I_FIELD    s: name          a: type
 *   I_FN       s: name  flag: unsafe  ct: compile-time (comptime fn)  a: return type  list: I_PARAM  b: S_BLOCK
 *   I_EXTERN   as I_FN, with b NULL
 *   I_PARAM    s: name          a: type, or T_LIFETIME for `: lifetime`
 *   I_CALL     a: E_CALL        (top-level compile-time call: include, comptime fn expansion, error)
 *   I_WHEN     a: cond          b: I_PROGRAM (then items)   c: I_PROGRAM or NULL (else items)
 *   I_LAW      s: name          a: domain type   b: body expr (bool, over x)
 *              c: E_SLICE (b lo, c hi) for `over T in lo..hi`, or NULL   (M5; prototype syntax)
 *              flag: 1 when the checker found a type error in it; such a law is not checked (R6-09)
 *   Every item and field may carry `pub` (field `pub`, dumped as " pub").
 *   I_CONST    also: c: X_UNSUPPORTED "const without type" (a is NULL then; gated)
 *   I_STRUCT   also: a: I_GENERICS "generic struct" (gated), b: I_WHERE (with no a, c: X_UNSUPPORTED "where clause")
 *   I_FN       also: c: X_UNSUPPORTED marker (gated) naming the first unmodelled part of the
 *              signature ("generic function", "where clause", "contract requires" ...), with its
 *              details in c->list (I_GENERICS, I_WHERE, I_CONTRACT); a missing `->` gives a: void.
 *              I_PARAM of a generic fn: a: T_NAME "type" (`T: type`), flag 1 (`const N: T`, a: type),
 *              flag 2 (`var x`), a NULL (type omitted); all are gated through the c marker.
 *   I_VAR      s: name   a: type   b: init or NULL                                 (gated: var global)
 *   I_ENUM     s: name   a: I_GENERICS or NULL  b: I_WHERE or NULL  list: I_VARIANT                   (gated: enum, enum with payload)
 *   I_VARIANT  s: name   list: payload types
 *   I_UNION    s: name   a: I_GENERICS or NULL  b: I_WHERE or NULL  list: I_FIELD                     (gated: union)
 *   I_TYPEDEF  s: name   a: I_GENERICS or NULL   b: type                           (gated: type alias)
 *   I_METHOD   s: type head name  a: I_GENERICS (head parameters) or NULL  b: I_FN (the method)  (gated: method)
 *   I_IMPORT   s: alias or NULL  a: E_CALL include/cinclude (a bare path is an E_STR argument)
 *                                                  (gated: use import; include with bare path)
 *   I_REQ      s: name   a: I_GENERICS  b: I_WHERE or NULL  list: I_EXTERN (`fn ...;`), I_LAWDECL  (gated: requirement)
 *   I_SATISFY  flag: unsafe  a: I_GENERICS or NULL  c: I_CONSTRAINT (requirement and types)
 *              b: I_WHERE or NULL  list: I_CONST, I_LAWDECL (a NULL), I_CONTRACT          (gated: satisfy)
 *   I_LAWDECL  s: name   list: I_PARAM   a: prop expr or NULL   b: I_DISCHARGE or NULL   (gated: law, grammar.md form)
 *   I_TEST     s: name string (quotes included)   a: S_BLOCK                       (gated: test item)
 *   I_EXPORT   s: name   a: I_FN   b: E_STR (the ABI string)                       (gated: export fn)
 *   I_FOREIGN_TYPE s: name   (`type Name;` in an extern block)                     (gated: foreign opaque type)
 *   I_PRAGMA   s: "pragma(name)"   list: arguments   flag: 1 for a file pragma (ends in `;`)  (gated)
 *   I_GENERICS s: what (set by the parser, e.g. "generic struct")  list: I_PARAM (as for fns, a: T_LIFETIME
 *              with list T_LIFE for `a: lifetime + b`)                             (gated)
 *   I_WHERE    list: I_CONSTRAINT
 *   I_CONSTRAINT s: requirement path   list: types   (`T: R` is R(T))
 *   I_CONTRACT s: "requires" | "ensures" | "by"   a: expr, closure, or I_DISCHARGE
 *   I_DISCHARGE s: "proof" | "test" | "assume" | "check"   a: E_ID, E_STR, or (test) the domain:
 *              E_SLICE lo..hi, E_CALL all() or sample(e)
 *   T_NAME     s: name
 *   T_CTOR     s: ctor name     a: inner type   b: T_LIFE or NULL
 *   T_SLICE    a: element type
 *   T_ARRAY    a: length expr   b: element type
 *   T_LIFE     s: lifetime name
 *   T_LIFETIME (no slots)
 *   T_QUAL     s: dotted path "m.T"                                   (gated: qualified type name)
 *   T_APP      s: name  list: type_args (type, T_LIFE, const expr, T_DYN)   (gated: generic type application)
 *   T_TUPLE    list: element types (two or more)                      (gated: tuple type)
 *   T_FN       list: parameter types  a: result type                  (gated: function type)
 *   T_RESULT   a: ok type  b: error type  (`T or E`)                  (gated: result type)
 *   T_HOLE     (no slots)  `_` as a type or type argument             (gated: type hole)
 *   T_CONST    a: pointee  (`const T`, Q120)                          (gated: const pointee)
 *   T_DYN      list: path names, T_LIFE "static" (`R + Send`)          (gated: dyn bound)
 *   T_CTOR forms made by the type parser: own ptr gc ref mut (prefix or call) and slice slice_mut
 *              array (call) with one type argument, ref/mut/slice/slice_mut with a leading lifetime;
 *              `&T` = ref(T), `^T` = mut(T), `^[]T` = slice_mut(T); `[]T` is T_SLICE.
 *   E_NUM      s: literal text
 *   E_STR      s: literal text, quotes included
 *   E_BOOL     s: "1" or "0"
 *   E_NULL     (no slots)
 *   E_ID       s: name
 *   E_UN       s: op            a: operand
 *   E_BIN      s: op            a: lhs   b: rhs
 *   E_CAST     a: expr          b: type
 *   E_DOT      s: field name    a: base
 *   E_INDEX    a: base         b: index
 *   E_SLICE    a: base  b: lo or NULL  c: hi   s: ".." or "..="
 *   E_CALL     a: callee        list: args
 *   E_QUOTE    a: S_BLOCK body (quote { ... })
 *   E_SPLICE   a: E_ID name     ($name)
 *   E_LAMBDA   s: parameter     a: S_BLOCK body ((p) => { ... })
 *   E_ARRLIT   b: T_ARRAY or NULL   list: elements   flag: 1 when spliced or inferred
 *   E_SLIT     s: struct name       list: E_FINIT (spec 4.3a struct literal)
 *   E_FINIT    s: field name        a: value
 *   S_BLOCK    list: statements
 *   S_DECL     s: name  flag: 1 for var   a: type or NULL   b: init or NULL (`var x: T;`, language.md 6.1;
 *              the checker rejects a const or untyped one, and models no zero initialisation yet)
 *   S_RETURN   a: expr or NULL   flag: 1 for a function body's tail expression (`{ ...; e }`)
 *   S_WHILE    a: cond          b: S_BLOCK
 *   S_IF       a: cond  b: then S_BLOCK  c: else S_BLOCK or NULL
 *   S_MATCH    a: scrutinee     list: S_ARM
 *   S_ARM      s: "default" or integer text   a: S_BLOCK   b: X_PAT for any other pattern (s NULL; gated)
 *   S_UNSAFE   a: S_BLOCK
 *   S_ASSIGN   s: "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=" or ">>="   a: lhs   b: rhs
 *   S_EXPR     a: expr          flag: 2 for a quote's tail expression (no ';')
 *   S_FOR      s: variable  a: lo  c: hi (exclusive)  b: S_BLOCK
 *   S_WHEN     a: cond  b: S_BLOCK  c: S_BLOCK or NULL
 *   S_BREAK    (no slots)   unlabelled `break;`
 *   S_CONTINUE (no slots)   unlabelled `continue;`
 *   S_ARM      also: c: X_UNSUPPORTED "match guard" (a: guard) or "expression arm" (a is then an S_BLOCK
 *              holding one S_EXPR)                                                       (gated)
 *   Gated statements (X_UNSUPPORTED, s: name): "block tail value" (a: expr), "tuple destructuring" and
 *              "wildcard binder" (let with such a binder; a: type, b: init, list: binder names),
 *              "labelled break"/"labelled continue" (a: E_ID), "defer" (a: E_ID or NULL, b: block),
 *              "scope" (a: timeout expr or NULL, b: block), "goto" (a: E_ID), "asm" (list: E_STR, args),
 *              "local item" (a: item), "label"/"loop label" (a: E_ID, b: stmt), "decreases" (a: loop,
 *              b: measure), "C-style for" (a: init, c: cond, list: step, b: body), "inclusive range for"
 *              and "for over an iterator" (a: S_FOR with c = hi or NULL).
 *   X_UNSUPPORTED  s: construct name (a, b: the parsed operands, for the dump only)
 *   X_OR       a: lhs   b: fallback expr           (`a or b`, level 11; gated as E499)
 *   X_OR_ELSE  a: lhs   s: binder or NULL  b: S_BLOCK   (`a or else [(p)] { }`; gated as E499)
 *   X_TRY      a: operand                          (`e?`; gated as E499)
 *   G7 (all gated as E499; the name in parentheses):
 *   X_TUPLE    list: elements (two or more)                                  (tuple)
 *   X_CLOSURE  list: I_PARAM (s: name, a: type or NULL, flag 2: `var`)  a: result type or NULL
 *              b: body (S_BLOCK, or an expression)
 *              c: X_UNSUPPORTED "closure captures" (list: E_ID move, E_UN & or ^ over E_ID) or NULL (closure)
 *   X_TYPEARG  a: type          a call argument that can only be a type: `[]u8`, `[N]T`, `_`, `(A) -> B`,
 *                               `&[]T` (Q109)                                (type argument)
 *   X_GSLIT    a: E_CALL (`Map(K, V)`) or E_DOT path (`m.Point`)  list: E_FINIT
 *              s: "generic struct literal" or "qualified struct literal"
 *   X_MCALL    a: receiver  s: method name  list: args   (`x.m(args)`)         (method call)
 *   X_START    a: expr                                                         (start)
 *   X_SPAWN    a: expr                                                         (spawn)
 *   X_SELECT   list: X_SELARM                                                  (select)
 *   X_SELARM   s: "timeout" | "cancelled" | "default" | NULL (recv/send)  a: X_PAT or NULL
 *              b: op expression (the call) or the timeout duration   c: S_BLOCK
 *   X_DYNLIST  list: elements        (`list[...]`, dynamic files only)         (dynamic list literal)
 *   X_DYNMAP   list: E_FINIT (s NULL, a: key, b: value)  (`map{...}`)           (dynamic map literal)
 *   X_PAT      s: "_" | "lit" | "range" | "name" | "variant" | "struct" | "tuple" | "or"
 *              lit: a literal expr   range: a lo, b hi   name/variant/struct: a: E_ID (dotted path text in s)
 *              variant/tuple/or: list: sub-patterns   struct: list: X_PAT (s: field name, a: its pattern,
 *              NULL for the shorthand `f`), flag 1 when `..` ends the list
 *              (match arm: S_ARM.b; select arm: X_SELARM.a)                    (pattern)
 *   Other gated expressions reuse X_UNSUPPORTED with a: the statement node: "if expression",
 *   "match expression", "block expression", "unsafe block expression", "when expression", "scope".
 */
struct Node {
    Kind kind;
    int line;
    const char *file;
    const Org *org;          /* set on nodes spliced from a quote */
    const char *s;
    int flag;
    int ct;                  /* I_FN: compile-time function */
    int pub;                 /* declared `pub` (grammar.md vis); the prototype has one unit, so nothing reads it */
    int variadic;            /* I_EXTERN: declared with `...` after its fixed parameters (spec 13.3) */
    Node *a, *b, *c;
    NodeList list;
    const struct Type *ty;   /* set by the type checker on expressions, type nodes, S_DECL; read by lowering */
};

Node *node_new(Arena *ar, Kind k, int line);
Node *node_clone(Arena *ar, const Node *n, const Org *org);
void list_push(Arena *ar, NodeList *l, Node *n);
void ast_dump(FILE *fp, const Node *n);
void diag_print(FILE *fp, const char *file, const Diag *d);
/* Prints E499 for the first X_UNSUPPORTED node under n (a construct the back end does not model)
   and returns 1, or returns 0 when there is none. Callers run it before anything executes or lowers n. */
int ast_gate(const Node *n, const char *file, FILE *err);

#endif
