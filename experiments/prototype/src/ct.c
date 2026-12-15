/* The compile-time phase (M4; spec 3.1 to 3.5). Two passes over the translation unit:
 *   pass 1, in source order: registers `comptime fn` and const items with the interpreter,
 *           evaluates `when` at the top level, runs include, and runs compile-time
 *           calls written at the top level;
 *   pass 2: rewrites the runtime bodies and const initializers: `when` in functions is
 *           selected, compile-time calls are expanded, and the result is spliced in.
 * Spliced nodes carry an Org naming the quote and the call site (AC-18.4). */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ct.h"
#include "parser.h"
#include "vm.h"

#define MAX_NEST 64

typedef enum Mode {
    M_EXPR,
    M_STMT,
    M_ITEM
} Mode;

typedef struct Ct {
    Arena *ar;
    FILE *err;
    const CtCfg *cfg;
    Vm *vm;
    jmp_buf jb;
    const char **incpath;
    const char **incname;
    int ninc, capinc;
    const char **donep;
    int ndone, capdone;
    int nest;
    int ct_ok;
    const char *fn;
} Ct;

#define cfail(ct, n, ...) vm_error((ct)->vm, (n)->file, (n)->line, __VA_ARGS__)

static void ct_items(Ct *ct, const NodeList *src, NodeList *dst);
static Node *ct_expr(Ct *ct, Node *e);
static void ct_stmt(Ct *ct, Node *s, NodeList *dst);
static void ct_body(Ct *ct, Node *blk);

/* ---- paths ---------------------------------------------------------------- */

/* The directory part of file, with "." when file has none. */
static const char *dir_of(Arena *ar, const char *file)
{
    const char *slash = strrchr(file, '/');

    if (!slash)
        return ".";
    return arena_strndup(ar, file, (size_t)(slash - file));
}

static const char *join(Arena *ar, const char *dir, const char *name)
{
    size_t dn, nn = strlen(name);
    char *p;

    if (strcmp(dir, ".") == 0)
        return name;
    dn = strlen(dir);
    p = arena_alloc(ar, dn + nn + 2);

    memcpy(p, dir, dn);
    p[dn] = '/';
    memcpy(p + dn + 1, name, nn);
    p[dn + nn + 1] = '\0';
    return p;
}

static int exists(const char *path)
{
    FILE *f = fopen(path, "rb");

    if (!f)
        return 0;
    fclose(f);
    return 1;
}

/* A lexical canonical form of path: no empty, "." or resolvable ".." segments. Symbolic
 * links are not resolved, which is enough for the include cycle check. */
static const char *canon(Arena *ar, const char *path)
{
    size_t n = strlen(path), k = 0;
    int absp = path[0] == '/';
    char *o = arena_alloc(ar, n + 3);
    const char *p = path;

    if (absp)
        o[k++] = '/';
    while (*p) {
        const char *seg;
        size_t sl;

        while (*p == '/')
            p++;
        seg = p;
        while (*p && *p != '/')
            p++;
        sl = (size_t)(p - seg);
        if (sl == 0 || (sl == 1 && seg[0] == '.'))
            continue;
        if (sl == 2 && seg[0] == '.' && seg[1] == '.') {
            size_t j = k;
            int last_dotdot;

            while (j > (absp ? 1u : 0u) && o[j - 1] != '/')
                j--;
            last_dotdot = k >= j + 2 && o[j] == '.' && o[j + 1] == '.' && (j + 2 == k);
            if (k > (absp ? 1u : 0u) && !last_dotdot) {
                k = j > 0 ? j - 1 : 0;
                if (absp && k == 0)
                    k = 1;
                continue;
            }
            if (absp)
                continue;
        }
        if (k && !(absp && k == 1))
            o[k++] = '/';
        memcpy(o + k, seg, sl);
        k += sl;
    }
    if (k == 0)
        o[k++] = '.';
    o[k] = '\0';
    return o;
}

/* ---- origins and categories ----------------------------------------------- */

static const Org *org_for(Ct *ct, Value v, const Node *call)
{
    Org *o = arena_alloc(ct->ar, sizeof *o);

    o->qfile = v.as.t.qfile;
    o->qline = v.as.t.qline;
    o->cfile = call->file;
    o->cline = call->line;
    return o;
}

