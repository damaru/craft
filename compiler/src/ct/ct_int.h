#ifndef SC_CT_CT_INT_H
#define SC_CT_CT_INT_H

/* Internal interfaces shared by the M2d compile-time files. */

#include "base.h"
#include "base/diag.h"
#include "strbuf.h"
#include "syntax/parser.h"
#include "ct.h"
#include "value.h"
#include "sema/hir.h"

struct CtCtx {
    Sema *sema;
    HirUnit *unit;
    HirScope *scope;                            /* the caller scope the expansion builds in */
    HirScope *block;                            /* body scope being interpreted (Q152) */
    uint32_t seq;
    uint64_t steps, budget;
    uint32_t depth, max_depth;
    uint32_t eval_depth, max_eval_depth;        /* meta.eval nesting (E616) */
    OriginId expand_org;                        /* the enclosing expansion's origin (meta.parse parent) */
    HirDef *fn;                                 /* the function being interpreted */
    struct CtFrame { HirDef *fn; Pos call; const Node *call_node; } *frames;
    uint32_t nframes, capframes;
    bool trapping;                              /* a trap already reported */
    struct CtBind { HirDef *def; const CtVal *val; } *binds;
    uint32_t nbinds, capbinds;
    const CtVal *ret; bool returned, broke, continued;
    /* Recoverable failure (ISS-147, std/meta `try_eval`).  An active attempt
       records the trap it caught here instead of reporting it; ct_catch_end
       restores the state the attempt started from.  Fuel and depth exhaustion
       are NOT catchable: they report E600 through sema_diag, never ct_trap, so
       ct_catch_end sees the diagnostic count grow and lets the compile fail. */
    struct CtCatch {
        size_t nerr0;                   /* diags error count at entry */
        bool failed;                    /* a ct_trap was caught */
        bool trapping0;                 /* cx->trapping at entry */
        uint32_t mark;                  /* binding mark (ct_bind_mark) */
        HirScope *block, *scope;
        HirDef *fn;
        const CtVal *ret;
        bool returned, broke, continued;
        uint32_t seq;
        char msg[512];                  /* the inner diagnostic's text */
    } *catches;
    uint32_t ncatches, capcatches;
    char last_error[512];               /* the last recovered failure's text */
    bool has_last_error;
};

struct CtCall { const CtIntrinsic *in; const CtVal *const *args; uint32_t nargs; Pos pos;
                const HirDef *def; /* callee, or the const evaluated (ct_const_intrinsic) */
                const Node *node; /* the call's AST node, when a call expression was evaluated */ };
struct CtArg { HirDef *param; const CtVal *val; };

CtVal *ctv_new(CtCtx *cx, CtKind k);
CtVal *ctv_int(CtCtx *cx, int64_t v, int bits, bool sgn);
CtVal *ctv_bool(CtCtx *cx, bool b);
CtVal *ctv_copy(CtCtx *cx, const CtVal *v);
bool   ctv_eq(const CtVal *a, const CtVal *b);

/* Recovery (ISS-147).  ct_catch_begin opens an attempt; ct_catch_end closes it
 * and returns 1 when the attempt failed and was recovered (last_error holds the
 * inner diagnostic's text), 0 when it succeeded, and -1 when a diagnostic the
 * compiler must keep was reported (E600 fuel/depth, a type error) -- the caller
 * then lets the failure propagate. */
bool ct_catch_begin(CtCtx *cx);
int  ct_catch_end(CtCtx *cx, int rc);
int ct_step(CtCtx *cx, Pos at);                 /* 1 when the budget is exhausted (E600 already reported) */
/* Charge N output nodes against the current expansion tree's --ct-nodes
 * budget (E617), shared by meta.Tokens.push/extend and expansion output. */
int ct_expand_charge_nodes(Sema *s, uint64_t n, Sym macro, Pos at);
/* Q153: the position of the outermost call in run-time code of the expansion
 * that produced the current intrinsic call, or the call's own position when no
 * expansion produced it (file(), line(), meta.column()). */
Pos  ct_call_site_pos(CtCtx *cx, const CtCall *call);
/* meta.parse: lex and parse TEXT as one fragment of PCAT in a synthetic
 * virtual file, with splices and compiler-unit declarations off; the result
 * is a CV_TOKEN with a fresh hygiene origin whose definition site is the
 * enclosing `comptime fn`'s defining unit (or CX->scope outside a body).
 * Reports E614 at AT and returns 1 on failure. */
