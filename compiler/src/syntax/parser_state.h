#ifndef SC_SYNTAX_PARSER_STATE_H
#define SC_SYNTAX_PARSER_STATE_H

#include <setjmp.h>
#include "ast.h"
#include "parser.h"

typedef struct NodeBuf { const Node **v; uint32_t n, cap; } NodeBuf;   /* scratch, in p->tmp */

typedef struct Parser {
    Ast *ast;  Arena *tmp;                  /* tmp: scratch arena, freed at exit */
    const ParseOpts *opts;
    const Token *t;  uint32_t n, i;         /* token array and cursor */
    const uint32_t *close;                  /* close[i] = index of the partner of bracket token i, UINT32_MAX if none */
    FileId file;  OriginId org;
    uint8_t splices;                        /* parse_tokens: NK_SPLICE allowed */
    uint8_t nostruct;                       /* cond_expr: a '{' after the expression opens the block (Q103) */
    uint8_t guard;                          /* inside a match guard: `(x) =>` ends the guard */
    uint8_t dynamic;                        /* list[ and map{ are literals (Q101) */
    uint8_t in_extern, in_req, in_ct_fn;    /* member/operation contexts for E116/E117 */
    uint8_t need_fstr_meta;                 /* at least one postponed f-string fold needs std/meta */
    uint8_t need_fstr_io;                   /* a sink optimization needs std/io */
    void *fstr_info;                        /* FStrInfo list from p_fstring (parser tmp arena) */
    uint8_t first_item;                     /* the next item is the first of the file (file pragma) */
    const Node *paren;                      /* last NF_PAREN expression, for &(a[i..j]) */
    unsigned depth;                         /* nesting guard, 256 */
    struct Recover *rec;                    /* innermost recovery point; p_fail longjmps to it */
    unsigned nerr;  uint32_t last_err_tok;  /* cascade suppression */
    DiagId last_diag;                       /* last reported diagnostic, for the final note */
    uint8_t fatal;                          /* max_errors reached: abort the file */
    uint8_t consumed;                       /* a token was taken since the last recovery */
    uint8_t allow_assign;                   /* statement position: one assignment is allowed */
    uint8_t no_or_type;                     /* after `as`: no `T or E` */
    uint8_t extern_block;                   /* inside extern "C" { }: bodiless fns are foreign */
    uint8_t item_unsafe;                    /* the item being parsed had a leading `unsafe` */
    uint8_t item_block;                     /* inside an item-level `when` branch (imports allowed) */
} Parser;

/* -- parse_recover.c: recovery points (Requirement 30) -- */
typedef enum SyncSet { SYNC_ITEM, SYNC_STMT, SYNC_LIST } SyncSet;
typedef struct Recover {
    jmp_buf jb; struct Recover *up; SyncSet set; uint32_t close;
    /* close: index of the closing bracket bounding the skip.
       The parser state a failed region may have changed is saved here and put
       back by p_rec_pop, because a p_fail longjmp skips every p_leave and
       every flag restore on the way out: the nesting depth leaked, so a file
       with one deep bad expression could exhaust the 256 guard for the rest of
       the file, and a flag set inside the region (nostruct, guard,
       allow_assign, no_or_type, in_req, item_unsafe, in_extern) stayed set
       (SY-H7). */
    unsigned depth;
    uint8_t nostruct, guard, allow_assign, no_or_type, in_req, item_unsafe, in_extern, item_block;
} Recover;
/* Use: p_rec_push(p, &r, s, cl); if (setjmp(r.jb) == 0) {...; p_rec_pop(p, &r); } else { n = p_recover(p, &r); }
   (two statements; setjmp only as the whole `if` condition compared with 0, C11 7.13.1.1).
   Rule: state changed inside the region lives in Parser or the arena; a local changed after setjmp
   and read after the jump must be volatile. */
void p_rec_push(Parser *p, Recover *r, SyncSet s, uint32_t close);
void p_rec_pop(Parser *p, Recover *r);
const Node *p_recover(Parser *p, Recover *r);    /* after the jump: pop r, skip to the sync set, return NK_ERROR */
bool p_should_report(Parser *p);                 /* cascade rule; also counts max_errors */

/* -- parse_core.c: cursor, errors, helpers -- */
const Token *p_peek(Parser *p);                   const Token *p_peekn(Parser *p, uint32_t k);
const Token *p_take(Parser *p);                   const Token *p_prev(Parser *p);
bool p_at(Parser *p, Punct id);                   bool p_at_kw(Parser *p, Kw id);
bool p_at_word(Parser *p, Sym word);              /* contextual identifier */
bool p_accept(Parser *p, Punct id);               bool p_accept_kw(Parser *p, Kw id);
const Token *p_expect(Parser *p, Punct id);       const Token *p_expect_kw(Parser *p, Kw id);
Sym p_ident(Parser *p);                           /* identifier, E113 if reserved, E114 otherwise */
_Noreturn void p_fail(Parser *p, unsigned code, const Token *at, const char *fmt, ...);  /* reports if p_should_report, then longjmps to p->rec */
_Noreturn void p_unexpected(Parser *p, const char *want);          /* E114 "expected WANT, found TOK" */
void p_check_foreign_word(Parser *p, const Token *t);              /* E113 let/impl/trait/case/do */
Node *p_node(Parser *p, NodeKind k, const Token *start);           /* allocates in the Ast arena, assigns id and span.lo */
Node *p_node_at(Parser *p, NodeKind k, uint32_t lo);
const Node *p_end(Parser *p, Node *n);                             /* span.hi = end of last consumed token; returns n */
void p_buf_push(Parser *p, NodeBuf *b, const Node *n);
NodeList p_freeze(Parser *p, NodeBuf *b);                          /* copy into the Ast arena */
void p_enter(Parser *p);  void p_leave(Parser *p);                 /* depth guard */