static const char *want_name(Mode m)
{
    switch (m) {
    case M_EXPR: return "an expression";
    case M_STMT: return "a statement";
    default: return "a declaration";
    }
}

static int mode_accepts(Mode m, Cat c)
{
    switch (m) {
    case M_EXPR: return cat_accepts(CAT_EXPR, c);
    case M_STMT: return cat_accepts(CAT_STMT, c);
    default: return cat_accepts(CAT_DECL, c);
    }
}

static void cat_mismatch(Ct *ct, const Node *call, Value v, Mode m)
{
    cfail(ct, call, "a %s token from the quote at %s:%d is spliced where %s is required",
          vm_cat_name(v.as.t.cat), v.as.t.qfile, v.as.t.qline, want_name(m));
}

/* ---- expansion of one compile-time call ----------------------------------- */

static Node *expr_splice(Ct *ct, const Node *call, Value v)
{
    if (v.k == V_TOKEN) {
        if (!mode_accepts(M_EXPR, v.as.t.cat))
            cat_mismatch(ct, call, v, M_EXPR);
        return node_clone(ct->ar, v.as.t.root, org_for(ct, v, call));
    }
    if (v.k == V_VOID)
        cfail(ct, call, "this call returns no value, but an expression is required");
    return vm_value_node(ct->vm, v, call);
}

/* A statement splice: the statements of a stmt or decl token, an expr as a statement.
 * The spliced statements are rewritten in turn, so calls inside them expand too. */
static void stmt_splice(Ct *ct, const Node *call, Value v, NodeList *dst)
{
    if (v.k != V_TOKEN)
        return;
    if (!mode_accepts(M_STMT, v.as.t.cat))
        cat_mismatch(ct, call, v, M_STMT);
    if (v.as.t.cat == CAT_EXPR || v.as.t.cat == CAT_IDENT) {
        Node *st = node_new(ct->ar, S_EXPR, call->line);

        st->file = call->file;
        st->a = node_clone(ct->ar, v.as.t.root, org_for(ct, v, call));
        ct_stmt(ct, st, dst);
        return;
    }
    for (int i = 0; i < v.as.t.root->list.n; i++) {
        Node *c = node_clone(ct->ar, v.as.t.root->list.v[i], org_for(ct, v, call));

        ct_stmt(ct, c, dst);
    }
}

/* An item splice: the declarations of a decl token, registered and checked as at top level. */
static void item_splice(Ct *ct, const Node *call, Value v, NodeList *dst)
{
    NodeList tmp = {NULL, 0, 0};

    if (v.k == V_VOID)
        return;
    if (v.k != V_TOKEN)
        cfail(ct, call, "a top-level compile-time call must yield a declaration");
    if (!mode_accepts(M_ITEM, v.as.t.cat))
        cat_mismatch(ct, call, v, M_ITEM);
    for (int i = 0; i < v.as.t.root->list.n; i++) {
        Node *c = v.as.t.root->list.v[i];

        if (c->kind != I_FN && c->kind != I_STRUCT && c->kind != I_CONST && c->kind != I_EXTERN)
            cfail(ct, call, "a statement from the quote at %s:%d cannot be a declaration",
                  v.as.t.qfile, v.as.t.qline);
        list_push(ct->ar, &tmp, node_clone(ct->ar, c, org_for(ct, v, call)));
    }
    ct_items(ct, &tmp, dst);
}

/* ---- includes ------------------------------------------------------------- */

/* spec 3.3, Q39: cinclude searches the -I directories, then the system directories. The prototype
   cannot read C declarations, so a header that is found is an error, not a parse. */
static void cinclude_file(Ct *ct, const Node *call, const char *name)
{
    static const char *const sys[] = {"/usr/local/include", "/usr/include", NULL};
    const char *path = NULL;

    for (int i = 0; !path && i < ct->cfg->nincdirs; i++) {
        const char *cand = join(ct->ar, ct->cfg->incdirs[i], name);

        if (exists(cand))
            path = cand;
    }
    for (int i = 0; !path && sys[i]; i++) {
        const char *cand = join(ct->ar, sys[i], name);

        if (exists(cand))
            path = cand;
    }
    if (!path)
        cfail(ct, call, "cinclude: cannot find '%s' in the -I or system include directories", name);
    cfail(ct, call, "cinclude(\"%s\"): found at %s, but the prototype does not read C header declarations; "
          "cinclude is not supported by the prototype (write a SafeC wrapper, spec 13.4)", name, path);
}

