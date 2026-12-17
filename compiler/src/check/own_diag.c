/* Ownership diagnostics for the M5 borrow checker
 * (spec/borrow-checker.md §10.2, §10.3, §10.7; Q79, Q82, Q124, SI-066;
 * compiler/docs/sir.md "Diagnostic classification").
 *
 * Every E002/E012 message of the ownership pass is built here:
 *
 *   - a move or release site is reported by source position (the note points
 *     at the statement that moved, freed, dropped or consumed the value);
 *   - an error inside a copied `defer` body (Q79) names the exit edge of the
 *     copy and is reported once at the defer body's source position;
 *   - identical diagnostics at one source position are deduplicated, so the
 *     copies of one `defer` body produce one diagnostic;
 *   - a use after a join-edge static drop (SI-066) carries a note naming the
 *     branch that kept the value owned and the inserted drop, and suggests
 *     holding the value in an `Option` and using `take()`;
 *   - a use after a by-value destructure names the destructure that consumed
 *     the value and its unbound owner parts (Q124).
 *
 * `own_report_implicit_drop` emits the `implicit_drop` lint for one drop
 * inserted by drop elaboration. */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "own_int.h"

#include "base/codes.h"
#include "base/lint.h"
#include "intern.h"
#include "sir/intrin.h"

/* ---- small helpers ---- */

static const char *local_name(const SirBody *b, SirLocal local) {
    const char *p;

    if (!b || local >= b->nlocals || !b->locals)
        return "?";
    p = b->locals[local].name ? intern_str_any(b->locals[local].name) : NULL;
    return p && p[0] ? p : "?";
}

static bool origin_has_source(const SirOrigin *org) {
    return org && (org->hir != SIR_NONE || org->hexpr != NULL);
}

static const char *edge_word(uint8_t edge) {
    switch (edge) {
    case 0: return "fall";
    case 1: return "break";
    case 2: return "continue";
    case 3: return "return";
    case 4: return "try";
    case 5: return "goto";
    default: return "exit";
    }
}

/* Q79: an origin inside a copied `defer` body carries the copy id in
 * `defer`; name the exit edge the copy runs on. */
static void defer_suffix(const SirOrigin *org, char *out, size_t cap) {
    if (!out || !cap)
        return;
    out[0] = '\0';
    if (!org || org->defer == SIR_NONE)
        return;
    if (org->edge == 0) {
        /* The builder records the exit-edge kind on exit-sequence statements
         * of a defer copy, but ordinary expressions in the copied body carry
         * edge 0; do not misreport them as the fall-through edge. */
        snprintf(out, cap, " in the `defer` body on the exit edge");
        return;
    }
    snprintf(out, cap, " in the `defer` body on the %s exit edge",
             edge_word(org->edge));
}

static uint64_t hash_msg(const char *s) {
    uint64_t h = 1469598103934665603ull;

    if (!s)
        return h;
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= 1099511628211ull;
    }
    return h;
}

static bool pos_key_seen(OwnCx *oc, uint32_t code, Pos at, SirLocal local,
                         uint64_t msg) {
    size_t i;

    if (!oc)
        return false;
    for (i = 0; i < oc->ndiag_keys; i++) {
        const OwnDiagKey *k = &oc->diag_keys[i];

        if (k->code == code && k->file == at.file && k->off == at.off &&
            k->local == local && k->msg == msg)
            return true;
    }
    if (oc->ndiag_keys == oc->capdiag_keys) {
        size_t cap = oc->capdiag_keys ? oc->capdiag_keys * 2 : 16;

        oc->diag_keys = (OwnDiagKey *)xrealloc(oc->diag_keys,
                                               cap * sizeof *oc->diag_keys);
        oc->capdiag_keys = cap;
    }
    oc->diag_keys[oc->ndiag_keys].code = code;
    oc->diag_keys[oc->ndiag_keys].file = at.file;
    oc->diag_keys[oc->ndiag_keys].off = at.off;
    oc->diag_keys[oc->ndiag_keys].local = local;
    oc->diag_keys[oc->ndiag_keys].msg = msg;
    oc->ndiag_keys++;
    return false;
}

static uint64_t dedupe_key(SirLocal local, SirPt site) {
    return ((uint64_t)local << 32) | (uint64_t)(uint32_t)site;
}

static bool dedupe_seen(OwnCx *oc, SirLocal local, SirPt site) {
    uint64_t key = dedupe_key(local, site);
    size_t i;

    for (i = 0; i < oc->ndedupe; i++)
        if (oc->dedupe[i] == key)
            return true;
    if (oc->ndedupe == oc->capdedupe) {
        size_t cap = oc->capdedupe ? oc->capdedupe * 2 : 16;

        oc->dedupe = (uint64_t *)xrealloc(oc->dedupe, cap * sizeof *oc->dedupe);
        oc->capdedupe = cap;
    }
    oc->dedupe[oc->ndedupe++] = key;
    return false;
}

