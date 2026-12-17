/* Reachability, the `unreachable_code` lint and E019
 * (spec/language.md §6.3, §8.2; spec/borrow-checker.md §10.3, Q133, Q149;
 * spec/modules-and-tooling.md §3; compiler/docs/sir.md "Reachability and
 * divergence").
 *
 * `diverge_run` computes the blocks reachable from the entry:
 *
 *   - every statement and terminator of an unreachable block that carries a
 *     source origin is reported once per source position with the
 *     `unreachable_code` lint (default warning).  The builder lowers the
 *     dead branch of a literal `if false`, an unreachable `match` arm and
 *     the code after a trap or diverging call into blocks with no incoming
 *     edge, so the lint covers statements and arms alike;
 *   - a function marked `diverges` whose CFG has a reachable exit
 *     (`TM_RETURN`, either the fall-through exit or an explicit `return`) is
 *     E019, naming one block path from the entry to that exit.
 *
 * A trap or diverging call has no successor (invariant I5), so code after
 * one is unreachable without an edge.  The return value is the number of
 * errors this pass added (E019 plus any lint raised to `deny`). */

#include <stdlib.h>
#include <string.h>

#include "check.h"

#include "base/codes.h"
#include "sig.h"
#include "base/lint.h"
#include "intern.h"
#include "strbuf.h"

static bool div_origin_source(const SirOrigin *org) {
    if (!org)
        return false;
    return org->hir != SIR_NONE || org->hexpr != NULL ||
           org->pos.file != 0 || org->pos.off != 0;
}

/* Source-level statements only: storage bookkeeping and synthetic scope or
 * temporary drops are not reported on their own (the statement that created
 * the local or branch is reported instead). */
static bool div_stmt_lints(const SirStmt *s) {
    if (!s)
        return false;
    switch (s->kind) {
    case ST_ASSIGN:
    case ST_FREE:
    case ST_CONSUME:
    case ST_DEFER_ARM:
        return true;
    case ST_DROP:
        return s->u.drop.dk == DROP_EXPLICIT ||
               s->u.drop.dk == DROP_OVERWRITE ||
               s->u.drop.dk == DROP_UNBOUND;
    default:
        return false;
    }
}

static bool div_term_lints(const SirTerm *t) {
    if (!t)
        return false;
    switch (t->kind) {
    case TM_CALL:
    case TM_SWITCH:
    case TM_RETURN:
    case TM_TRAP:
    case TM_GOTO:
        return true;
    default:
        return false;
    }
}

/* The builder's fall-through return has the function body position and the
 * function declaration as its origin; it is not a source `return`. */
static bool div_is_final_return(const SirBody *b, const SirTerm *t) {
    if (!b || !t || t->kind != TM_RETURN)
        return false;
    if (b->decl == SIR_NONE || t->org.hir != b->decl)
        return false;
    return t->org.hexpr == NULL;
}

typedef struct DivPos {
    uint32_t file, off;
} DivPos;

static bool div_pos_seen(DivPos **v, size_t *n, size_t *cap, Pos p) {
    size_t i;

    for (i = 0; i < *n; i++) {
        if ((*v)[i].file == p.file && (*v)[i].off == p.off)
            return true;
    }
    if (*n == *cap) {
        size_t c = *cap ? *cap * 2 : 16;

        *v = (DivPos *)xrealloc(*v, c * sizeof **v);
        *cap = c;
    }
    (*v)[*n].file = p.file;
    (*v)[*n].off = p.off;
    (*n)++;
    return false;
}

static const char *div_name(const SirBody *b) {
    const char *p;

    if (!b || !b->name)
        return "?";
    p = intern_str_any(b->name);
    return p && p[0] ? p : "?";
}

/* A block path from the entry to TARGET, built breadth-first so it is the
 * shortest one and deterministic in terminator successor order. */
