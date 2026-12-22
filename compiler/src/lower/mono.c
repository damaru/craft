#include "lower/mono.h"

#include <string.h>

#include "check/check.h"
#include "lower/mono_int.h"

/* lower monomorphiser worklist (D3). */

static bool cterm_same(const ConstTerm *a, const ConstTerm *b) {
    if (a == b)
        return true;
    if (!a || !b || a->k != b->k)
        return false;
    switch (a->k) {
    case CONST_VAL: return a->val == b->val;
    case CONST_PARAM: return a->decl == b->decl && a->idx == b->idx;
    case CONST_NEUTRAL: return a->nf_hash == b->nf_hash;
    case CONST_VAR: return a->val == b->val;
    }
    return false;
}

static bool key_eq(const MonoEnt *e, const struct HirDef *def, const Type *const *targs,
                   size_t n, const ConstTerm *const *cargs, size_t nc) {
    size_t i;

    if (e->def != def || e->ntargs != n || e->ncargs != nc)
        return false;
    for (i = 0; i < n; i++)
        if (e->targs[i] != targs[i])
            return false;
    for (i = 0; i < nc; i++)
        if (!cterm_same(e->cargs[i], cargs[i]))
            return false;
    return true;
}

Mono *mono_new(Arena *a, const LowerOpts *o) {
    Mono *m;

    if (!a)
        return NULL;
    m = arena_alloc(a, sizeof *m);
    memset(m, 0, sizeof *m);
    m->a = a;
    if (o)
        m->o = *o;
    if (o && o->chk && o->chk->tc)
        m->tc = o->chk->tc;
    else if (o && o->gen)
        m->tc = o->gen->tc;
    if (o) {
        m->gen = o->gen;
        m->chk = o->chk;
    }
    return m;
}

void mono_set_tyctx(Mono *m, TyCtx *tc) {
    if (m)
        m->tc = tc;
}

static MonoEnt *add_ent(Mono *m) {
    if (m->n == m->cap) {
        size_t cap = m->cap ? m->cap * 2 : 16;
        MonoEnt *nv = arena_alloc(m->a, cap * sizeof *nv);

        if (m->n)
            memcpy(nv, m->v, m->n * sizeof *nv);
        m->v = nv;
        m->cap = cap;
    }
    memset(&m->v[m->n], 0, sizeof m->v[m->n]);
    return &m->v[m->n++];
}

const Inst *mono_request(Mono *m, const struct HirDef *def_in, const Type *const *targs,
                         size_t n, const ConstTerm *const *cargs, size_t nc) {
    const struct HirDef *def;
    MonoEnt *e;
    Inst *inst;
    size_t i;

    if (!m || !def_in)
        return NULL;
    def = genh_canon_def(def_in);
    if (!def)
        def = def_in;
    /* Ensure imported generic method receiver types and signature facts are
       available before the instance gets named/mangled. */
    mono_prepare_def(m, def);

    /* The generics instantiation table is authoritative when a GenCtx is present;
       its erased type arguments are the key lower emits. */
    if (m->gen && m->gen->tc && m->gen->ar) {
        inst = inst_intern(m->gen, (Decl)def, targs, (uint32_t)n,
                           cargs, (uint32_t)nc, (Pos){ 0, 0 }, def->unit);
        for (i = 0; i < m->n; i++)
            if (m->v[i].in == inst)
                return inst;
        e = add_ent(m);
        e->in = inst;
        e->def = def;
        e->targs = inst_targs(inst, NULL);
        e->ntargs = inst->ntargs;
        e->cargs = inst_cargs(inst, NULL);
        e->ncargs = inst->ncargs;
        return inst;
    }

    for (i = 0; i < m->n; i++)
        if (key_eq(&m->v[i], def, targs, n, cargs, nc))
            return m->v[i].in;

    e = add_ent(m);
    e->def = def;
    e->ntargs = n;
    e->ncargs = nc;
    if (n) {
        const Type **ta = arena_alloc(m->a, n * sizeof *ta);

        memcpy(ta, targs, n * sizeof *ta);
        e->targs = (const Type *const *)ta;
    }
    if (nc) {
        const ConstTerm **ca = arena_alloc(m->a, nc * sizeof *ca);

        memcpy(ca, cargs, nc * sizeof *ca);
        e->cargs = (const ConstTerm *const *)ca;
    }
    inst = arena_alloc(m->a, sizeof *inst);
    memset(inst, 0, sizeof *inst);
    inst->id = (uint32_t)m->n;
    inst->def = (Decl)def;
    inst->targs = e->targs;
    inst->ntargs = (uint32_t)n;
    inst->cargs = e->cargs;
    inst->ncargs = (uint32_t)nc;
    inst->unit = def->unit;
    e->in = inst;
    return inst;
}

MonoEnt *mono_find_ent(Mono *m, const Inst *in) {
    size_t i;

    if (!m || !in)
        return NULL;
    for (i = 0; i < m->n; i++)
        if (m->v[i].in == in)
            return &m->v[i];
    return NULL;
}

const Inst *mono_next(Mono *m) {
    if (!m || m->head >= m->n) {
        if (m)
            m->cur = NULL;
        return NULL;
    }
    m->cur = &m->v[m->head++];
    return m->cur->in;
}

const Inst *mono_current(const Mono *m) {
    return m && m->cur ? m->cur->in : NULL;
}

void mono_set_current(Mono *m, const Inst *in) {
    if (!m)
        return;
    m->cur = in ? mono_find_ent(m, in) : NULL;
}