/* ---- point and edge queries ---- */

static bool point_stmt(const SirBody *b, SirPt pt, const SirStmt **stmt,
                       const SirTerm **term) {
    uint32_t i;

    if (stmt)
        *stmt = NULL;
    if (term)
        *term = NULL;
    if (!b || pt == SIR_NONE)
        return false;
    for (i = 0; i < b->nblocks; i++) {
        const SirBlockData *bd = &b->blocks[i];

        if (bd->first == SIR_NONE)
            continue;
        if (pt >= bd->first && pt < bd->first + bd->nstmt) {
            if (stmt)
                *stmt = &bd->stmt[pt - bd->first];
            return true;
        }
        if (pt == bd->first + bd->nstmt) {
            if (term)
                *term = &bd->term;
            return true;
        }
    }
    return false;
}

static void describe_site(const SirBody *b, SirPt site, char *buf,
                          size_t cap) {
    const SirStmt *s = NULL;
    const SirTerm *t = NULL;

    if (!buf || !cap)
        return;
    snprintf(buf, cap, "value moved here");
    if (!point_stmt(b, site, &s, &t))
        return;
    if (s) {
        if (s->kind == ST_CONSUME) {
            snprintf(buf, cap,
                     "value consumed by the by-value destructure here; its "
                     "unbound owner parts are dropped at the arm start");
        } else if (s->kind == ST_FREE) {
            snprintf(buf, cap, "value freed here");
        } else if (s->kind == ST_DROP && s->u.drop.dk == DROP_EXPLICIT) {
            snprintf(buf, cap, "value dropped here");
        }
    } else if (t && t->kind == TM_CALL &&
               t->u.call.callee.kind == CL_INTRINSIC) {
        if (t->u.call.callee.intrinsic == (uint16_t)IN_FREE)
            snprintf(buf, cap, "value freed here");
        else if (t->u.call.callee.intrinsic == (uint16_t)IN_DROP)
            snprintf(buf, cap, "value dropped here");
    }
}

static bool term_has_succ(const SirTerm *t, SirBlock target) {
    uint32_t i;

    if (!t)
        return false;
    switch (t->kind) {
    case TM_GOTO:
        return t->u.go == target;
    case TM_SWITCH:
        if (t->u.sw.cases) {
            for (i = 0; i < t->u.sw.ncase; i++)
                if (t->u.sw.cases[i].target == target)
                    return true;
        }
        return t->u.sw.otherwise == target;
    case TM_CALL:
        return t->u.call.target == target;
    default:
        return false;
    }
}

/* A source position for the edge PRED -> SUCC: the predecessor terminator's
 * origin when it has one, else the last source statement of PRED, else the
 * first source point of SUCC, else the body position. */
static Pos edge_origin_pos(const SirBody *b, SirBlock pred, SirBlock succ) {
    const SirBlockData *bd;
    uint32_t i;

    if (!b)
        return (Pos){ 0, 0 };
    if (pred < b->nblocks) {
        bd = &b->blocks[pred];
        if (origin_has_source(&bd->term.org))
            return bd->term.org.pos;
        i = bd->nstmt;
        while (i-- > 0) {
            if (origin_has_source(&bd->stmt[i].org))
                return bd->stmt[i].org.pos;
        }
    }
    if (succ < b->nblocks) {
        bd = &b->blocks[succ];
        for (i = 0; i < bd->nstmt; i++) {
            if (origin_has_source(&bd->stmt[i].org))
                return bd->stmt[i].org.pos;
        }
        if (origin_has_source(&bd->term.org))
            return bd->term.org.pos;
    }
    return b->pos;
}

static Pos join_origin_pos(const SirBody *b, SirBlock blk) {
    const SirBlockData *bd;
    uint32_t i;

    if (!b || blk >= b->nblocks)
        return b ? b->pos : (Pos){ 0, 0 };
    bd = &b->blocks[blk];
    for (i = 0; i < bd->nstmt; i++) {
        if (origin_has_source(&bd->stmt[i].org))
            return bd->stmt[i].org.pos;
    }
    if (origin_has_source(&bd->term.org))
        return bd->term.org.pos;
    return b->pos;
}

/* Replays PRED from its block-entry state with diagnostics off to obtain its
 * exit state for LOCAL.  Used only when an E002 has to tell whether the
 * value entered the current block as a join-edge drop. */
