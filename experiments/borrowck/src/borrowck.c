/*
 * borrowck.c - SafeC borrow checker, Stage 1.
 *
 * Input subset (one statement per line, ';' terminated, '//' comments):
 *   own NAME = ANY;            owned value NAME (the allocation)
 *   borrow NAME = OWNER;       shared borrow of OWNER
 *   borrow mut NAME = OWNER;   exclusive borrow of OWNER
 *   read NAME;                 read through an owner or a borrow
 *   write NAME;                write through an owner or a mut borrow
 *   free NAME;                 free an owner (requires no live borrow)
 *   if * { ... }               nondeterministic branch
 *   if * { ... } else { ... }
 * Not in Stage 1: loops, functions, data structures, unsafe.
 *
 * Rules:
 *   - A borrow is live from creation to its last use on each path (REQ-4, Q6).
 *   - A shared borrow conflicts with write and free.
 *   - An exclusive borrow conflicts with read, write and free.
 *   - Any live borrow conflicts with free of its owner.
 *   - Names are block-scoped; a name declared in a branch is hidden after it.
 *   - Freed owners may not be used again (E002).
 *   - Writes through a shared borrow are rejected (E003).
 *
 * Usage: borrowck FILE    exit 0 = ok, 1 = borrow errors, 2 = bad input
 */
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SYMS 64
#define MAX_PATH 32
#define MAX_USES 64
#define MAX_LINE 512

#define BIT(i) (1ULL << (i))

enum kind { K_OWN, K_BORROW, K_READ, K_WRITE, K_FREE, K_IF };
enum mode { A_READ, A_WRITE, A_FREE };

typedef struct PathEl {
    int line;
    int branch; /* 0 = then, 1 = else */
} PathEl;

typedef struct Sym {
    char name[64];
    int is_borrow;
    int owner;      /* owner sym index, for borrows */
    int is_mut;     /* for borrows */
    int line;       /* declaration line */
    int hidden;     /* out of scope after its block ended */
    int freed_line; /* 0 = not freed */
    int nuses;
    int uses[MAX_USES];
    PathEl cpath[MAX_PATH]; /* control-flow path at creation (borrows) */
    int cplen;
} Sym;

typedef struct Stmt Stmt;
struct Stmt {
    enum kind kind;
    int line;
    int sym;   /* defined or accessed symbol */
    Stmt *next;
    Stmt *then_b, *else_b;
    uint64_t live_out; /* borrows live after this statement */
};

typedef struct State {
    uint64_t avail; /* symbols defined or created on some path */
    uint64_t freed; /* owners freed on some path */
    int plen;
    PathEl path[MAX_PATH];
} State;

static const char *fname;
static char **lines;
static int nlines, caplines;
static Sym syms[MAX_SYMS];
static int nsyms;
static int nerrors;

static void die(int line, const char *msg) {
    fprintf(stderr, "%s:%d: error: %s\n", fname, line, msg);
    exit(2);
}

static void read_file(FILE *f) {
    char buf[MAX_LINE];
    while (fgets(buf, sizeof buf, f)) {
        size_t n = strlen(buf);
        if (n && buf[n - 1] == '\n') buf[n - 1] = 0;
        if (nlines == caplines) {
            caplines = caplines ? caplines * 2 : 64;
            lines = realloc(lines, caplines * sizeof *lines);
            if (!lines) abort();
        }
        n = strlen(buf);
        lines[nlines] = malloc(n + 1);
        if (!lines[nlines]) abort();
        memcpy(lines[nlines], buf, n + 1);
        nlines++;
    }
}

static char *trim(char *s) {
    while (isspace((unsigned char)*s)) s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
    return s;
}

static int find_sym(const char *name) {
    for (int i = nsyms - 1; i >= 0; i--)
        if (!syms[i].hidden && strcmp(syms[i].name, name) == 0) return i;
    return -1;
}

static int new_sym(const char *name, int is_borrow, int owner, int is_mut, int line) {
    if (nsyms == MAX_SYMS) die(line, "too many names (Stage 1 limit is 64)");
    Sym *s = &syms[nsyms];
    memset(s, 0, sizeof *s);
    snprintf(s->name, sizeof s->name, "%s", name);
    s->is_borrow = is_borrow;
    s->owner = owner;
    s->is_mut = is_mut;
    s->line = line;
    return nsyms++;
}