int ct_parse_text(CtCtx *cx, const char *text, size_t len, int pcat, Pos at, CtVal *out);
int ct_frame_push(CtCtx *cx, HirDef *fn, Pos call, const Node *call_node);
void ct_frame_pop(CtCtx *cx);
void ct_trap(CtCtx *cx, unsigned code, Pos at, const char *fmt, ...);

int ct_arith_bin(CtCtx *cx, uint32_t op, const CtVal *a, const CtVal *b, Pos at, CtVal **out);
int ct_arith_un(CtCtx *cx, uint32_t op, const CtVal *a, Pos at, CtVal **out);
int ct_cast(CtCtx *cx, const CtVal *v, int bits, bool sgn, Pos at, CtVal **out);
bool ct_int_name(Sema *s, const char *name, int *bits, bool *sgn);
bool ct_int_prim(Sema *s, const HirTy *t, int *bits, bool *sgn);

CtCtx *ct_ctx_new(Sema *, HirUnit *, HirScope *, uint32_t seq);
void   ct_ctx_free(CtCtx *);
void   ct_bind(CtCtx *, HirDef *, const CtVal *);
const CtVal *ct_lookup(CtCtx *, HirDef *);
uint32_t ct_bind_mark(CtCtx *);
void   ct_bind_release(CtCtx *, uint32_t mark);

int ct_eval_expr_ct(CtCtx *, const HirExpr *, const CtVal **out);
int ct_eval_stmt_ct(CtCtx *, const HirStmt *);
int ct_eval_block_ct(CtCtx *, const HirBlock *);
int ct_bind_pat(CtCtx *, const HirPat *, const CtVal *);
int ct_call_body(CtCtx *, HirDef *, const CtVal *const *args, uint32_t n, Pos call, const CtVal **out);
/* e22: the argument boundary of a compile-time call.  ct_call_args reads the
 * unevaluated argument expressions against FN's parameters: a `token` (or
 * token refinement) parameter is bound to the argument's syntax, a `T: type`
 * parameter to its HirTy, and everything else to its value.  The expansion
 * driver uses ct_arg_hirty (type argument -> HirTy) and ct_syntax_tok (a node
 * -> a token value, carrying its token run) so both boundaries agree. */
int   ct_call_args(CtCtx *, HirDef *, HirExpr *const *, uint32_t n, Pos call,
                   const CtVal ***out, uint32_t *outn);
/* A compile-time method intrinsic call (std/meta.Tokens.{new,push,...}).
 * SELF is the receiver for `x.m(args)`; NULL for a qualified call
 * `T.m(args)` whose explicit arguments include the receiver.  Returns 2 when
 * the method has no registered intrinsic. */
int   ct_method_call(CtCtx *, HirDef *, const CtVal *self,
                     HirExpr *const *, uint32_t n, Pos call, const CtVal **out);
HirTy *ct_arg_hirty(Sema *, HirScope *, const Node *arg);
/* A `T: type` argument written as a compile-time call (`type_of(x)`,
 * `underlying_of(E)`, a user `comptime fn` whose result is a type) is a type VALUE:
 * re-reading its syntax as a type names the callee itself and reports
 * "E308: 'type_of' is not a type".  Evaluate the argument as an expression
 * and, when it yields a CV_TYPE, bind that.  Returns 1 on a failure already
 * reported; *OUT is NULL otherwise, so the caller falls back to ct_arg_hirty. */
int ct_type_arg_value(CtCtx *, HirScope *, const Node *arg, const CtVal **out);
/* Build the HIR of a piece of syntax without expanding the `comptime fn` calls in it.
 * A `comptime fn` body is built with expansion suppressed, and the argument of
 * `type_of`/`try_eval` must be too: `type_of` types the expression rather than
 * running a macro in it, and `try_eval` runs it *inside* its catch. */
HirExpr *ct_hir_expr_unexpanded(Sema *, HirScope *, uint32_t seq, const Node *);
CtVal *ct_syntax_tok(CtCtx *, const Node *, int cat, uint32_t hyg, Pos pos);
/* Q152, the scope model of a `comptime fn` body.  The body is interpreted, never
 * typed, so nothing resolves its names until something builds a piece of its
 * syntax: an argument handed to an intrinsic (`type_of(x)`, `static_assert`,
 * `try_eval`), or the operand of `sizeof`.  That syntax was written in the
 * body, so it resolves in the body's innermost block (`cx->block`, holding the
 * body's DK_PARAMs and locals) and never in the caller scope the expansion
 * built the call site in.  `ct_syntax_scope` is that choice, and
 * `ct_arg_scope` prefers the definition site a token value carries. */
