#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"

#define BLOCK_SZ (64 * 1024)

struct Block {
    Block *next;
    size_t cap;
    size_t used;
    unsigned char data[];
};

void die(const char *msg)
{
    fprintf(stderr, "safec: %s\n", msg);
    exit(2);
}

void *arena_alloc(Arena *ar, size_t n)
{
    Block *b = ar->head;
    size_t cap;

    n = (n + 7) & ~(size_t)7;
    if (!b || b->cap - b->used < n) {
        cap = n > BLOCK_SZ ? n : BLOCK_SZ;
        b = malloc(sizeof *b + cap);
        if (!b)
            die("out of memory");
        b->next = ar->head;
        b->cap = cap;
        b->used = 0;
        ar->head = b;
    }
    b->used += n;
    return b->data + b->used - n;
}

char *arena_strndup(Arena *ar, const char *p, size_t n)
{
    char *s = arena_alloc(ar, n + 1);

    memcpy(s, p, n);
    s[n] = '\0';
    return s;
}

void arena_free(Arena *ar)
{
    Block *b = ar->head;

    while (b) {
        Block *next = b->next;
        free(b);
        b = next;
    }
    ar->head = NULL;
}

Node *node_new(Arena *ar, Kind k, int line)
{
    Node *n = arena_alloc(ar, sizeof *n);

    memset(n, 0, sizeof *n);
    n->kind = k;
    n->line = line;
    return n;
}

/* Deep copy for splicing: the copy has no type annotations and carries org.
 * An untyped array literal becomes a spliced one (flag 1), which the checker accepts. */
Node *node_clone(Arena *ar, const Node *n, const Org *org)
{
    Node *c;

    if (!n)
        return NULL;
    c = node_new(ar, n->kind, n->line);
    c->file = n->file;
    c->org = org;
    c->s = n->s;
    c->flag = n->flag;
    c->ct = n->ct;
    c->pub = n->pub;
    if (n->kind == E_ARRLIT && !n->b)
        c->flag = 1;
    c->a = node_clone(ar, n->a, org);
    c->b = node_clone(ar, n->b, org);
    c->c = node_clone(ar, n->c, org);
    for (int i = 0; i < n->list.n; i++)
        list_push(ar, &c->list, node_clone(ar, n->list.v[i], org));
    return c;
}

char *read_text(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    size_t cap = 4096;
    size_t n = 0;
    char *buf;

    if (!f)
        return NULL;
    buf = malloc(cap);
    if (!buf)
        die("out of memory");
    for (;;) {
        size_t k;

        if (cap - n < 2) {
            cap *= 2;
            buf = realloc(buf, cap);
            if (!buf)
                die("out of memory");
        }
        k = fread(buf + n, 1, cap - n - 1, f);
        n += k;
        if (k == 0)
            break;
    }
    buf[n] = '\0';
    if (ferror(f)) {
        fclose(f);
        free(buf);
        return NULL;
    }
    fclose(f);
    *len = n;
    return buf;
}

void list_push(Arena *ar, NodeList *l, Node *n)
{
    if (l->n == l->cap) {
        int cap = l->cap ? 2 * l->cap : 4;
        Node **v = arena_alloc(ar, sizeof *v * (size_t)cap);

        if (l->n)
            memcpy(v, l->v, sizeof *v * (size_t)l->n);
        l->v = v;
        l->cap = cap;
    }
    l->v[l->n++] = n;
}

static const char *const KIND_NAME[N_KINDS] = {
    [I_PROGRAM] = "program", [I_CONST] = "const", [I_STRUCT] = "struct",
    [I_FIELD] = "field", [I_FN] = "fn", [I_EXTERN] = "extern",
    [I_PARAM] = "param",
    [T_NAME] = "type-name", [T_CTOR] = "ctor", [T_SLICE] = "slice-of",
    [T_ARRAY] = "array-of", [T_LIFE] = "lifetime-arg",
    [T_LIFETIME] = "lifetime-param",
    [T_QUAL] = "qualified-type", [T_APP] = "type-app", [T_TUPLE] = "tuple-type",
    [T_FN] = "fn-type", [T_RESULT] = "result-type", [T_HOLE] = "type-hole",
    [T_CONST] = "const-type", [T_DYN] = "dyn-bound",
    [E_NUM] = "num", [E_STR] = "str", [E_BOOL] = "bool", [E_NULL] = "null",
    [E_ID] = "id", [E_UN] = "unary", [E_BIN] = "binary", [E_CAST] = "cast",
    [E_DOT] = "field-access", [E_INDEX] = "index", [E_SLICE] = "slice-range",
    [E_CALL] = "call",
    [I_CALL] = "toplevel-call", [I_WHEN] = "when-items", [I_LAW] = "law",
    [I_VAR] = "var", [I_ENUM] = "enum", [I_UNION] = "union", [I_TYPEDEF] = "type-alias",
    [I_METHOD] = "method", [I_IMPORT] = "import", [I_REQ] = "requirement", [I_SATISFY] = "satisfy",
    [I_LAWDECL] = "law-decl", [I_TEST] = "test", [I_EXPORT] = "export", [I_FOREIGN_TYPE] = "foreign-type",
    [I_PRAGMA] = "pragma", [I_GENERICS] = "generics", [I_VARIANT] = "variant", [I_WHERE] = "where",
    [I_CONSTRAINT] = "constraint", [I_CONTRACT] = "contract", [I_DISCHARGE] = "discharge",
    [E_QUOTE] = "quote", [E_SPLICE] = "splice", [E_LAMBDA] = "lambda",
    [E_ARRLIT] = "array-literal",
    [E_SLIT] = "struct-literal", [E_FINIT] = "field-init",
    [S_BLOCK] = "block", [S_DECL] = "decl", [S_RETURN] = "return",
    [S_WHILE] = "while", [S_IF] = "if", [S_MATCH] = "match", [S_ARM] = "arm",
    [S_UNSAFE] = "unsafe", [S_ASSIGN] = "assign", [S_EXPR] = "expr-stmt",
    [S_FOR] = "for", [S_WHEN] = "when", [S_BREAK] = "break", [S_CONTINUE] = "continue",
    [X_UNSUPPORTED] = "unsupported",
    [X_OR] = "or-fallback", [X_OR_ELSE] = "or-else-handler", [X_TRY] = "try",
    [X_TUPLE] = "tuple", [X_CLOSURE] = "closure", [X_TYPEARG] = "type-arg", [X_GSLIT] = "gen-struct-literal",
    [X_MCALL] = "method-call", [X_START] = "start", [X_SPAWN] = "spawn", [X_SELECT] = "select",
    [X_SELARM] = "select-arm", [X_DYNLIST] = "dyn-list", [X_DYNMAP] = "dyn-map", [X_PAT] = "pattern",
};