/* -- parse_import.c -- */
const Node *p_import(Parser *p);                  /* at include/cinclude or use */
bool p_import_ahead(Parser *p);

/* -- parse_ct.c -- */
const Node *p_when(Parser *p, ParseCat cat);       /* at `when`; expression position requires else (E114) */
const Node *p_quote(Parser *p);                    /* at `quote` */
const Node *p_toktree(Parser *p);
const Node *p_toktree_delim(Parser *p, Punct open_p);                  /* at `{`: balanced token tree, E104; consumes the braces */
const Node *p_splice(Parser *p);                   /* at TK_SPLICE: E103 unless p->splices */

/* -- parse_type.c, parse_targ.c -- */
const Node *p_type(Parser *p);                     /* grammar `type` */
const Node *p_cast_type(Parser *p);                /* type after `as`: no `T or E` (Open question 2) */
const Node *p_path(Parser *p);                     /* NK_PATH */
const Node *p_type_arg(Parser *p);                 /* one type_arg: type | lifetime | const_expr | dyn_bound */
NodeList p_type_args(Parser *p);                   /* after `(`, up to and including `)` */
bool p_type_start(const Token *t);                 /* can begin a type */

/* -- parse_bin.c, parse_unary.c, parse_primary.c -- */
const Node *p_expr(Parser *p);                     /* grammar `expr` (struct literals allowed) */
const Node *p_cond_expr(Parser *p);                /* expr_nostruct */
const Node *p_lor_level(Parser *p);                /* range_bound */
const Node *p_unary(Parser *p);                    /* prefix_level */
const Node *p_postfix(Parser *p);                  /* postfix_level */
const Node *p_primary(Parser *p);

/* -- parse_array.c, parse_closure.c, parse_args.c, parse_select.c -- */
const Node *p_array_lit(Parser *p);                /* at `[` */
const Node *p_dyn_list(Parser *p);                 /* `[e, ...]` in a dynamic file */
const Node *p_dyn_map(Parser *p);                  /* `{ k: v, ... }` in a dynamic file */
const Node *p_paren(Parser *p);                    /* at `(`: grouping | tuple | closure */
const Node *p_closure_at(Parser *p);               /* at the `(` of a known closure */
bool p_closure_ahead(Parser *p);                   /* the group at `(` is followed by use / -> / => */
NodeList p_args(Parser *p);                        /* after `(`, up to and including `)` */
const Node *p_arg_term(Parser *p);
const Node *p_select(Parser *p);                   /* at `select` followed by `{` */
const Node *p_fstring(Parser *p);                  /* at TK_FSTRING */
bool p_has_fstring(Parser *p);
const Node *p_fstring_import(Parser *p, const char *alias, const char *path);
void p_fstring_sink_optimize(Parser *p, NodeBuf *items);

/* -- parse_pat.c -- */
const Node *p_pattern(Parser *p);                  /* or_pattern */
const Node *p_binder(Parser *p);                   /* ident | _ | (binder,...) | path { f,.. } (grammar.md 2.6) */

/* -- parse_block.c, parse_stmt.c, parse_if.c, parse_loop.c -- */
const Node *p_block(Parser *p);                    /* `{ stmts [tail] }` */
const Node *p_item_block(Parser *p);               /* item-level when branch: block with imports */
const Node *p_fn_body(Parser *p);
const Node *p_stmt(Parser *p);                     /* one statement (items included); NULL for `;` */
const Node *p_if(Parser *p);                       /* at `if` */
const Node *p_match(Parser *p);                    /* at `match` */
const Node *p_while(Parser *p);   const Node *p_for(Parser *p);   /* at the keyword */
const Node *p_decreases(Parser *p);                /* optional; NULL if absent */

/* -- parse_item.c, parse_gen.c, parse_decl.c, parse_fn.c, parse_contract.c, parse_req.c -- */
const Node *p_file(Parser *p);
const Node *p_item(Parser *p);                     /* { item_pragma } item_body */
const Node *p_item_body(Parser *p, bool pub);
const Node *p_generics(Parser *p);                 /* `( generic_param,...)` */
const Node *p_req_generics(Parser *p);             /* protocol params: may prefix `out` on a type param */
const Node *p_gparam(Parser *p);
const Node *p_where(Parser *p);                    /* NULL if no `where` */
const Node *p_type_head(Parser *p);
const Node *p_struct(Parser *p, bool pub);  const Node *p_enum(Parser *p, bool pub);
const Node *p_union(Parser *p, bool pub);   const Node *p_type_alias(Parser *p, bool pub);
const Node *p_fn(Parser *p, bool pub, bool ct);     /* fn, comptime fn (or fn @ alias), method, foreign, export */
NodeList p_params(Parser *p);                      /* after `(`, up to and including `)` */
NodeList p_param_list(Parser *p);                  /* the parameter list without its parentheses */
const Node *p_constraint(Parser *p);               /* one where-clause constraint */
const Node *p_arm(Parser *p);                      /* one match arm (also parse_tokens PC_ARMS) */
void p_contracts(Parser *p, NodeBuf *out);         /* { requires | ensures | by } */
const Node *p_discharge(Parser *p);
const Node *p_requirement(Parser *p, bool pub);
const Node *p_satisfy(Parser *p);   bool p_satisfy_ahead(Parser *p, uint32_t k);
const Node *p_extern_block(Parser *p);

#endif