static void note_use(int sym, int line) {
    Sym *s = &syms[sym];
    if (s->nuses < MAX_USES) s->uses[s->nuses++] = line;
}

/* ---------- parsing ---------- */

static void parse_simple(Stmt *st, char *s, int ln) {
    char name[64], src[64], rhs[64];
    if (strncmp(s, "own ", 4) == 0) {
        if (sscanf(s, "own %63s = %63s", name, rhs) != 2) die(ln, "expected 'own NAME = ...;'");
        if (find_sym(name) >= 0) die(ln, "redefinition of name");
        st->kind = K_OWN;
        st->sym = new_sym(name, 0, -1, 0, ln);
    } else if (strncmp(s, "borrow mut ", 11) == 0) {
        if (sscanf(s, "borrow mut %63s = %63s", name, src) != 2) die(ln, "expected 'borrow mut NAME = OWNER;'");
        int o = find_sym(src);
        if (o < 0) die(ln, "unknown owner in borrow");
        if (syms[o].is_borrow) die(ln, "borrowing a borrow is not supported in Stage 1");
        if (find_sym(name) >= 0) die(ln, "redefinition of name");
        st->kind = K_BORROW;
        st->sym = new_sym(name, 1, o, 1, ln);
    } else if (strncmp(s, "borrow ", 7) == 0) {
        if (sscanf(s, "borrow %63s = %63s", name, src) != 2) die(ln, "expected 'borrow NAME = OWNER;'");
        int o = find_sym(src);
        if (o < 0) die(ln, "unknown owner in borrow");
        if (syms[o].is_borrow) die(ln, "borrowing a borrow is not supported in Stage 1");
        if (find_sym(name) >= 0) die(ln, "redefinition of name");
        st->kind = K_BORROW;
        st->sym = new_sym(name, 1, o, 0, ln);
    } else if (strncmp(s, "read ", 5) == 0 || strncmp(s, "write ", 6) == 0) {
        int is_write = strncmp(s, "write ", 6) == 0;
        if (sscanf(s + (is_write ? 6 : 5), "%63s", name) != 1) die(ln, "expected a name");
        int t = find_sym(name);
        if (t < 0) die(ln, "unknown name");
        st->kind = is_write ? K_WRITE : K_READ;
        st->sym = t;
        if (syms[t].is_borrow) note_use(t, ln);
    } else if (strncmp(s, "free ", 5) == 0) {
        if (sscanf(s + 5, "%63s", name) != 1) die(ln, "expected a name");
        int t = find_sym(name);
        if (t < 0) die(ln, "unknown name");
        if (syms[t].is_borrow) die(ln, "free requires an owner, not a borrow");
        st->kind = K_FREE;
        st->sym = t;
    } else {
        die(ln, "unknown statement");
    }
}

/* term: 0 closed by '}', 1 closed by '} else {', 2 end of input */
static Stmt *parse_block(int *pos, int *term) {
    Stmt head;
    Stmt *tail = &head;
    int scope_start = nsyms;
    head.next = NULL;

    while (*pos < nlines) {
        int ln = *pos + 1;
        char *s = lines[(*pos)++];
        char *c = strstr(s, "//");
        if (c) *c = 0;
        s = trim(s);
        if (!*s) continue;

        if (s[0] == '}') {
            if (!strcmp(s, "}")) *term = 0;
            else if (!strcmp(s, "} else {")) *term = 1;
            else die(ln, "unexpected '}'");
            for (int i = scope_start; i < nsyms; i++) syms[i].hidden = 1;
            return head.next;
        }

        Stmt *st = calloc(1, sizeof *st);
        st->line = ln;
        if (!strcmp(s, "if * {")) {
            int t = 2;
            st->kind = K_IF;
            st->then_b = parse_block(pos, &t);
            if (t == 2) die(ln, "unterminated 'if'");
            if (t == 1) {
                int t2 = 2;
                st->else_b = parse_block(pos, &t2);
                if (t2 != 0) die(ln, "unterminated 'else'");
            }
        } else {
            size_t n = strlen(s);
            if (n == 0 || s[n - 1] != ';') die(ln, "expected ';' at end of statement");
            s[n - 1] = 0;
            parse_simple(st, trim(s), ln);
        }
        tail->next = st;
        tail = st;
    }
    *term = 2;
    for (int i = scope_start; i < nsyms; i++) syms[i].hidden = 1;
    return head.next;
}

