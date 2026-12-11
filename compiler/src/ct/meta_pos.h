#ifndef SC_CT_META_POS_H
#define SC_CT_META_POS_H

#include "base.h"
#include "syntax/ast.h"
#include "srcmap.h"

/* M2e e12: spec/lib/meta.md §5.6, call-site positions and source text.
 *
 * column() is the call-site column of the expansion, in the same unit as
 * file()/line() (ct_builtin.c) and diagnostics: srcmap_linecol of the call
 * position, 1-based, a UTF-8 byte offset within the line.  text_of(e) renders
 * a token argument from its first token to its last, comments dropped by the
 * lexer and each whitespace run collapsed to one space; a value with no
 * source text renders its tokens separated by single spaces.
 *
 * ct_meta_text_of is the shared renderer (meta_assert.c composes E601
 * messages with it).  It returns 0 and fills OUT with a CV_STR, or 1 after a
 * diagnostic. */

typedef struct CtCtx CtCtx;
typedef struct CtVal CtVal;

void ct_register_meta_pos(void);
int  ct_meta_text_of(CtCtx *, const CtVal *, CtVal *);
/* The start of the node's source text (the left edge of its subtree). */
Pos  ct_meta_text_pos(const Node *);

#endif
