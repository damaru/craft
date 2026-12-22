#ifndef SC_SEMA_SEXP_H
#define SC_SEMA_SEXP_H

/* Interface s-expressions (`.crafti`).

   A document is a sequence of top-level forms.  A form whose first element
   is an atom beginning with `@` is a *section*; the reader records each
   section together with the exact source bytes it occupied, so a writer can
   reproduce a section it does not understand unchanged.

   Nodes allocated by the reader or by the `sexp_make_*` builders live in an
   Arena.  A node is owned by exactly one list; `next` links siblings. */

#include "arena.h"
#include "base.h"
#include "diag.h"
#include "strbuf.h"

typedef enum { SEXP_NONE = 0, SEXP_LIST, SEXP_ATOM, SEXP_STRING } SexpKind;

typedef struct SexpNode SexpNode;
struct SexpNode {
    SexpKind kind;
    uint32_t off, end;   /* byte span in the input text */
    const char *text;    /* atom spelling or decoded string bytes, NUL-terminated */
    uint32_t len;        /* byte length of text */
    SexpNode *kids;      /* first child of a list */
    SexpNode *next;      /* next sibling */
};

/* One top-level `(@name ...)` form.  `raw` points into the document text and
   covers the form from `(` through its matching `)`. */
typedef struct SexpSection {
    const char *name;    /* section name without the leading `@` */
    SexpNode *form;      /* the `(@name ...)` list */
    const char *raw;
    size_t rawlen;
} SexpSection;

typedef struct SexpDoc {
    Arena *arena;
    bool own_arena;
    const char *text;    /* borrowed; must outlive the document */
    size_t len;
    SexpNode *root;      /* document list; its kids are the top-level forms */
    SexpSection *secs;
    size_t nsec, capsec;
} SexpDoc;

/* Allocate a document with its own arena, or with a caller-owned arena that
   the document must not free. */
SexpDoc *sexp_doc_new(void);
SexpDoc *sexp_doc_new_in(Arena *);
void     sexp_doc_free(SexpDoc *);

/* Parse `text` (`len` bytes) into `doc`.  On malformed input reports one
   E114 error through `d` at the offending byte in `file` and returns NULL;
   otherwise returns the document list (kids are the top-level forms). */
SexpNode *sexp_read(SexpDoc *, Diags *, FileId, const char *text, size_t len);

/* Builders; the node and its text are allocated in `a`.  Atom text must be a
   valid bare atom (no whitespace, `(`, `)`, `;` or `"`).  `kids` are linked
   into one sibling chain, so a node cannot belong to two lists. */
SexpNode *sexp_make_atom(Arena *, const char *s);
SexpNode *sexp_make_string(Arena *, const char *bytes, size_t len);
SexpNode *sexp_make_list(Arena *, SexpNode *const *kids, size_t n);

/* Accessors; each returns NULL (or 0/false) when the node has another kind. */
SexpKind    sexp_kind(const SexpNode *);
SexpNode   *sexp_next(const SexpNode *);
SexpNode   *sexp_head(const SexpNode *list);
size_t      sexp_child_count(const SexpNode *list);
SexpNode   *sexp_child(const SexpNode *list, size_t i);
const char *sexp_atom_text(const SexpNode *, size_t *len_out);
const char *sexp_str_data(const SexpNode *, size_t *len_out);
bool        sexp_is_atom(const SexpNode *, const char *s);
bool        sexp_u64(const SexpNode *, uint64_t *out);   /* decimal or 0x hex */

/* Sections, in source order.  `sexp_section_find` returns the first match. */
size_t             sexp_section_count(const SexpDoc *);
const SexpSection *sexp_section_at(const SexpDoc *, size_t i);
const SexpSection *sexp_section_find(const SexpDoc *, const char *name);

/* Canonical writers.  `sexp_write_canonical` emits one line, single spaces
   between elements and minimal string escapes.  `sexp_write` emits a section
   form as `(@name` plus one two-space-indented record per line, and any other
   form canonically.  Neither appends a trailing newline. */
void sexp_write(Sb *, const SexpNode *);
void sexp_write_canonical(Sb *, const SexpNode *);

/* Write a section verbatim from its captured raw text, then a newline.  A
   section with no raw text is written with `sexp_write` instead. */
void sexp_write_section(Sb *, const SexpSection *);

#endif
