#include "safec_trap.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
   reads deterministic bytes. */

typedef union ScHdr {
    max_align_t pad;
    struct {
        uint64_t magic;
        uint64_t gen;
        size_t size;
        union ScHdr *next;
    } h;
} ScHdr;

#define SC_MAGIC_LIVE UINT64_C(0x5343465245454C49)
#define SC_MAGIC_DEAD UINT64_C(0x5343465245454144)
#define SC_POISON 0xDDu
#define SC_QCAP 64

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
    fprintf(stderr, "safec trap: %s at %s:%u:%u\n", msg,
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

static void q_push(ScHdr *hd)
{
    ScQRec *r;

    if (sc_qn == SC_QCAP) {
        r = &sc_q[sc_qhead];
        free(r->hd);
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

void *sc_alloc(size_t n)
{
    ScHdr *hd;

    if (n > SIZE_MAX - sizeof *hd)
        report("safec_rt.c", 0, 0, "allocation size overflow");
    hd = malloc(sizeof *hd + n);
    if (!hd)
        report("safec_rt.c", 0, 0, kind_msg(SC_TRAP_ALLOC));
    hd->h.magic = SC_MAGIC_LIVE;
    hd->h.gen = ++sc_gen;
    hd->h.size = n;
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
        report("safec_rt.c", 0, 0,
               "free of a pointer that is not live (stale or double free)");
    for (pp = &sc_live; *pp != NULL; pp = &(*pp)->h.next) {
        if (*pp == hd)
            break;
    }
    if (*pp == NULL)
        report("safec_rt.c", 0, 0,
               "free of a pointer that is not live (double free or foreign pointer)");
    *pp = hd->h.next;
    if (hd->h.size != 0)
        memset(p, SC_POISON, hd->h.size);
    hd->h.magic = SC_MAGIC_DEAD;
    hd->h.next = NULL;
    q_push(hd);
}
