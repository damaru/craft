#include "lower/mono.h"

#include <string.h>

#include "check/check.h"
#include "lower/mono_int.h"
#include "sema/iface_inline.h"
#include "sema/hir.h"

/* M6c1 type substitution, const argument keys and imported generic bodies. */

const Type *mono_subst_ty(const Mono *m, const Type *t) {
    TyCtx *tc;
    const Inst *in;
    TySubst sub;

    if (!m || !t)
        return t;
    in = m->cur ? m->cur->in : NULL;
    if (!in)
        return t;
    tc = m->tc;
    if (!tc && m->gen)
        tc = m->gen->tc;
    if (!tc)
        return t;
    memset(&sub, 0, sizeof sub);
    sub.types = in->targs;
    sub.ntypes = in->ntargs;
    sub.consts = in->cargs;
    sub.nconsts = in->ncargs;
    return ty_subst(tc, t, &sub);
}

const Type *mono_ty(const Mono *m, const Type *t) {
    return mono_subst_ty(m, t);
}

SirBody *mono_body(Mono *m, const Inst *in) {
    MonoEnt *e;
    const HirDef *def;
    HirBlock *body;

    if (!m || !in)
        return NULL;
    e = mono_find_ent(m, in);
    if (!e)
        return NULL;
    if (e->body_state == 2)
        return e->body;
    if (e->body_state >= 1)
        return NULL;
    e->body_state = 1;
    def = e->def ? e->def : (const HirDef *)in->def;
    if (!def || (def->kind != DK_FN && def->kind != DK_METHOD)) {
        e->body_state = 3;
        return NULL;
    }
    /* A generic imported from an interface carries its body only after the
       @inline reader attaches it to the stub. */
    body = def->as.fn.body;
    if (!body && m->chk && m->chk->sema && def->unit && def->unit->mod) {
        body = iface_inline_body(m->chk->sema, def->unit->mod, def->name);
        if (body) {
            HirDef *mut = (HirDef *)def;

            mut->as.fn.body = body;
        }
    }
    if (!m->chk || !m->chk->s) {
        e->body_state = 3;
        return NULL;
    }
    e->body = sir_build_body(m->chk, def);
    e->body_state = e->body ? 2 : 3;
    return e->body;
}