HirScope *ct_syntax_scope(CtCtx *cx);
HirScope *ct_arg_scope(Sema *s, CtCtx *cx, const CtVal *v);
/* The token run of a node's source text, position-padded: the fragment is
 * registered under the node's own path with the node's line and column, so a
 * diagnostic raised on one of the tokens names where it was written. */
TokSlice ct_lex_span(Sema *, const Node *);
const Node *ct_arg_node_in(Sema *, const Node *arg, int cat, int elem);
void ct_register_builtins(void);
int  enum_discs(Sema *, HirDef *);
void ct_register_target(void);
/* Evaluate a bodiless `const` of a compiler-provided unit from the CT
 * intrinsic registry (std/target's constants).  Returns 1 when D is not such
 * a constant (caller's ordinary path), 0 on success (*out set and cached),
 * -1 after a diagnostic. */
int  ct_const_intrinsic(CtCtx *cx, HirDef *d, const CtVal **out);

/* Quote templates (e02).  A cache is owned by the caller (e20 keeps one on the
 * HX_QUOTE node's ext); its entries live in the Sema arena.  ct_quote_parse_toks
 * is the shared boundary for list splices (e04) and rest parameters (e07): parse
 * one token run in CAT and report E605 at AT, naming ELEM when it is >= 0. */
typedef struct CtQuoteEntry CtQuoteEntry;
typedef struct CtQuoteCache { CtQuoteEntry *head; } CtQuoteCache;
const Node *ct_quote_template(Sema *, CtQuoteCache **, const Node *, int cat, Pos at);
const Node *ct_quote_parse_toks(Sema *, const Token *, uint32_t ntok, int cat, Pos at, int elem);
/* The same parse without the E605: a caller that has another reading of the
 * same tokens to try first (splice_seq.c) keeps a failure silent and reports
 * once, at the splice. */
const Node *ct_quote_try_toks(Sema *, const Token *, uint32_t ntok, int cat);
void        ct_quote_error(Sema *, Pos at, int cat, int elem);
const char *ct_parse_cat_name(int cat);
/* The category rules (expand_call.c) and the result category a `comptime fn` declared
 * (`-> expr`, `-> decl`, ...; 0 when the result type is not a refinement).
 * std/meta's category/fits intrinsics call the same two functions so a macro
 * author's decision matches the compiler's own (meta_cat.c, e23). */
int  ct_cat_class(int cat);
bool ct_cat_fits(int have, int want);
int  ct_declared_cat(Sema *, HirDef *fn);

/* Which arguments of an intrinsic are syntax rather than values (`token`,
 * `expr`, ...).  The declared parameter types cannot say so across an
 * interface, so the driver and the interpreter share this one table: a
 * `comptime fn` call made from inside another `comptime fn` binds exactly what the
 * expansion driver binds (expand_call.c, interp_call.c make_arg). */
bool ct_intrinsic_syntax_arg(const HirDef *callee, const char *fn, uint32_t i,
                             bool rest);
/* The complementary table: a refinement parameter whose argument the intrinsic
 * evaluates as a value (to_text, to_hex, from_bytes, embed, embed_str, and the
 * rest parts of concat).  Without it a `v: expr` declaration would be bound to
 * its syntax token by the refinement rule and the intrinsic's value check
 * would reject it. */
bool ct_intrinsic_value_arg(const char *fn, uint32_t i, bool rest);
/* ...and the subset that must stay raw syntax even when the argument names a
 * token value (`type_of`, `try_eval`): no evaluation and no token-value probe
 * at the argument boundary. */
bool ct_intrinsic_raw_arg(const char *fn, uint32_t i);
/* Template splicing (e03).  One CtSpliceBind per `$name`; a template node is
 * cloned with ENV->org and each NK_SPLICE is replaced by the bound value.
 * ENV->cat is the category the template was parsed in; ENV->call is the
 * call-site position used for nodes synthesised from a constant (a token
 * splice keeps the span of the node it carries).  ENV->in_quote false makes
 * any NK_SPLICE an E604. */
typedef struct CtSpliceBind { Sym name; const CtVal *val; } CtSpliceBind;
typedef struct CtSpliceEnv {
    OriginId org;
    Pos call;
    ParseCat cat;
    bool in_quote;
} CtSpliceEnv;

const Node *ct_splice_instantiate(Sema *, const Node *tmpl,
                                  const CtSpliceBind *binds, size_t nbinds,
                                  const CtSpliceEnv *env);
/* Instantiate a quote token carrying its own captured environment. */
const Node *ct_quote_instantiate_tok(Sema *, const CtVal *tok, int pcat, Pos at);

#endif