static void dump_node(FILE *fp, const Node *n, int depth, const char *label)
{
    fprintf(fp, "%*s%s%s", 2 * depth, "", label, KIND_NAME[n->kind]);
    if (n->s)
        fprintf(fp, " %s", n->s);
    if (n->pub)
        fprintf(fp, " pub");
    if (n->flag)
        fprintf(fp, " flag=%d", n->flag);
    fputc('\n', fp);
    if (n->a)
        dump_node(fp, n->a, depth + 1, "a: ");
    if (n->b)
        dump_node(fp, n->b, depth + 1, "b: ");
    if (n->c)
        dump_node(fp, n->c, depth + 1, "c: ");
    for (int i = 0; i < n->list.n; i++)
        dump_node(fp, n->list.v[i], depth + 1, "- ");
}

void ast_dump(FILE *fp, const Node *n)
{
    dump_node(fp, n, 0, "");
}

void diag_print(FILE *fp, const char *file, const Diag *d)
{
    fprintf(fp, "%s:%d: syntax error[E%d]: %s\n", file, d->line, d->code ? d->code : 114, d->msg);
}

/* E499 construct names of the type kinds T_QUAL..T_DYN, in enum order. */
static const char *const TYPE_WHAT[] = {
    "qualified type name", "generic type application", "tuple type", "function type",
    "result type T or E", "type hole _", "const pointee type", "dyn bound type argument",
};

/* E499 construct names of the gated expression kinds X_TUPLE..X_PAT, in enum order (a node's own s
   refines X_GSLIT). */
static const char *const WHAT_EXPR[] = {
    "tuple", "closure", "type argument", "generic struct literal", "method call", "start", "spawn",
    "select", "select arm", "dynamic list literal", "dynamic map literal", "pattern",
};

/* E499 construct names of the gated item kinds I_VAR..I_GENERICS, in enum order (item_what refines
   some of them from the node). */
static const char *const WHAT_ITEM[] = {
    "var global", "enum", "union", "type alias", "method", "use import", "requirement", "satisfy",
    "law (grammar.md form)", "test item", "export fn", "foreign opaque type", "pragma", "generic parameters",
};

static const char *item_what(const Node *u)
{
    switch (u->kind) {
    case I_IMPORT:
        return u->s ? "use import" : "include with bare path";
    case I_PRAGMA:
    case I_GENERICS:
        return u->s ? u->s : WHAT_ITEM[u->kind - I_VAR];
    case I_ENUM:
        for (int i = 0; i < u->list.n; i++)
            if (u->list.v[i]->list.n)
                return "enum with payload";
        return u->a ? "generic enum" : "enum";
    case I_UNION:
        return u->a ? "generic union" : "union";
    default:
        return WHAT_ITEM[u->kind - I_VAR];
    }
}

static const Node *find_unsup(const Node *n)
{
    const Node *r;

    if (n->kind == X_UNSUPPORTED || n->kind == X_OR || n->kind == X_OR_ELSE || n->kind == X_TRY ||
        (n->kind >= T_QUAL && n->kind <= T_DYN) || (n->kind >= I_VAR && n->kind <= I_GENERICS) ||
        (n->kind >= X_TUPLE && n->kind <= X_PAT))
        return n;
    if (n->a && (r = find_unsup(n->a)) != NULL)
        return r;
    if (n->b && (r = find_unsup(n->b)) != NULL)
        return r;
    if (n->c && (r = find_unsup(n->c)) != NULL)
        return r;
    for (int i = 0; i < n->list.n; i++)
        if ((r = find_unsup(n->list.v[i])) != NULL)
            return r;
    return NULL;
}

int ast_gate(const Node *n, const char *file, FILE *err)
{
    const Node *u = find_unsup(n);
    const char *what;

    if (!u)
        return 0;
    what = u->kind == X_OR ? "or fallback" : u->kind == X_OR_ELSE ? "or else handler" :
           u->kind == X_TRY ? "? propagation" :
           u->kind >= T_QUAL && u->kind <= T_DYN ? TYPE_WHAT[u->kind - T_QUAL] :
           u->kind >= I_VAR && u->kind <= I_GENERICS ? item_what(u) :
           u->kind == X_GSLIT && u->s ? u->s :
           u->kind >= X_TUPLE && u->kind <= X_PAT ? WHAT_EXPR[u->kind - X_TUPLE] :
           u->s ? u->s : "construct";
    fprintf(err, "%s:%d: error[E499]: not supported by the prototype: %s\n",
            u->file ? u->file : file, u->line, what);
    return 1;
}
