/* Obligation engine (M5; prototype-plan.md section 3).
 *
 * An obligation is (program point, predicate, span, origin). The engine holds a table that maps
 * each predicate kind to a discharge procedure and a report procedure. It knows no borrow rule
 * and no law: those live in borrow_oblig.c, range_oblig.c and laws.c, which register their
 * predicate kinds with oblig_set_ops. The engine collects every failure; oblig_print is the only
 * printer of failures. */
#ifndef SAFEC_OBLIG_H
#define SAFEC_OBLIG_H

#include <stdio.h>

#include "ast.h"

typedef enum PredKind {
    P_OWNER_LIVE,   /* OWNER_LIVE(owner, point): owner not freed on any path to point */
    P_BORROW_LIVE,  /* BORROW_LIVE(borrow, point): borrow created on a path to point */
    P_NO_CONFLICT,  /* NO_CONFLICT(owner, point): no live borrow conflicts with the access */
    P_SHARED_WRITE, /* SHARED_WRITE(borrow, point): a write through borrow is allowed */
    P_IN_RANGE,     /* IN_RANGE(key, bound, point): 0 <= key < bound */
    P_USER,         /* USER(law, args): a declared law holds over its domain */
    P_KINDS
} PredKind;

typedef enum Origin {
    OR_BORROW,
    OR_LAW,
    OR_RANGE
} Origin;

typedef struct Span {
    const char *file;
    int line;
} Span;

/* A predicate: a tagged union. Only the predicate kind's own module reads the payload. */
typedef struct Pred {
    PredKind kind;
    union {
        struct { int owner; } own;              /* OWNER_LIVE, NO_CONFLICT */
        struct { int borrow; } brw;             /* BORROW_LIVE, SHARED_WRITE */
        struct { long long key, bound; } rng;   /* IN_RANGE */
        struct { const char *name; } usr;       /* USER */
    } u;
} Pred;

typedef struct Oblig {
    int point;          /* program point id, from oblig_point */
    Pred pred;
    Span span;
    Origin origin;
    const void *fact;   /* per-kind data, opaque to the engine */
    int wit;            /* per-kind witness index, set by discharge */
    char text[320];     /* per-kind text: counterexample on failure, summary when it holds */
    int holds;          /* set by oblig_run */
} Oblig;

#define FAIL_DETAILS 12

typedef struct Detail {
    char label[24];
    char text[384];
} Detail;

/* One failed obligation as its report procedure describes it. Printed by oblig_print. */
typedef struct Failure {
    char code[8];
    char title[320];
    char obligation[200];
    Span span;
    Origin origin;
    int nd;
    Detail d[FAIL_DETAILS];
} Failure;

typedef struct PredOps {
    const char *name;
    void *cx;
    int (*discharge)(void *cx, Oblig *o);
    void (*report)(void *cx, const Oblig *o, Failure *f);
} PredOps;

typedef struct Engine {
    Oblig *ob;
    int nob, capob;
    int npoint;
    PredOps ops[P_KINDS];
    Failure *fail;
    int nfail, capfail;
} Engine;

void oblig_init(Engine *e);
void oblig_free(Engine *e);
void oblig_set_ops(Engine *e, PredKind k, const PredOps *ops);
int oblig_point(Engine *e);
int oblig_add(Engine *e, const Oblig *o);
/* Discharges every obligation, collects the failures, returns their number. */
int oblig_run(Engine *e);
/* Prints the failures and the TESTED notes of holding obligations; returns the failure count. */
int oblig_print(const Engine *e, FILE *out, FILE *err);

void fail_add(Failure *f, const char *label, const char *text);
const char *origin_name(Origin o);

#endif
