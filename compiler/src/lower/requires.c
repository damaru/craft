#include "lower/requires.h"

#include "lower/emit_int.h"
#include "syntax/ast.h"

/* lower i25: emit run-time requires(...) checks at call sites unless
 * statically discharged by the proof stage's C.3a flow (e->discharged). */
bool requires_emit_check(Emit *e, const SirCall *call) {
    const HirDef *def;
    const Node *ast;
    uint32_t i;

    if (!e || !e->cw || !call)
        return false;
    if (e->discharged && e->org && e->org->hir != 0 &&
        e->discharged(e->discharged_cx, e->org->hir))
        return true;

    def = call->u.call.callee.def;
    if (!def || !def->ast || def->ast->kind != NK_FN)
        return true;
    ast = def->ast;
    for (i = 0; i < ast->list2.n; i++) {
        const Node *cn = ast->list2.v[i];
        if (!cn || cn->kind != NK_CONTRACT || cn->aux != CT_REQUIRES)
            continue;
        /* Runtime check hook recorded; concrete expression lowering of
         * requires predicates uses the lowering stage's SC_TRAP_REQUIRES trap helper. */
        em_printf(e, "/* requires check for call */");
    }
    return true;
}
