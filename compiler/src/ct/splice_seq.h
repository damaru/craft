#ifndef SC_CT_SPLICE_SEQ_H
#define SC_CT_SPLICE_SEQ_H

/* Sequence splices (Q152, M2e e04).  A `$xs` whose binding is a sequence of
 * tokens stands, in a sequence position, for zero or more elements.  Each
 * element is parsed in the category of the list position; an element that
 * does not parse is E605, naming its index (0-based within the splice).  A
 * name that does not resolve is E604 (SI-010), whatever the position.
 *
 * The entry points take the token run of one list position and return the
 * grown array of parsed nodes.  They are split by family, not by a mode
 * flag: a comma list splits at its top-level commas, while a juxtaposed
 * sequence (items of a `decl` quote, statements of a block) has no separator
 * and is re-parsed as a whole.  The two algorithms share only the splice
 * resolution and the per-element parse.
 *
 * Returned nodes are clones in SEMA's Ast (ast_splice_clone with origin 0):
 * ct_quote_parse_toks parses into a scratch Ast whose node ids must not leak
 * into the caller's tree.  Spans and NK_SPLICE nodes are preserved so a
 * later instantiation still substitutes them.
 *
 * Empty splice (Q152): a comma list may be empty where the grammar allows
 * it.  A group the grammar requires non-empty -- the generic parameter
 * group, the `where` clause with its keyword, and the type-argument list of
 * an applied type -- is dropped when every element was spliced and the
 * result is empty: the caller removes the brackets or keyword (so
 * `Pair($args)` becomes `Pair`).  Elsewhere an empty splice is accepted only
 * when the position's empty form parses; when it does not, the normal E605
 * path reports it. */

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

/* A sequence value (a rest slice, `children()`, an array) already bound to a
 * `$name` in list position POS: parse each element in POS's element grammar
 * and return the nodes, cloned into SEMA's Ast.  The empty rule is the same
 * as for a token run: a required group sets DROP, elsewhere the position's
 * empty form decides. */
CtSeqResult ct_seq_expand(Sema *, CtSeqPos pos, const CtVal *seq, Pos at);

#endif
