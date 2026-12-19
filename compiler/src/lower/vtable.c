#include "lower/vtable.h"

#include <stdio.h>
#include <string.h>

#include "lower/emit_int.h"

const char *emit_vtable_for(Emit *e, const Type *t, const struct HirDef *req) {
    const char *tn;
    const char *rn;
    const char *vname;
    char key[256];

    if (!e || !e->cw || !t)
        return "0";
    tn = em_type_name(e, em_ty(e, t));
    rn = (req && req->name) ? intern_str_any(req->name) : "req";
    vname = em_fmt(e, "sc_vt_%s_%s", rn ? rn : "req", tn ? tn : "T");
    /* Sanitize non-identifier chars in vname. */
    {
        char *buf = (char *)arena_alloc(e->a ? e->a : cw_arena(e->cw), strlen(vname) + 1u);
        size_t i;
        for (i = 0; vname[i]; i++) {
            char c = vname[i];
            buf[i] = ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_') ? c : '_';
        }
        buf[i] = '\0';
        vname = buf;
    }
    snprintf(key, sizeof key, "vtable:%s", vname);
    if (cw_once(e->cw, key))
        cw_printf(e->cw, CW_DATA, "static const void *const %s[] = { 0 };\n", vname);
    return vname;
}

bool emit_dyn_coerce(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const char *d;
    const char *src;
    const Type *dt;
    const char *dty;
    const char *vt;

    if (!e || !e->cw || !dst || !rv || rv->n == 0)
        return false;
    d = emitx_place(e, dst);
    src = emitx_operand(e, &rv->ops[0]);
    dt = em_ty(e, (const Type *)rv->ty);
    dty = dt ? em_type_name(e, dt) : "void *";
    vt = emit_vtable_for(e, (const Type *)rv->ops[0].ty, NULL);
    if (!d || !src)
        return false;
    em_printf(e, "%s = (%s){ (void *)(%s), (const void *)(%s) };", d, dty, src, vt);
    return true;
}