/* ---------- pass A: backward liveness ---------- */

/* Returns live-in of the list given live-out `out`; records live_out per stmt. */
static uint64_t live_block(Stmt *s, uint64_t out) {
    if (!s) return out;
    uint64_t after = live_block(s->next, out);
    s->live_out = after;
    switch (s->kind) {
    case K_IF: {
        uint64_t t = live_block(s->then_b, after);
        uint64_t e = live_block(s->else_b, after);
        return t | e;
    }
    case K_BORROW:
        return after & ~BIT(s->sym);
    case K_READ:
    case K_WRITE:
        return syms[s->sym].is_borrow ? (after | BIT(s->sym)) : after;
    default:
        return after;
    }
}

/* ---------- diagnostics ---------- */

static void fmt_path(const PathEl *p, int n, char *out, size_t cap) {
    size_t k = (size_t)snprintf(out, cap, "entry");
    for (int i = 0; i < n && k < cap; i++)
        k += (size_t)snprintf(out + k, cap - k, " -> if (line %d) took %s", p[i].line,
                              p[i].branch ? "else" : "then");
}

static void print_uses_after(int b, int line) {
    int any = 0;
    fprintf(stderr, "  live:       '%s' is used again at line", syms[b].name);
    for (int i = 0; i < syms[b].nuses; i++) {
        if (syms[b].uses[i] > line) {
            fprintf(stderr, "%s %d", any ? "," : "", syms[b].uses[i]);
            any = 1;
        }
    }
    fprintf(stderr, "%s\n", any ? "" : "s: none");
}

static void print_conflict(const State *st, int o, int b, int mode, const Stmt *s) {
    char path[1024], bpath[1024];
    const char *action = mode == A_FREE ? "free" : mode == A_WRITE ? "write to" : "read";
    nerrors++;
    fmt_path(st->path, st->plen, path, sizeof path);
    fmt_path(syms[b].cpath, syms[b].cplen, bpath, sizeof bpath);
    fprintf(stderr, "error[E001]: cannot %s '%s' while %s borrow '%s' is still live\n", action,
            syms[o].name, syms[b].is_mut ? "exclusive" : "shared", syms[b].name);
    fprintf(stderr, "  --> %s:%d:1\n", fname, s->line);
    fprintf(stderr, "  allocation: '%s' defined at line %d\n", syms[o].name, syms[o].line);
    fprintf(stderr, "  borrow:     '%s' (%s) created at line %d\n", syms[b].name,
            syms[b].is_mut ? "exclusive" : "shared", syms[b].line);
    print_uses_after(b, s->line);
    fprintf(stderr, "  conflict:   line %d\n", s->line);
    fprintf(stderr, "  path to conflict: %s -> line %d\n", path, s->line);
    fprintf(stderr, "  path to borrow:   %s -> line %d\n", bpath, syms[b].line);
}

static void print_freed(const State *st, int o, int via, int mode, const Stmt *s) {
    char path[1024];
    nerrors++;
    fmt_path(st->path, st->plen, path, sizeof path);
    if (mode == A_FREE)
        fprintf(stderr, "error[E002]: double free of '%s'\n", syms[o].name);
    else
        fprintf(stderr, "error[E002]: cannot use '%s'%s after it was freed\n", syms[o].name,
                via >= 0 ? " through a borrow" : "");
    fprintf(stderr, "  --> %s:%d:1\n", fname, s->line);
    fprintf(stderr, "  allocation: '%s' defined at line %d, freed at line %d\n", syms[o].name,
            syms[o].line, syms[o].freed_line);
    if (via >= 0) fprintf(stderr, "  borrow:     '%s' created at line %d\n", syms[via].name, syms[via].line);
    fprintf(stderr, "  path to use: %s -> line %d\n", path, s->line);
}