static bool pred_exit_state(OwnCx *oc, SirBlock pred, SirLocal local,
                            OwnState *out) {
    const SirBody *b;
    const SirBlockData *bd;
    OwnState *st;
    SirPt *si;
    uint32_t nloc, j;
    bool saved_report;
    SirBlock saved_block;
    SirPt saved_pt;

    if (!oc || !oc->b || !oc->own || !oc->own->entry)
        return false;
    b = oc->b;
    nloc = b->nlocals;
    if (pred >= b->nblocks || local >= nloc || nloc == 0)
        return false;
    st = (OwnState *)xmalloc((size_t)nloc * sizeof *st);
    si = (SirPt *)xmalloc((size_t)nloc * sizeof *si);
    memcpy(st, &oc->own->entry[(size_t)pred * nloc],
           (size_t)nloc * sizeof *st);
    if (oc->own->move_site) {
        memcpy(si, &oc->own->move_site[(size_t)pred * nloc],
               (size_t)nloc * sizeof *si);
    } else {
        for (j = 0; j < nloc; j++)
            si[j] = SIR_NONE;
    }
    saved_report = oc->report;
    saved_block = oc->cur_block;
    saved_pt = oc->cur_pt;
    oc->report = false;
    oc->cur_block = pred;
    bd = &b->blocks[pred];
    for (j = 0; j < bd->nstmt; j++) {
        SirPt pt = bd->first == SIR_NONE ? SIR_NONE : bd->first + j;

        oc->cur_pt = pt;
        own_xfer_stmt(oc, &bd->stmt[j], pt, st, si);
    }
    {
        SirPt pt = bd->first == SIR_NONE ? SIR_NONE : bd->first + bd->nstmt;

        oc->cur_pt = pt;
        own_xfer_term(oc, &bd->term, pt, st, si);
    }
    oc->report = saved_report;
    oc->cur_block = saved_block;
    oc->cur_pt = saved_pt;
    if (out)
        *out = st[local];
    free(si);
    free(st);
    return true;
}

/* SI-066: true when the Moved state of LOCAL at the entry of BLK comes from
 * a join with a predecessor on which LOCAL is still Owned (the edge that
 * receives an inserted static drop). */
static bool find_join_drop(OwnCx *oc, SirLocal local, SirBlock blk,
                           SirPt site, SirBlock *branch, Pos *branch_pos) {
    const SirBody *b;
    uint32_t nloc, p;

    if (!oc || !oc->b || !oc->own || !oc->own->entry)
        return false;
    b = oc->b;
    nloc = b->nlocals;
    if (blk >= b->nblocks || local >= nloc)
        return false;
    if (oc->own->entry[(size_t)blk * nloc + local] != OS_MOVED)
        return false;
    if (oc->own->move_site &&
        oc->own->move_site[(size_t)blk * nloc + local] != site)
        return false;
    for (p = 0; p < b->nblocks; p++) {
        OwnState po = OS_NONE;

        if (oc->reach && !oc->reach[p])
            continue;
        if (!term_has_succ(&b->blocks[p].term, blk))
            continue;
        if (!pred_exit_state(oc, p, local, &po))
            continue;
        if (po == OS_OWNED) {
            if (branch)
                *branch = p;
            if (branch_pos)
                *branch_pos = edge_origin_pos(b, p, blk);
            return true;
        }
    }
    return false;
}

/* ---- E002 / E012 ---- */

static void vreport(OwnCx *oc, unsigned code, const SirOrigin *org,
                    const char *fmt, va_list ap) {
    char base[512];
    char suffix[160];
    char msg[704];
    SirOrigin zero;
    Pos at;
    uint64_t h;

    if (!oc || !oc->report)
        return;
    if (!org) {
        memset(&zero, 0, sizeof zero);
        zero.defer = SIR_NONE;
        org = &zero;
    }
    vsnprintf(base, sizeof base, fmt, ap);
    defer_suffix(org, suffix, sizeof suffix);
    snprintf(msg, sizeof msg, "%s%s", base, suffix);
    at = org->pos;
    h = hash_msg(msg);
    if (pos_key_seen(oc, code, at, SIR_NONE, h))
        return;
    oc->nerr++;
    if (oc->cx && oc->cx->diags)
        (void)diag_add(oc->cx->diags, SEV_ERROR, code, at, "%s", msg);
}

void own_report_e002_org(OwnCx *oc, const SirOrigin *org, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    vreport(oc, E_002, org, fmt, ap);
    va_end(ap);
}

void own_report_e012_org(OwnCx *oc, const SirOrigin *org, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    vreport(oc, E_012, org, fmt, ap);
    va_end(ap);
}

