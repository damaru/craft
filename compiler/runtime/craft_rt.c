#define _DEFAULT_SOURCE 1

#include "craft_trap.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

/* Every allocation carries a header that is a multiple of max_align_t, so the
   payload after it has the alignment malloc promised.  LIVE blocks sit in a
   singly linked list; sc_free unlinks before it releases, so a second free of
   the same block is not on the list and traps.

   B1 (slice-carry-b): a double free used to be detectable only while the block
   was off the live list.  If malloc handed the same address back to a new
   allocation, the stale pointer looked live again.  Freed blocks now go into a
   bounded quarantine ring (SC_QCAP) instead of straight back to malloc, and
   each block carries a monotonically increasing generation.  sc_free refuses a
   pointer whose header is still in the ring, and sc_alloc only ever hands out
   an address the ring is not holding, so a stale free traps while a genuine
   new allocation at the same address (after the ring has evicted the old
   block) frees normally.  The cost is bounded: at most SC_QCAP freed blocks are
   retained at a time; the payload is poisoned on free so a use-after-free
   reads deterministic bytes.

   B2 (slice-carry-b): poison alone left a use-after-free looking like a live
   value.  Blocks of at least SC_MMAP_MIN bytes now come from a page-granular
   mmap region -- [header page][payload pages][guard page] -- and sc_free
   mprotects the payload PROT_NONE, so any read or write after free faults
   immediately instead of reading poison.  The trade-offs are page granularity
   (a large block rounds up to whole pages and carries two extra pages of
   overhead) and the fact that only large blocks get this treatment: small
   blocks keep the malloc backing that `own(T)` normally uses and remain
   poison-only.  The whole region is munmap'd when the quarantine ring evicts
   the block, so a faulting block is eventually returned to the OS. */

typedef union ScHdr {
    max_align_t pad;
    struct {
        uint64_t magic;
        uint64_t gen;
        size_t size;
        size_t map_len;         /* 0 for a malloc block, mmap length otherwise */
        void *base;             /* mmap base, NULL for a malloc block */
        union ScHdr *next;
    } h;
} ScHdr;

#define SC_MAGIC_LIVE UINT64_C(0x5343465245454C49)
#define SC_MAGIC_DEAD UINT64_C(0x5343465245454144)
#define SC_POISON 0xDDu
#define SC_QCAP 64
#define SC_MMAP_MIN ((size_t)65536)

/* A quarantined block keeps both its address and the generation it had when it
   was freed, so the record cannot be confused with a later allocation that
   happens to reuse the address after this one is evicted. */
typedef struct ScQRec {
    ScHdr *hd;
    uint64_t gen;
} ScQRec;

static ScHdr *sc_live;
static uint64_t sc_gen;
static ScQRec sc_q[SC_QCAP];
static unsigned sc_qhead;
static unsigned sc_qn;

static const char *kind_msg(int k)
{
    switch (k) {
    case SC_TRAP_DIV_ZERO: return "division by zero";
    case SC_TRAP_DIV_OVERFLOW: return "division overflow (MIN / -1)";
    case SC_TRAP_REM_ZERO: return "remainder by zero";
    case SC_TRAP_REM_OVERFLOW: return "remainder overflow (MIN % -1)";
    case SC_TRAP_SHIFT: return "shift amount out of range";
    case SC_TRAP_FLOAT_CONV: return "float to integer conversion out of range or NaN";
    case SC_TRAP_INT_CONV: return "integer conversion out of range";
    case SC_TRAP_REQUIRES: return "requirement not satisfied";
    case SC_TRAP_KEY_ABSENT: return "key absent";
    case SC_TRAP_DROP: return "drop of a value that is not droppable";
    case SC_TRAP_ALLOC: return "allocation failed";
    case SC_TRAP_UNREACHABLE: return "reached unreachable code";
    case SC_TRAP_OVERFLOW: return "arithmetic overflow";
    case SC_TRAP_BOUNDS: return "index out of bounds";
    default: return "trap";
    }
}