static void include_file(Ct *ct, const Node *call, const char *name, NodeList *dst)
{
    const char *path = NULL, *cp;
    char *src;
    size_t len = 0;
    Node *sub;
    Diag d = {0, 0, ""};

    if (name[0] == '/') {
        if (exists(name))
            path = name;
    } else {
        const char *cand = join(ct->ar, dir_of(ct->ar, call->file), name);

        if (exists(cand))
            path = cand;
        for (int i = 0; !path && i < ct->cfg->nincdirs; i++) {
            cand = join(ct->ar, ct->cfg->incdirs[i], name);
            if (exists(cand))
                path = cand;
        }
    }
    if (!path)
        cfail(ct, call, "include: cannot find '%s'", name);
    cp = canon(ct->ar, path);
    for (int i = 0; i < ct->ninc; i++)
        if (strcmp(ct->incpath[i], cp) == 0) {
            size_t k = 0;
            char *chain;

            for (int j = i; j < ct->ninc; j++)
                k += strlen(ct->incname[j]) + 4;
            chain = arena_alloc(ct->ar, k + strlen(path) + 1);
            k = 0;
            for (int j = i; j < ct->ninc; j++) {
                k += (size_t)sprintf(chain + k, "%s -> ", ct->incname[j]);
            }
            sprintf(chain + k, "%s", path);
            cfail(ct, call, "include cycle: %s", chain);
        }
    for (int i = 0; i < ct->ndone; i++)
        if (strcmp(ct->donep[i], cp) == 0)
            return;
    if (ct->ndone == ct->capdone) {
        ct->capdone = ct->capdone ? 2 * ct->capdone : 8;
        ct->donep = realloc((void *)ct->donep, sizeof *ct->donep * (size_t)ct->capdone);
        if (!ct->donep)
            die("out of memory");
    }
    ct->donep[ct->ndone++] = cp;
    if (ct->ninc == ct->capinc) {
        ct->capinc = ct->capinc ? 2 * ct->capinc : 8;
        ct->incpath = realloc((void *)ct->incpath, sizeof *ct->incpath * (size_t)ct->capinc);
        ct->incname = realloc((void *)ct->incname, sizeof *ct->incname * (size_t)ct->capinc);
        if (!ct->incpath || !ct->incname)
            die("out of memory");
    }
    src = read_text(path, &len);
    if (!src)
        cfail(ct, call, "include: cannot read '%s'", path);
    sub = parse_program(src, len, path, ct->ar, &d);
    if (!sub) {
        diag_print(ct->err, path, &d);
        free(src);
        longjmp(ct->jb, 1);
    }
    free(src);
    if (ast_gate(sub, path, ct->err))
        longjmp(ct->jb, 1);
    ct->incpath[ct->ninc] = cp;
    ct->incname[ct->ninc] = path;
    ct->ninc++;
    ct_items(ct, &sub->list, dst);
    ct->ninc--;
}

/* ---- pass 1: items -------------------------------------------------------- */

static void top_call(Ct *ct, Node *call, NodeList *dst)
{
    Node *cal = call->a;
    const char *nm;

    if (cal->kind != E_ID)
        cfail(ct, call, "a top-level call must name a compile-time function");
    nm = cal->s;
    vm_set_root(ct->vm, NULL, call->file, call->line);
    if (strcmp(nm, "include") == 0) {
        Value v;
        char *name;

        if (call->list.n != 1)
            cfail(ct, call, "'include' expects 1 argument, got %d", call->list.n);
        v = vm_eval(ct->vm, call->list.v[0]);
        if (v.k != V_STR)
            cfail(ct, call, "include takes a str path");
        name = arena_strndup(ct->ar, v.as.s.p, v.as.s.n);
        if (strlen(name) > 2 && strcmp(name + strlen(name) - 2, ".h") == 0)
            cfail(ct, call, "include takes SafeC source; use cinclude(\"%s\") for a C header", name);
        include_file(ct, call, name, dst);
        return;
    }
    if (strcmp(nm, "cinclude") == 0) {
        Value v;

        if (call->list.n != 1)
            cfail(ct, call, "'cinclude' expects 1 argument, got %d", call->list.n);
        v = vm_eval(ct->vm, call->list.v[0]);
        if (v.k != V_STR)
            cfail(ct, call, "cinclude takes a str path");
        cinclude_file(ct, call, arena_strndup(ct->ar, v.as.s.p, v.as.s.n));
        return;
    }
    if (vm_has_fn(ct->vm, nm)) {
        Value v = vm_eval(ct->vm, call);

        item_splice(ct, call, v, dst);
        return;
    }
    vm_eval(ct->vm, call);
}

