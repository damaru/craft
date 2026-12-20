#include "lower/mono.h"

#include <string.h>

#include "check/check.h"
#include "lower/mono_int.h"
#include "sema/iface_inline.h"
#include "sema/gen_hir.h"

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

/* Attach and typecheck an imported/canonical generic body before the
   definition is used for instance naming or SIR body building.  An imported
   method's receiver type (self_ty) is populated only by this check; naming
   an instance before it would omit the receiver component from the C symbol
   while later body emission includes it. */
void mono_prepare_def(Mono *m, const HirDef *def) {
    HirBlock *body;
    GenCtx *g;

    if (!m || !def || (def->kind != DK_FN && def->kind != DK_METHOD))
        return;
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
    if (!body || !m->chk || !m->chk->s)
        return;
    /* An imported unit's generic body is checked in its own unit, not in the
       Sema lowering this unit; its HIR arrives fresh and untyped.  Type it on
       first instantiation so naming and sir_build_body see the checked tree. */
    if (def->state != DS_BODY_DONE && def->state != DS_BODY_RESOLVING &&
        def->state != DS_VALUE_DONE && def->state != DS_ERROR) {
        g = m->gen ? m->gen : (m->chk ? m->chk->gen : NULL);
        if (g)
            (void)gen_check_body(g, genh_decl(def));
    }
}

/* Q205: substitute the current instance's const arguments into a const term
   (a nested generic call's const argument, or a const-parameter operand in
   the body). */
const ConstTerm *mono_cterm(Mono *m, const ConstTerm *c) {
    TyCtx *tc;
    const Inst *in;
    const ConstTerm *const *ca;
    uint32_t nc = 0;

    if (!m || !c)
        return c;
    in = m->cur ? m->cur->in : NULL;
    if (!in)
        return c;
    tc = m->tc;
    if (!tc && m->gen)
        tc = m->gen->tc;
    if (!tc)
        return c;
    ca = inst_cargs(in, &nc);
    if (!ca || !nc)
        return cterm_prune(tc, c);
    return cterm_subst_idx(tc, c, ca, nc);
}

SirBody *mono_body(Mono *m, const Inst *in) {
    MonoEnt *e;
    const HirDef *def;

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
    if (def) {
        const HirDef *cdef = genh_canon_def(def);

        if (cdef)
            def = cdef;
    }
    if (!def || (def->kind != DK_FN && def->kind != DK_METHOD)) {
        e->body_state = 3;
        return NULL;
    }
    mono_prepare_def(m, def);
    if (!m->chk || !m->chk->s) {
        e->body_state = 3;
        return NULL;
    }
    e->body = sir_build_body(m->chk, def);
    e->body_state = e->body ? 2 : 3;
    return e->body;
}