static void report(const char *file, unsigned line, unsigned col, const char *msg)
    SC_NORETURN;

static void report(const char *file, unsigned line, unsigned col, const char *msg)
{
    fprintf(stderr, "craft trap: %s at %s:%u:%u\n", msg,
            file ? file : "<unknown>", line, col);
    fflush(stderr);
    abort();
}

void sc_trap(const char *file, unsigned line, unsigned col, int kind)
{
    report(file, line, col, kind_msg(kind));
}

void sc_trap_op(const char *file, unsigned line, unsigned col, int kind,
                const char *what, int nvals, sc_val a, sc_val b)
{
    (void)nvals;
    (void)a;
    (void)b;
    report(file, line, col, what ? what : kind_msg(kind));
}

void sc_trap_bounds(const char *file, unsigned line, unsigned col,
                    sc_val idx, uint64_t len)
{
    char msg[96], num[32];

    if (idx.neg)
        snprintf(num, sizeof num, "-%" PRIu64, idx.mag);
    else
        snprintf(num, sizeof num, "%" PRIu64, idx.mag);
    snprintf(msg, sizeof msg, "index %s out of bounds for length %" PRIu64, num, len);
    report(file, line, col, msg);
}

void sc_program_init(void)
{
}

static int q_find(ScHdr *hd)
{
    unsigned i;

    for (i = 0; i < sc_qn; i++) {
        ScQRec *r = &sc_q[(sc_qhead + i) % SC_QCAP];

        if (r->hd == hd && r->gen == hd->h.gen)
            return 1;
    }
    return 0;
}

static void release_block(ScHdr *hd)
{
    if (hd->h.map_len)
        munmap(hd->h.base, hd->h.map_len);
    else
        free(hd);
}

static void q_push(ScHdr *hd)
{
    ScQRec *r;

    if (sc_qn == SC_QCAP) {
        r = &sc_q[sc_qhead];
        release_block(r->hd);
        r->hd = hd;
        r->gen = hd->h.gen;
        sc_qhead = (sc_qhead + 1) % SC_QCAP;
        return;
    }
    r = &sc_q[(sc_qhead + sc_qn) % SC_QCAP];
    r->hd = hd;
    r->gen = hd->h.gen;
    sc_qn++;
}

static size_t page_size(void)
{
    static size_t cached;

    if (cached == 0) {
        long v = sysconf(_SC_PAGESIZE);

        cached = v > 0 ? (size_t)v : (size_t)4096;
    }
    return cached;
}