static void ct_items(Ct *ct, const NodeList *src, NodeList *dst)
{
    for (int i = 0; i < src->n; i++) {
        Node *it = src->v[i];

        switch (it->kind) {
        case I_CONST:
            vm_register(ct->vm, it);
            list_push(ct->ar, dst, it);
            break;
        case I_FN:
            if (it->ct)
                vm_register(ct->vm, it);
            list_push(ct->ar, dst, it);
            break;
        case I_WHEN: {
            Node *br;
            int c;

            vm_set_root(ct->vm, NULL, it->file, it->line);
            c = vm_bool(ct->vm, it->a);
            br = c ? it->b : it->c;
            if (br)
                ct_items(ct, &br->list, dst);
            break;
        }
        case I_CALL:
            top_call(ct, it->a, dst);
            break;
        default:
            list_push(ct->ar, dst, it);
            break;
        }
    }
}

/* ---- pass 2: runtime code ------------------------------------------------- */

/* A compile-time call in an expression: its value replaces the call. */
static Node *call_expr(Ct *ct, Node *e, const char *nm)
{
    Value v;
    Node *r;

    if (ct->nest >= MAX_NEST)
        cfail(ct, e, "compile-time expansion is nested deeper than %d levels", MAX_NEST);
    vm_set_root(ct->vm, ct->fn, e->file, e->line);
    if (vm_has_fn(ct->vm, nm)) {
        v = vm_eval(ct->vm, e);
        r = expr_splice(ct, e, v);
    } else if (strcmp(nm, "file") == 0 || strcmp(nm, "line") == 0) {
        r = vm_value_node(ct->vm, vm_eval(ct->vm, e), e);
    } else if (strcmp(nm, "error") == 0) {
        cfail(ct, e, "error() is a statement, it cannot be used as a value");
    } else {
        cfail(ct, e, "include() is only allowed at the top level");
    }
    ct->nest++;
    r = ct_expr(ct, r);
    ct->nest--;
    return r;
}

static Node *ct_expr(Ct *ct, Node *e)
{
    if (!e)
        return NULL;
    switch (e->kind) {
    case E_CALL:
        if (e->a->kind == E_ID && (vm_has_fn(ct->vm, e->a->s) || strcmp(e->a->s, "error") == 0 ||
                                   strcmp(e->a->s, "include") == 0 || strcmp(e->a->s, "file") == 0 ||
                                   strcmp(e->a->s, "line") == 0))
            return call_expr(ct, e, e->a->s);
        for (int i = 0; i < e->list.n; i++)
            e->list.v[i] = ct_expr(ct, e->list.v[i]);
        return e;
    case E_QUOTE:
        cfail(ct, e, "a quote is only allowed in compile-time code");
    case E_SPLICE:
        cfail(ct, e, "'$%s' is only allowed inside a quote", e->a->s);
    case E_LAMBDA:
        cfail(ct, e, "a block literal is only allowed as an argument of a compile-time call");
    default:
        break;
    }
    e->a = ct_expr(ct, e->a);
    e->b = ct_expr(ct, e->b);
    e->c = ct_expr(ct, e->c);
    for (int i = 0; i < e->list.n; i++)
        e->list.v[i] = ct_expr(ct, e->list.v[i]);
    return e;
}

static void ct_body(Ct *ct, Node *blk)
{
    NodeList nl = {NULL, 0, 0};

    for (int i = 0; i < blk->list.n; i++)
        ct_stmt(ct, blk->list.v[i], &nl);
    blk->list = nl;
}

