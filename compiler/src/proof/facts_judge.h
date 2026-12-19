#ifndef SC_PROOF_FACTS_JUDGE_H
#define SC_PROOF_FACTS_JUDGE_H

#include "base.h"
#include "arena.h"
#include "core.h"

/* Fuel-free C.3a structural fact judgment (spec/rules.md §C.3a) extended with
 * the 5 general monotonicity / linear-inequality rules for decreases(m)
 * loop termination verification (decreases-termination-verification):
 *   1. Strict step subtraction:  a > 0 && d > 0 && d <= a => a - d < a
 *   2. Bounded step addition:    i < n && d > 0           => n - (i + d) < n - i
 *   3. Upper-bound shrink:       lo < mid && mid < hi     => mid - lo < hi - lo,
 *                                                            hi - (mid + 1) < hi - lo
 *   4. Division / right-shift:   x > 0 && k > 1           => x / k < x
 *                                x > 0 && s > 0           => (x >> s) < x
 *   5. Modulo shrink:            b > 0                    => (a % b) < b */

typedef struct CFact {
    CId term;
    bool val;
    uint32_t formed_point;
    uint32_t *roots;
    uint32_t nroots;
    uint8_t origin;
} CFact;

typedef enum DRule {
    DR_FACT = 0,
    DR_NOT,
    DR_AND,
    DR_OR,
    DR_EQBOOL,
    DR_CLOSED,
    /* 5 general monotonicity rules for decreases(m) */
    DR_MONO_SUB,
    DR_MONO_ADD,
    DR_MONO_INTERVAL,
    DR_MONO_DIV_SHR,
    DR_MONO_MOD
} DRule;

typedef struct Deriv {
    DRule r;
    CId term;
    bool val;
    struct Deriv *kid[2];
    const CFact *leaf;
} Deriv;

Deriv *facts_judge(Arena *ar, Core *c, const CFact *G, uint32_t n, CId e, bool want);

#endif