void *sc_alloc(size_t n)
{
    ScHdr *hd;

    if (n > SIZE_MAX - sizeof *hd)
        report("craft_rt.c", 0, 0, "allocation size overflow");
    if (n >= SC_MMAP_MIN) {
        size_t pg = page_size();
        size_t npages, len;
        char *base, *pay;

        if (n > SIZE_MAX - 3 * pg)
            report("craft_rt.c", 0, 0, "allocation size overflow");
        npages = (n + pg - 1) / pg;
        len = pg + npages * pg + pg;
        base = mmap(NULL, len, PROT_READ | PROT_WRITE,
                    MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (base == MAP_FAILED)
            report("craft_rt.c", 0, 0, kind_msg(SC_TRAP_ALLOC));
        if (mprotect(base + pg + npages * pg, pg, PROT_NONE) != 0)
            report("craft_rt.c", 0, 0, "guard page protection failed");
        /* The header sits at the end of the first page, immediately before the
           payload, so (ScHdr *)p - 1 finds it for a payload at base + pg just
           as it does for a malloc block.  The header page stays readable when
           the payload is protected, so the quarantine can still inspect it. */
        hd = (ScHdr *)(void *)(base + pg - sizeof *hd);
        pay = base + pg;
        hd->h.magic = SC_MAGIC_LIVE;
        hd->h.gen = ++sc_gen;
        hd->h.size = n;
        hd->h.map_len = len;
        hd->h.base = base;
        hd->h.next = sc_live;
        sc_live = hd;
        return pay;
    }
    hd = malloc(sizeof *hd + n);
    if (!hd)
        report("craft_rt.c", 0, 0, kind_msg(SC_TRAP_ALLOC));
    hd->h.magic = SC_MAGIC_LIVE;
    hd->h.gen = ++sc_gen;
    hd->h.size = n;
    hd->h.map_len = 0;
    hd->h.base = NULL;
    hd->h.next = sc_live;
    sc_live = hd;
    return hd + 1;
}

void sc_free(void *p)
{
    ScHdr *hd, **pp;

    if (!p)
        return;
    hd = (ScHdr *)p - 1;
    if (q_find(hd))
        report("craft_rt.c", 0, 0,
               "free of a pointer that is not live (stale or double free)");
    for (pp = &sc_live; *pp != NULL; pp = &(*pp)->h.next) {
        if (*pp == hd)
            break;
    }
    if (*pp == NULL)
        report("craft_rt.c", 0, 0,
               "free of a pointer that is not live (double free or foreign pointer)");
    *pp = hd->h.next;
    if (hd->h.map_len) {
        size_t pg = page_size();
        size_t npages = (hd->h.size + pg - 1) / pg;

        if (mprotect((char *)hd->h.base + pg, npages * pg, PROT_NONE) != 0)
            report("craft_rt.c", 0, 0, "use-after-free protection failed");
    } else if (hd->h.size != 0) {
        memset(p, SC_POISON, hd->h.size);
    }
    hd->h.magic = SC_MAGIC_DEAD;
    hd->h.next = NULL;
    q_push(hd);
}

/* -------------------------------------------------------------------------- */
/* Craft stdlib allocation wrappers (sc_rt_alloc / sc_rt_realloc / sc_rt_free)  */
/* and raw-pointer-to-slice helper (sc_slice_from_raw_u8).                     */
/*                                                                             */
/* The std modules (vec/arena/rc/str) were written against these names; the     */
/* runtime only provides sc_alloc / sc_free.  These wrappers adapt the ABI      */
/* without changing the public Craft API: sc_rt_alloc multiplies count and      */
/* element size, sc_rt_realloc allocates a new block, copies the smaller of the */
/* old and new sizes, and releases the old block, and sc_rt_free delegates.     */
/* sc_alloc aborts on exhaustion, so the wrappers cannot report failure as a    */
/* null return; the Craft-side null checks stay as defensive dead code.         */
/* -------------------------------------------------------------------------- */

void *sc_rt_alloc(size_t n, size_t elem_size)
{
    size_t total;
    if (elem_size != 0 && n > SIZE_MAX / elem_size)
        return NULL;
    total = n * elem_size;
    return sc_alloc(total);
}

void *sc_rt_realloc(void *p, size_t new_n, size_t elem_size)
{
    size_t new_total;
    size_t old_total = 0;
    void *q;
    if (elem_size != 0 && new_n > SIZE_MAX / elem_size)
        return NULL;
    new_total = new_n * elem_size;
    if (p == NULL) {
        if (new_total == 0)
            return NULL;
        return sc_alloc(new_total);
    }
    if (new_total == 0) {
        sc_free(p);
        return NULL;
    }
    /* Old byte count lives in the allocation header written by sc_alloc. */
    {
        ScHdr *hd = (ScHdr *)p - 1;
        old_total = hd->h.size;
    }
    q = sc_alloc(new_total);
    if (old_total < new_total)
        memcpy(q, p, old_total);
    else
        memcpy(q, p, new_total);
    sc_free(p);
    return q;
}

void sc_rt_free(void *p)
{
    sc_free(p);
}

/* Layout must match the compiler-generated `sc_slice_u8` typedef:
   `struct { uint8_t *ptr; size_t len; }`.  The runtime has no generated
   type definitions, so we redefine the identical layout here. */
typedef struct { uint8_t *ptr; size_t len; } sc_slice_u8;

sc_slice_u8 sc_slice_from_raw_u8(const uint8_t *p, size_t len)
{
    sc_slice_u8 r;
    r.ptr = (uint8_t *)p;
    r.len = len;
    return r;
}
