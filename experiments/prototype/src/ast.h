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
    T_NAME, T_CTOR, T_SLICE, T_ARRAY, T_LIFE, T_LIFETIME,
    T_QUAL, T_APP, T_TUPLE, T_FN, T_RESULT, T_HOLE, T_CONST, T_DYN,
    E_NUM, E_STR, E_BOOL, E_NULL, E_ID, E_UN, E_BIN, E_CAST, E_DOT,
    E_INDEX, E_SLICE, E_CALL, E_QUOTE, E_SPLICE, E_LAMBDA, E_ARRLIT, E_SLIT, E_FINIT,
    S_BLOCK, S_DECL, S_RETURN, S_WHILE, S_IF, S_MATCH, S_ARM, S_UNSAFE,
    S_ASSIGN, S_EXPR, S_FOR, S_WHEN,
    X_UNSUPPORTED, X_OR, X_OR_ELSE, X_TRY,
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
 *   I_FN       s: name  flag: unsafe  ct: compile-time (fn @)  a: return type  list: I_PARAM  b: S_BLOCK
 *   I_EXTERN   as I_FN, with b NULL
 *   I_PARAM    s: name          a: type, or T_LIFETIME for `: lifetime`
 *   I_CALL     a: E_CALL        (top-level compile-time call: include, fn @ expansion, error)
 *   I_WHEN     a: cond          b: I_PROGRAM (then items)   c: I_PROGRAM or NULL (else items)
 *   I_LAW      s: name          a: domain type   b: body expr (bool, over x)
 *              c: E_SLICE (b lo, c hi) for `over T in lo..hi`, or NULL   (M5; prototype syntax)
 *              flag: 1 when the checker found a type error in it; such a law is not checked (R6-09)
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
 *   S_DECL     s: name  flag: 1 for var   a: type or NULL   b: init
 *   S_RETURN   a: expr or NULL
 *   S_WHILE    a: cond          b: S_BLOCK
 *   S_IF       a: cond  b: then S_BLOCK  c: else S_BLOCK or NULL
 *   S_MATCH    a: scrutinee     list: S_ARM
 *   S_ARM      s: "default" or integer text   a: S_BLOCK
 *   S_UNSAFE   a: S_BLOCK
 *   S_ASSIGN   s: "=", "+=" or "-="   a: lhs   b: rhs
 *   S_EXPR     a: expr          flag: 2 for a quote's tail expression (no ';')
 *   S_FOR      s: variable  a: lo  c: hi (exclusive)  b: S_BLOCK
 *   S_WHEN     a: cond  b: S_BLOCK  c: S_BLOCK or NULL
 *   X_UNSUPPORTED  s: construct name (a, b: the parsed operands, for the dump only)
 *   X_OR       a: lhs   b: fallback expr           (`a or b`, level 11; gated as E499)
 *   X_OR_ELSE  a: lhs   s: binder or NULL  b: S_BLOCK   (`a or else [(p)] { }`; gated as E499)
 *   X_TRY      a: operand                          (`e?`; gated as E499)
 */
struct Node {
    Kind kind;
    int line;
    const char *file;
    const Org *org;          /* set on nodes spliced from a quote */
    const char *s;
    int flag;
    int ct;                  /* I_FN: compile-time function */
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