static SirOrigin origin_from_pos(Pos at, HirId hir) {
    SirOrigin o;

    memset(&o, 0, sizeof o);
    o.pos = at;
    o.hir = hir;
    o.defer = SIR_NONE;
    return o;
}

void own_report_e002(OwnCx *oc, Pos at, HirId hir, const char *fmt, ...) {
    SirOrigin org = origin_from_pos(at, hir);
    va_list ap;

    va_start(ap, fmt);
    vreport(oc, E_002, &org, fmt, ap);
    va_end(ap);
}

void own_report_e012(OwnCx *oc, Pos at, HirId hir, const char *fmt, ...) {
    SirOrigin org = origin_from_pos(at, hir);
    va_list ap;

    va_start(ap, fmt);
    vreport(oc, E_012, &org, fmt, ap);
    va_end(ap);
}

void own_report_moved_org(OwnCx *oc, SirLocal local, OwnState st, SirPt site,
                          const SirOrigin *org, const char *what) {
    const SirBody *b;
    const char *nm, *word;
    bool freed = st == OS_FREED;
    bool loop;
    SirBlock header = SIR_NONE;
    SirOrigin zero;
    char base[512];
    char suffix[160];
    char msg[704];
    DiagId id = DIAG_NONE;

    if (!oc || !oc->report)
        return;
    if (dedupe_seen(oc, local, site))
        return;
    if (!org) {
        memset(&zero, 0, sizeof zero);
        zero.defer = SIR_NONE;
        org = &zero;
    }
    if (pos_key_seen(oc, E_002, org->pos, local, 0))
        return;
    b = oc->b;
    nm = local_name(b, local);
    word = freed ? "freed" : "moved";
    loop = own_loop_provenance(oc, local, site, &header);
    defer_suffix(org, suffix, sizeof suffix);
    if (loop) {
        snprintf(base, sizeof base,
                 "%s of %s value `%s` in a loop: the back-edge %s it; "
                 "reassign `%s` on every path back, or move it only on a path "
                 "that leaves the loop",
                 what, word, nm, freed ? "released" : "moved", nm);
    } else {
        snprintf(base, sizeof base, "%s of %s value `%s`", what, word, nm);
    }
    snprintf(msg, sizeof msg, "%s%s", base, suffix);
    oc->nerr++;
    if (!oc->cx || !oc->cx->diags)
        return;
    id = diag_add(oc->cx->diags, SEV_ERROR, E_002, org->pos, "%s", msg);
    if (id == DIAG_NONE)
        return;
    if (site != SIR_NONE) {
        Pos mp;
        HirId mh;

        if (own_point_origin(b, site, &mp, &mh)) {
            char desc[192];

            describe_site(b, site, desc, sizeof desc);
            diag_note(oc->cx->diags, id, mp, "%s", desc);
        }
    }
    if (!loop && site != SIR_NONE) {
        SirBlock branch = SIR_NONE;
        Pos bp = b ? b->pos : (Pos){ 0, 0 };

        if (find_join_drop(oc, local, oc->cur_block, site, &branch, &bp)) {
            Pos jp = join_origin_pos(b, oc->cur_block);

            diag_note(oc->cx->diags, id, bp,
                      "`%s` is still owned on the branch through B%u and is "
                      "dropped there by an inserted static drop before the "
                      "join at B%u",
                      nm, (unsigned)branch, (unsigned)oc->cur_block);
            diag_note(oc->cx->diags, id, jp,
                      "to move `%s` conditionally, hold it in an `Option`: "
                      "`var opt = Some(%s);` and move it out later with "
                      "`opt.take()`",
                      nm, nm);
        }
    }
}

void own_report_moved(OwnCx *oc, SirLocal local, OwnState st, SirPt site,
                      Pos at, HirId hir, const char *what) {
    SirOrigin org = origin_from_pos(at, hir);

    own_report_moved_org(oc, local, st, site, &org, what);
}

/* ---- implicit_drop lint ---- */

void own_report_implicit_drop(CheckCx *cx, const SirBody *b, SirLocal local,
                              SirBlock branch, SirBlock join, Pos at) {
    const char *nm;

    if (!cx || !cx->diags)
        return;
    nm = local_name(b, local);
    if (branch == SIR_NONE) {
        (void)diag_lint(cx->diags, LINT_IMPLICIT_DROP, at,
                        "drop of `%s` inserted at end of the function entry "
                        "edge before the join at B%u",
                        nm, (unsigned)join);
    } else {
        (void)diag_lint(cx->diags, LINT_IMPLICIT_DROP, at,
                        "drop of `%s` inserted at end of branch B%u before "
                        "the join at B%u",
                        nm, (unsigned)branch, (unsigned)join);
    }
}