static void ct_stmt(Ct *ct, Node *s, NodeList *dst)
{
    switch (s->kind) {
    case S_WHEN: {
        Node *br;
        int c, save;

        vm_set_root(ct->vm, ct->fn, s->file, s->line);
        c = vm_bool(ct->vm, s->a);
        br = c ? s->b : s->c;
        if (br) {
            save = ct->ct_ok;
            ct->ct_ok = 1;
            for (int i = 0; i < br->list.n; i++)
                ct_stmt(ct, br->list.v[i], dst);
            ct->ct_ok = save;
        }
        return;
    }
    case S_EXPR:
        if (s->a->kind == E_CALL && s->a->a->kind == E_ID) {
            const char *nm = s->a->a->s;

            if (vm_has_fn(ct->vm, nm)) {
                Value v;

                vm_set_root(ct->vm, ct->fn, s->a->file, s->a->line);
                v = vm_eval(ct->vm, s->a);
                stmt_splice(ct, s->a, v, dst);
                return;
            }
            if (strcmp(nm, "error") == 0) {
                if (!ct->ct_ok)
                    cfail(ct, s->a, "error() is compile-time code: put it in a compile-time function "
                          "or in a when branch");
                vm_set_root(ct->vm, ct->fn, s->a->file, s->a->line);
                vm_eval(ct->vm, s->a);
                return;
            }
            if (strcmp(nm, "include") == 0 || strcmp(nm, "cinclude") == 0)
                cfail(ct, s->a, "%s() is only allowed at the top level", nm);
        }
        s->a = ct_expr(ct, s->a);
        break;
    case S_BLOCK:
        ct_body(ct, s);
        break;
    case S_DECL:
    case S_RETURN:
        if (s->b)
            s->b = ct_expr(ct, s->b);
        if (s->a && s->kind == S_RETURN)
            s->a = ct_expr(ct, s->a);
        break;
    case S_ASSIGN:
        s->a = ct_expr(ct, s->a);
        s->b = ct_expr(ct, s->b);
        break;
    case S_IF:
        s->a = ct_expr(ct, s->a);
        ct_body(ct, s->b);
        if (s->c)
            ct_body(ct, s->c);
        break;
    case S_WHILE:
        s->a = ct_expr(ct, s->a);
        ct_body(ct, s->b);
        break;
    case S_FOR:
        s->a = ct_expr(ct, s->a);
        s->c = ct_expr(ct, s->c);
        ct_body(ct, s->b);
        break;
    case S_UNSAFE:
        ct_body(ct, s->a);
        break;
    case S_MATCH:
        s->a = ct_expr(ct, s->a);
        for (int i = 0; i < s->list.n; i++)
            ct_body(ct, s->list.v[i]->a);
        break;
    default:
        break;
    }
    list_push(ct->ar, dst, s);
}

/* ---- driver --------------------------------------------------------------- */

Node *ct_expand(Node *prog, const char *file, const CtCfg *cfg, Arena *ar, FILE *err,
                unsigned long long *steps)
{
    Ct ct;
    NodeList items = {NULL, 0, 0};

    memset(&ct, 0, sizeof ct);
    ct.ar = ar;
    ct.err = err;
    ct.cfg = cfg;
    ct.vm = vm_new(ar, err, cfg->fuel, &ct.jb);
    ct.fn = NULL;
    *steps = 0;
    if (setjmp(ct.jb) != 0) {
        *steps = vm_steps(ct.vm);
        vm_free(ct.vm);
        free((void *)ct.incpath);
        free((void *)ct.incname);
        free((void *)ct.donep);
        return NULL;
    }
    ct.incpath = malloc(sizeof *ct.incpath);
    ct.incname = malloc(sizeof *ct.incname);
    ct.capinc = 1;
    if (!ct.incpath || !ct.incname)
        die("out of memory");
    ct.incpath[0] = canon(ar, file);
    ct.incname[0] = file;
    ct.ninc = 1;
    ct.capinc = 1;
    ct_items(&ct, &prog->list, &items);
    for (int i = 0; i < items.n; i++) {
        Node *it = items.v[i];

        if (it->kind == I_FN && !it->ct && it->b) {
            ct.fn = it->s;
            ct_body(&ct, it->b);
        } else if (it->kind == I_CONST) {
            ct.fn = NULL;
            it->b = ct_expr(&ct, it->b);
        }
    }
    prog->list = items;
    *steps = vm_steps(ct.vm);
    vm_free(ct.vm);
    free((void *)ct.incpath);
    free((void *)ct.incname);
    free((void *)ct.donep);
    return prog;
}