static bool div_path(const SirBody *b, SirBlock target, Sb *out) {
    uint32_t *parent, *queue;
    SirBlock *succ;
    uint32_t maxsucc = 1, head = 0, tail = 0, i, nb;
    bool found = false;

    if (!b || !out || target >= b->nblocks)
        return false;
    nb = b->nblocks;
    for (i = 0; i < nb; i++) {
        const SirTerm *t = &b->blocks[i].term;

        if (t->kind == TM_SWITCH) {
            uint32_t n = t->u.sw.ncase + 1u;

            if (n > maxsucc)
                maxsucc = n;
        }
    }
    parent = (uint32_t *)xmalloc((size_t)nb * sizeof *parent);
    queue = (uint32_t *)xmalloc((size_t)nb * sizeof *queue);
    succ = (SirBlock *)xmalloc((size_t)maxsucc * sizeof *succ);
    for (i = 0; i < nb; i++)
        parent[i] = SIR_NONE;
    if (b->entry < nb) {
        parent[b->entry] = b->entry;
        queue[tail++] = b->entry;
    }
    while (head < tail && !found) {
        uint32_t u = queue[head++];
        uint32_t ns = sir_succs(b, u, succ), j;

        for (j = 0; j < ns && j < maxsucc; j++) {
            SirBlock w = succ[j];

            if (w >= nb || parent[w] != SIR_NONE)
                continue;
            parent[w] = u;
            queue[tail++] = w;
            if (w == target) {
                found = true;
                break;
            }
        }
    }
    if (parent[target] != SIR_NONE) {
        uint32_t *path = (uint32_t *)xmalloc((size_t)nb * sizeof *path);
        uint32_t n = 0, cur = target;

        while (cur != b->entry && n < nb) {
            path[n++] = cur;
            cur = parent[cur];
        }
        path[n++] = b->entry;
        sb_clear(out);
        for (i = n; i > 0; i--) {
            if (i != n)
                sb_puts(out, " -> ");
            sb_printf(out, "B%u", (unsigned)path[i - 1]);
        }
        free(path);
        found = true;
    } else {
        found = false;
    }
    free(succ);
    free(queue);
    free(parent);
    return found;
}

static void div_e019(CheckCx *cx, SirBody *b, SirBlock retblk) {
    Sb sb;
    DiagId id;
    const SirTerm *t;
    const char *nm;

    if (!cx || !cx->diags || !b || retblk >= b->nblocks)
        return;
    sb_init(&sb);
    if (!div_path(b, retblk, &sb)) {
        sb_free(&sb);
        return;
    }
    nm = div_name(b);
    id = diag_add(cx->diags, SEV_ERROR, E_019, b->pos,
                  "function `%s` is declared `diverges` but its body may "
                  "return: path %s reaches the exit",
                  nm, sb_str(&sb));
    t = &b->blocks[retblk].term;
    if (id != DIAG_NONE && div_origin_source(&t->org))
        diag_note(cx->diags, id, t->org.pos, "the exit is reached here");
    sb_free(&sb);
}

int diverge_run(CheckCx *cx, SirBody *b) {
    SirBlock *order = NULL;
    uint8_t *reach = NULL;
    DivPos *seen = NULL;
    size_t nseen = 0, capseen = 0;
    uint32_t norder = 0, i, nb;
    size_t before;
    bool diverges;

    if (!cx || !b || !b->nblocks)
        return 0;
    before = cx->diags ? diags_count(cx->diags, SEV_ERROR) : 0;
    nb = b->nblocks;
    reach = (uint8_t *)xcalloc(nb, 1);
    order = (SirBlock *)xmalloc((size_t)nb * sizeof *order);
    sir_rpo(b, order, &norder);
    for (i = 0; i < norder; i++)
        reach[order[i]] = 1;

    /* unreachable_code lint */
    if (cx->diags) {
        for (i = 0; i < nb; i++) {
            const SirBlockData *bd;
            uint32_t j;

            if (reach[i])
                continue;
            bd = &b->blocks[i];
            for (j = 0; j < bd->nstmt; j++) {
                const SirStmt *s = &bd->stmt[j];

                if (!div_stmt_lints(s) || !div_origin_source(&s->org))
                    continue;
                if (div_pos_seen(&seen, &nseen, &capseen, s->org.pos))
                    continue;
                (void)diag_lint(cx->diags, LINT_UNREACHABLE_CODE,
                                s->org.pos, "unreachable code");
            }
            if (div_term_lints(&bd->term) &&
                div_origin_source(&bd->term.org) &&
                !div_is_final_return(b, &bd->term) &&
                !div_pos_seen(&seen, &nseen, &capseen, bd->term.org.pos)) {
                (void)diag_lint(cx->diags, LINT_UNREACHABLE_CODE,
                                bd->term.org.pos, "unreachable code");
            }
        }
    }

    /* E019: a diverging function may not have a reachable exit. */
    diverges = (b->flags & BODY_DIVERGES) != 0 ||
               (b->sig && b->sig->diverges);
    if (diverges) {
        SirBlock retblk = SIR_NONE;

        for (i = 0; i < nb; i++) {
            if (reach[i] && b->blocks[i].term.kind == TM_RETURN) {
                retblk = i;
                break;
            }
        }
        if (retblk != SIR_NONE)
            div_e019(cx, b, retblk);
    }

    free(seen);
    free(order);
    free(reach);
    if (!cx->diags)
        return 0;
    return (int)(diags_count(cx->diags, SEV_ERROR) - before);
}