static void print_shared_write(const State *st, int b, const Stmt *s) {
    char path[1024];
    nerrors++;
    fmt_path(st->path, st->plen, path, sizeof path);
    fprintf(stderr, "error[E003]: cannot write through shared borrow '%s'\n", syms[b].name);
    fprintf(stderr, "  --> %s:%d:1\n", fname, s->line);
    fprintf(stderr, "  allocation: '%s' defined at line %d\n", syms[syms[b].owner].name,
            syms[syms[b].owner].line);
    fprintf(stderr, "  borrow:     '%s' (shared) created at line %d\n", syms[b].name, syms[b].line);
    fprintf(stderr, "  path to write: %s -> line %d\n", path, s->line);
}

/* ---------- pass B: forward conflict checking ---------- */

static void push(State *st, int line, int branch) {
    if (st->plen < MAX_PATH) {
        st->path[st->plen].line = line;
        st->path[st->plen].branch = branch;
        st->plen++;
    }
}

/* An access of owner o. `exclude` is the borrow used to make the access (or -1). */
static void access(const State *st, int o, int mode, int exclude, int via, const Stmt *s) {
    if (st->freed & BIT(o)) {
        print_freed(st, o, via, mode, s);
        return;
    }
    for (int b = 0; b < nsyms; b++) {
        if (!syms[b].is_borrow || syms[b].owner != o || b == exclude) continue;
        if (!(st->avail & BIT(b)) || !(s->live_out & BIT(b))) continue;
        if (mode == A_READ && !syms[b].is_mut) continue;
        print_conflict(st, o, b, mode, s);
    }
}

static void walk(Stmt *s, State *st) {
    for (; s; s = s->next) {
        switch (s->kind) {
        case K_OWN:
            st->avail |= BIT(s->sym);
            break;
        case K_BORROW: {
            int o = syms[s->sym].owner;
            access(st, o, syms[s->sym].is_mut ? A_WRITE : A_READ, s->sym, -1, s);
            st->avail |= BIT(s->sym);
            memcpy(syms[s->sym].cpath, st->path, sizeof st->path);
            syms[s->sym].cplen = st->plen;
            break;
        }
        case K_READ:
        case K_WRITE: {
            int t = s->sym;
            int mode = s->kind == K_WRITE ? A_WRITE : A_READ;
            if (!(st->avail & BIT(t))) die(s->line, "internal: name not defined on this path");
            if (!syms[t].is_borrow) {
                access(st, t, mode, -1, -1, s);
            } else if (mode == A_WRITE && !syms[t].is_mut) {
                print_shared_write(st, t, s);
            } else {
                access(st, syms[t].owner, mode, t, t, s);
            }
            break;
        }
        case K_FREE: {
            int t = s->sym;
            if (!(st->avail & BIT(t))) die(s->line, "internal: name not defined on this path");
            access(st, t, A_FREE, -1, -1, s);
            if (!syms[t].freed_line) syms[t].freed_line = s->line;
            st->freed |= BIT(t);
            break;
        }
        case K_IF: {
            int saved = st->plen;
            State a = *st, b = *st;
            push(&a, s->line, 0);
            push(&b, s->line, 1);
            walk(s->then_b, &a);
            walk(s->else_b, &b);
            *st = a;
            st->avail |= b.avail;
            st->freed |= b.freed;
            st->plen = saved;
            break;
        }
        }
    }
}

/* ---------- main ---------- */

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: borrowck FILE\n");
        return 2;
    }
    fname = argv[1];
    FILE *f = fopen(fname, "r");
    if (!f) {
        perror(fname);
        return 2;
    }
    read_file(f);
    fclose(f);

    int pos = 0, term = 2;
    Stmt *prog = parse_block(&pos, &term);
    if (term != 2) die(pos, "unexpected '}'");

    live_block(prog, 0);
    State st;
    memset(&st, 0, sizeof st);
    walk(prog, &st);

    if (nerrors) {
        fprintf(stderr, "%d error(s)\n", nerrors);
        return 1;
    }
    printf("ok: no borrow errors\n");
    return 0;
}
