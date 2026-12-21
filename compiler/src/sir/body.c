#include <string.h>

#include "tyview.h"

/* Body, local, block, statement, terminator and loan constructors for SIR
 * (compiler/docs/sir.md).  SirBody and SirBlockData expose only counts and
 * pointers, so the capacity of every growable SIR vector is kept in an
 * arena-owned header immediately before the element array.  Growth copies
 * the old elements and leaves the unused tail zeroed; arena memory is never
 * freed individually. */

typedef struct SirArrHdr {
    size_t cap;
} SirArrHdr;

/* The data pointer must stay 16-byte aligned (arena_alloc alignment), so the
 * header occupies a rounded-up multiple of 16 bytes. */
#define SIR_ARR_HDR ((sizeof(SirArrHdr) + (size_t)15) & ~(size_t)15)

_Static_assert(sizeof(SirArrHdr) <= SIR_ARR_HDR, "SIR vector header too small");

static void *sir_arr_data(unsigned char *raw) {
    return raw + SIR_ARR_HDR;
}

static size_t sir_arr_cap(const void *data) {
    const SirArrHdr *h;

    if (!data)
        return 0;
    h = (const SirArrHdr *)((const unsigned char *)data - SIR_ARR_HDR);
    return h->cap;
}

/* Returns DATA or a larger arena-owned copy with room for NEED elements.
 * OLDDATA is NULL only when OLDN is 0.  The byte count is checked for
 * overflow by base_cap_grow and by the header addition below. */
static void *sir_arr_grow(Arena *a, void *olddata, uint32_t oldn, size_t need, size_t esz,
                          const char *what) {
    size_t cap = sir_arr_cap(olddata), ncap;
    unsigned char *raw;
    void *data;

    if (need <= cap)
        return olddata;
    ncap = base_cap_grow(cap, need, esz, what);
    if (ncap > (SIZE_MAX - SIR_ARR_HDR) / esz)
        base_alloc_too_large(what);
    raw = (unsigned char *)arena_alloc(a, SIR_ARR_HDR + ncap * esz);
    ((SirArrHdr *)raw)->cap = ncap;
    data = sir_arr_data(raw);
    if (olddata && oldn)
        memcpy(data, olddata, (size_t)oldn * esz);
    return data;
}

SirBody *sir_body_new(Arena *a, Sym name, HirId decl, Pos pos, const TyView *tv) {
    SirBody *b = (SirBody *)arena_alloc(a, sizeof *b);

    b->name = name;
    b->decl = decl;
    b->pos = pos;
    b->entry = SIR_NONE;
    b->tv = tv;
    b->arena = a;
    return b;
}

SirLocal sir_new_local(SirBody *b, SirTy ty, Sym name, uint16_t flags, Pos pos) {
    SirLocalDecl *d;
    uint32_t id;

    if (!b || b->nlocals == UINT32_MAX)
        return SIR_NONE;
    b->locals = (SirLocalDecl *)sir_arr_grow(b->arena, b->locals, b->nlocals,
                                             (size_t)b->nlocals + 1, sizeof *b->locals,
                                             "SIR local");
    id = b->nlocals++;
    d = &b->locals[id];
    d->ty = ty;
    d->name = name;
    d->flags = flags;
    d->pos = pos;
    d->bind = SIR_NONE;
    d->scope_kind = 0;
    return id;
}

SirBlock sir_new_block(SirBody *b) {
    SirBlockData *bd;
    uint32_t id;

    if (!b || b->nblocks == UINT32_MAX)
        return SIR_NONE;
    b->blocks = (SirBlockData *)sir_arr_grow(b->arena, b->blocks, b->nblocks,
                                             (size_t)b->nblocks + 1, sizeof *b->blocks,
                                             "SIR block");
    id = b->nblocks++;
    bd = &b->blocks[id];
    /* A block is terminated only by sir_set_term.  0xFF is outside the
     * closed SirTermKind range so a verifier can reject an unset terminator
     * instead of reading it as TM_GOTO 0. */
    bd->term.kind = 0xFF;
    bd->term.org.hir = SIR_NONE;
    bd->term.org.defer = SIR_NONE;
    bd->first = SIR_NONE;
    return id;
}

void sir_push_stmt(SirBody *b, SirBlock blk, SirStmt s) {
    SirBlockData *bd;

    if (!b || blk >= b->nblocks)
        return;
    bd = &b->blocks[blk];
    if (bd->nstmt == UINT32_MAX)
        base_alloc_too_large("SIR block statements");
    bd->stmt = (SirStmt *)sir_arr_grow(b->arena, bd->stmt, bd->nstmt,
                                       (size_t)bd->nstmt + 1, sizeof *bd->stmt,
                                       "SIR block statements");
    bd->stmt[bd->nstmt++] = s;
}

void sir_set_term(SirBody *b, SirBlock blk, SirTerm t) {
    if (!b || blk >= b->nblocks)
        return;
    b->blocks[blk].term = t;
}

void sir_add_region(SirBody *b, SirRegion r) {
    if (!b || b->nregions == UINT32_MAX)
        return;
    b->regions = (SirRegion *)sir_arr_grow(b->arena, b->regions, b->nregions,
                                           (size_t)b->nregions + 1, sizeof *b->regions,
                                           "SIR regions");
    b->regions[b->nregions++] = r;
}

SirLoan sir_new_loan(SirBody *b, SirLoanInfo li) {
    uint32_t id;

    if (!b || b->nloans == UINT32_MAX)
        return SIR_NONE;
    b->loans = (SirLoanInfo *)sir_arr_grow(b->arena, b->loans, b->nloans,
                                           (size_t)b->nloans + 1, sizeof *b->loans,
                                           "SIR loan");
    id = b->nloans++;
    /* Reserve/activate points are computed by loan flow from the final
     * numbering; the constructor never keeps a builder-supplied point. */
    li.reserve = SIR_NONE;
    li.activate = SIR_NONE;
    b->loans[id] = li;
    return id;
}

static bool sir_excl_view_kind(SirTyKind k) {
    return k == STK_MUT || k == STK_SLICE_MUT || k == STK_DYN_MUT;
}

void sir_classify_locals(SirBody *b) {
    const TyView *tv;
    uint32_t i;

    if (!b)
        return;
    tv = b->tv;
    for (i = 0; i < b->nlocals; i++) {
        SirLocalDecl *d = &b->locals[i];
        /* These flags describe the declaration site and come from the
         * builder; the remaining flags are derived from the TyView here. */
        uint16_t f = (uint16_t)(d->flags & (LF_ARG | LF_RET | LF_VAR | LF_TEMP | LF_UPVAR));
        SirTy ty = d->ty;

        if (tv && ty) {
            void *cx = tv->cx;

            if (tv->is_copy && tv->is_copy(cx, ty))
                f |= LF_COPY;
            if (tv->needs_drop && tv->needs_drop(cx, ty))
                f |= (uint16_t)(LF_NEEDS_DROP | LF_OWNER);
            if (tv->gc_carrying && tv->gc_carrying(cx, ty))
                f |= LF_GC_CARRYING;
            if (tv->kind && sir_excl_view_kind(tv->kind(cx, ty)))
                f |= LF_EXCL_VIEW;
        }
        d->flags = f;
    }
}
