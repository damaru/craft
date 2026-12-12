#ifndef SC_CT_SPLICE_SEQ_H
#define SC_CT_SPLICE_SEQ_H

/* Sequence splices (Q152, M2e e04).  A `$xs` whose binding is a sequence of
 * tokens stands, in a sequence position, for zero or more elements.
 *
 * Option B: the splice infers the grammar of its elements from the list
 * position it lands in, never from a category stamped on the value by the
 * quote (or the argument) it came from.  A stamp is necessarily lossy -- `1 +
 * 2` is both an expression and a statement, and `PC_IDENT` fits every category
 * -- while the splice knows exactly where it lands.  Every position is
 * therefore re-parsed in that position's grammar, the whole run first (so the
 * grammar decides where one element ends and the next begins) and each element
 * on its own second (which is what a rest parameter's juxtaposed arguments
 * need).  An element that parses in neither reading is E605, reported at the
 * splice and naming the element's index.  A splice whose value carries no
 * category at all is treated the same way: the position supplies one.
 *
 * Elements are parsed through ct_quote_try_toks (quote.c), into a scratch Ast
 * whose node ids must not leak into the caller's tree; the returned nodes are
 * clones in SEMA's Ast (ast_splice_clone with origin 0).  Fragments are
 * position-padded (ISS-141): a re-lexed or wrapper-parsed element keeps the
 * file, line and column it was written at, so a diagnostic raised on it names
 * the real source location and never a synthetic path.
 *
 * Empty splice (Q152): a comma list may be empty where the grammar allows it.
 * A group the grammar requires non-empty -- the generic parameter group, the
 * `where` clause with its keyword, and the type-argument list of an applied
 * type -- is dropped when every element was spliced and the result is empty:
 * the caller removes the brackets or keyword (so `Pair($args)` becomes
 * `Pair`).  Elsewhere an empty splice is accepted only when the position's
 * empty form parses; when it does not, the normal E605 path reports it. */

#include "base.h"
#include "ct_int.h"
#include "syntax/ast.h"
#include "syntax/tok.h"

typedef enum CtSeqPos {
    CTSEQ_ARGS,          /* call arguments (comma list) */
    CTSEQ_TYPE_ARGS,     /* type arguments of an applied type (comma list) */
    CTSEQ_PARAMS,        /* generic parameter group (comma list) */
    CTSEQ_CONSTRAINTS,   /* `where` constraints (comma list) */
    CTSEQ_FIELD_INITS,   /* struct literal field initialisers (comma list) */
    CTSEQ_ARRAY_ELEMS,   /* array literal elements (comma list) */
    CTSEQ_TUPLE_ELEMS,   /* tuple elements (comma list) */
    CTSEQ_ARMS,          /* match arms (comma list) */
    CTSEQ_ITEMS,         /* items of a `decl` quote (juxtaposed) */
    CTSEQ_STMTS          /* statements of a block (juxtaposed) */
} CtSeqPos;

typedef struct CtSeqResult {
    NodeList nodes;      /* the grown array, in source order */
    bool ok;             /* false after a diagnostic has been reported */
    bool all_spliced;    /* every source element came from a splice */
    bool drop;           /* required group: caller removes brackets/keyword */
} CtSeqResult;

/* Comma list POS.  T/NT are the tokens of the list contents (without the
 * surrounding delimiters); a trailing TK_EOF is ignored. */
CtSeqResult ct_seq_comma(Sema *, CtSeqPos pos, const Token *t, uint32_t nt,
                         const CtSpliceBind *binds, size_t nbinds,
                         bool in_quote, Pos at);

/* Items of a `decl` quote.  T/NT are the tokens between the quote braces. */
CtSeqResult ct_seq_items(Sema *, const Token *t, uint32_t nt,
                         const CtSpliceBind *binds, size_t nbinds,
                         bool in_quote, Pos at);

/* Statements of a block.  T/NT are the tokens between the block braces. */
CtSeqResult ct_seq_stmts(Sema *, const Token *t, uint32_t nt,
                         const CtSpliceBind *binds, size_t nbinds,
                         bool in_quote, Pos at);

/* A value spliced in list position POS: a sequence of tokens, or a single
 * token value (which the position re-parses in its own grammar).  Each element
 * is parsed in POS's element grammar and the nodes are cloned into SEMA's Ast.
 * NAME is the splice's name (`$NAME`), used by the E605 message; AT is the
 * position of the splice in the template.  The empty rule is the empty rule of
 * the position. */
CtSeqResult ct_seq_expand(Sema *, CtSeqPos pos, const CtVal *seq, Pos at, Sym name);

#endif
