#include "ast.h"

void ast_children(const Node *n, void (*f)(const Node *child, const char *slot, void *ud), void *ud) {
    const Node *kids[5];
    size_t i;

    for (i = 0; i < n->pragmas.n; i++)
        if (n->pragmas.v[i])
            f(n->pragmas.v[i], "pragma", ud);
    kids[0] = n->a; kids[1] = n->b; kids[2] = n->c; kids[3] = n->d; kids[4] = n->e;
    for (i = 0; i < 5; i++)
        if (kids[i])
            f(kids[i], nk_slot(n->kind, (int)i), ud);
    if (n->list.v)
        for (i = 0; i < n->list.n; i++)
            if (n->list.v[i])
                f(n->list.v[i], nk_slot(n->kind, 5), ud);
    if (n->list2.v)
        for (i = 0; i < n->list2.n; i++)
            if (n->list2.v[i])
                f(n->list2.v[i], nk_slot(n->kind, 6), ud);
}

typedef struct {
    AstVisitFn pre, post;
    void *ud;
    int depth;
} Visit;

static void walk(const Node *n, Visit *v);
static void step(const Node *child, const char *slot, void *ud);

static void walk(const Node *n, Visit *v) {
    int d = v->depth++;

    if (v->pre && v->pre(n, d, v->ud)) {
        v->depth--;
        if (v->post)
            v->post(n, d, v->ud);
        return;
    }
    ast_children(n, step, v);
    v->depth--;
    if (v->post)
        v->post(n, d, v->ud);
}

static void step(const Node *child, const char *slot, void *ud) {
    (void)slot;
    walk(child, ud);
}

void ast_visit(const Node *root, AstVisitFn pre, AstVisitFn post, void *ud) {
    Visit v = { pre, post, ud, 0 };

    walk(root, &v);
}
