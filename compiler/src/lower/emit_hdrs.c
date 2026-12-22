#include "lower/emit_int.h"

#include <stdio.h>
#include <string.h>

#include "base/intern.h"
#include "base/srcmap.h"
#include "check/check.h"
#include "sema/sema.h"
#include "sir/intrin.h"

/* c30: the headers an emitted unit carries, in source order: the
   `cinclude`d headers first (same form and order), then the C99 standard
   headers of the library names the unit uses, then the generated set
   (`<stdint.h>`, `<stddef.h>`, `craft_base.h`, plus `<stdlib.h>`,
   `<setjmp.h>` and `craft_trap.h` only when the unit needs them), and the
   layout assertions for the target configuration claims. */

typedef struct HdrScan {
    Emit *e;
    bool trap, setjmp, stdlib, thread, dyn;
} HdrScan;

Sema *emitx_sema(Emit *e) {
    if (!e)
        return NULL;
    if (e->sema)
        return e->sema;
    if (e->sema_tc && e->sema_tc->sema)
        return e->sema_tc->sema;
    if (e->o && e->o->chk && e->o->chk->sema)
        return e->o->chk->sema;
    return NULL;
}

static bool def_is_c99_foreign(const HirDef *d) {
    if (!d)
        return false;
    if (d->kind == DK_FOREIGN_FN || d->kind == DK_FOREIGN_TYPE)
        return true;
    return (d->flags & (DF_FOREIGN | DF_CINCLUDE)) != 0 && d->as.fn.body == NULL;
}

static const char *sym_name(Emit *e, Sym s) {
    const char *t = NULL;

    if (!s)
        return NULL;
    if (e && e->tctx)
        t = tyctx_sym_str(e->tctx, s);
    else if (e && e->sema_tc && e->sema_tc->tctx)
        t = tyctx_sym_str(e->sema_tc->tctx, s);
    if (!t || !*t)
        t = intern_str_any(s);
    return t && *t ? t : NULL;
}

/* The header name carried by a c99.craft table entry as its trailing
   `// header: ...` comment, or NULL. */
static bool table_header(Emit *e, Sema *s, const HirDef *d, char *out, size_t cap) {
    const char *txt;
    size_t len = 0, i, eol;
    uint32_t off;

    out[0] = 0;
    if (!e || !s || !d || !s->map)
        return false;
    txt = srcmap_text(s->map, d->pos.file, &len);
    if (!txt || d->pos.off > len)
        return false;
    off = d->pos.off;
    i = off;
    while (i > 0 && txt[i - 1] != '\n')
        i--;
    eol = i;
    while (eol < len && txt[eol] != '\n')
        eol++;
    while (i + 10 <= eol) {
        if (memcmp(txt + i, "// header:", 10) == 0) {
            size_t j = i + 10, k = 0;

            while (j < eol && (txt[j] == ' ' || txt[j] == '\t'))
                j++;
            if (j < eol && (txt[j] == '<' || txt[j] == '"')) {
                char close = txt[j] == '<' ? '>' : '"';

                j++;
                while (j < eol && txt[j] != close && k + 1 < cap)
                    out[k++] = txt[j++];
            } else {
                while (j < eol && txt[j] != ' ' && txt[j] != '\t' &&
                       k + 1 < cap)
                    out[k++] = txt[j++];
            }
            out[k] = 0;
            return out[0] != 0;
        }
        i++;
    }
    return false;
}

static bool c99_header_for(Emit *e, const char *name, char *out, size_t cap) {
    Sema *s = emitx_sema(e);
    Module *m = NULL;
    uint32_t i;

    out[0] = 0;
    if (!s || !name || !*name)
        return false;
    for (i = 0; i < s->nmods; i++)
        if (s->mods[i] && s->mods[i]->provided && s->mods[i]->rel &&
            strcmp(s->mods[i]->rel, "c99.craft") == 0) {
            m = s->mods[i];
            break;
        }
    if (!m || !m->unit)
        return false;
    for (i = 0; i < m->unit->items.n; i++) {
        const HirDef *d = m->unit->items.v[i];
        const char *dn;

        if (!d || !def_is_c99_foreign(d))
            continue;
        dn = sym_name(e, d->name);
        if (!dn || strcmp(dn, name) != 0)
            continue;
        return table_header(e, s, d, out, cap);
    }
    return false;
}

bool emit_is_c99_name(Emit *e, const char *name) {
    char hdr[128];

    return c99_header_for(e, name, hdr, sizeof hdr);
}

static void include_c99_header(Emit *e, const char *name) {
    char hdr[128];

    if (!e || !e->cw || !name)
        return;
    if (c99_header_for(e, name, hdr, sizeof hdr))
        cw_include(e->cw, hdr, true);
}

static void scan_operand(HdrScan *hs, const SirOperand *o);

static void scan_place(HdrScan *hs, const SirPlace *p) {
    (void)hs;
    (void)p;
}

static void scan_callee(HdrScan *hs, const SirCallee *cal) {
    const HirDef *d;
    const char *name;

    if (!hs || !cal)
        return;
    if (cal->kind == CL_INTRINSIC) {
        switch (cal->intrinsic) {
        case IN_SETJMP:
            hs->setjmp = true;
            break;
        case IN_FREE:
        case IN_BOX:
        case IN_BOX_ZEROED:
            hs->stdlib = true;
            break;
        case IN_TRAP:
        case IN_UNREACHABLE:
        case IN_LONGJMP:
            hs->trap = true;
            break;
        case IN_SCOPE_ENTER:
        case IN_SCOPE_BARRIER:
        case IN_SCOPE_TAKE_ERR:
        case IN_TASK_START:
        case IN_TASK_JOIN:
        case IN_TASK_CANCEL:
        case IN_CHECKPOINT:
        case IN_SLEEP:
        case IN_SELECT:
            hs->thread = true;
            break;
        case IN_DYN_LIST:
        case IN_DYN_MAP:
        case IN_DYN_ADD: case IN_DYN_SUB: case IN_DYN_MUL:
        case IN_DYN_DIV: case IN_DYN_REM:
        case IN_DYN_EQ: case IN_DYN_NE: case IN_DYN_LT:
        case IN_DYN_LE: case IN_DYN_GT: case IN_DYN_GE:
        case IN_DYN_LAND: case IN_DYN_LOR:
        case IN_DYN_NEG: case IN_DYN_NOT: case IN_DYN_TRUTHY:
        case IN_DYN_INDEX_GET: case IN_DYN_INDEX_SET:
        case IN_DYN_CALL: case IN_DYN_METHOD: case IN_DYN_PROP:
        case IN_DYN_BOX: case IN_DYN_UNBOX:
            hs->dyn = true;
            break;
        default:
            break;
        }
        return;
    }
    if (cal->kind == CL_INDIRECT)
        return;
    d = cal->def;
    if (!d)
        return;
    if ((d->flags & DF_CINCLUDE) != 0)
        return;                         /* the cinclude header supplies it */
    name = sym_name(hs->e, d->name);
    if (name)
        include_c99_header(hs->e, name);
}

static void scan_body(HdrScan *hs, const SirBody *b) {
    uint32_t blk, i, ni;

    if (!hs || !b)
        return;
    for (blk = 0; blk < lv_body_nblocks(b); blk++) {
        const SirTerm *t;

        uint32_t ns = lv_block_nstmt(b, blk), si;

        for (si = 0; si < ns; si++) {
            const SirStmt *s = lv_block_stmt(b, blk, si);
            const SirRvalue *rv;
            uint32_t k, nops;

            if (!s)
                continue;
            if (s->kind == ST_DROP || s->kind == ST_FREE) {
                hs->stdlib = true;
                if (s->kind == ST_DROP)
                    hs->trap = true;
            }
            if (s->kind == ST_ASSIGN) {
                rv = lv_stmt_rvalue(s);
                nops = lv_rvalue_nops(rv);
                for (k = 0; k < nops; k++)
                    scan_operand(hs, lv_rvalue_op(rv, k));
                scan_place(hs, lv_stmt_assign_dst(s));
            }
        }
        t = lv_block_term(b, blk);
        if (!t)
            continue;
        if (t->kind == TM_TRAP) {
            hs->trap = true;
            scan_operand(hs, lv_term_trap_msg(t));
        } else if (t->kind == TM_CALL) {
            scan_callee(hs, lv_term_call_callee(t));
            for (i = 0; i < lv_term_call_nargs(t); i++)
                scan_operand(hs, lv_term_call_arg(t, i));
            scan_place(hs, lv_term_call_dest(t));
        } else if (t->kind == TM_SWITCH) {
            scan_operand(hs, lv_term_switch_discr(t));
        }
    }
    ni = lv_body_nclosures(b);
    for (i = 0; i < ni; i++)
        scan_body(hs, lv_body_closure(b, i));
}

static void scan_operand(HdrScan *hs, const SirOperand *o) {
    if (!hs || !o)
        return;
    if (o->kind != SO_CONST)
        scan_place(hs, &o->place);
}

void emit_config_layout_checks(Emit *e) {
    Cw *w = e ? e->cw : NULL;
    const TargetCfg *cfg = e ? e->cfg : NULL;

    if (!w || !cfg)
        return;
    if (!cw_once_shared(w, "emit:config-layout-checks"))
        return;
    cw_include(w, "stddef.h", true);
    cw_include(w, "stdint.h", true);
    cw_include(w, "craft_base.h", false);
    if (cfg->ptr_bits)
        cw_layout_chk(w, LC_WIDTH, "sizeof(void *) * 8", cfg->ptr_bits,
                      "pointer width");
    if (cfg->usize_bits)
        cw_layout_chk(w, LC_WIDTH, "sizeof(size_t) * 8", cfg->usize_bits,
                      "size_t width");
    if (cfg->max_align)
        cw_layout_chk(w, LC_ALIGN, "SC_ALIGNOF(sc_max_align_t)",
                      cfg->max_align, "max_align");
}

bool emit_headers(Emit *e) {
    Cw *w = e ? e->cw : NULL;
    const SirUnit *u = e ? e->u : NULL;
    HdrScan hs;
    uint32_t i, n;

    if (!w)
        return false;
    memset(&hs, 0, sizeof hs);
    hs.e = e;
    /* source 1: cinclude headers, in the same form and order */
    for (i = 0; i < lv_unit_ncincs(u); i++) {
        const CincRec *r = lv_unit_cinc(u, i);
        const char *name = lv_cinc_name(r);

        if (name && *name)
            cw_include(w, name, !lv_cinc_quoted(r));
    }
    /* source 2 and the needs scan: used C99 names, traps, setjmp, stdlib */
    n = lv_unit_nbodies(u);
    for (i = 0; i < n; i++)
        scan_body(&hs, lv_unit_body(u, i));
    /* a unit that imports std/setjmp uses setjmp.h even before a call is
       scanned (the intrinsic call sets the flag too) */
    for (i = 0; i < lv_unit_nimports(u); i++) {
        const ImportRec *ir = lv_unit_import(u, i);
        const Module *m = lv_import_mod(ir);

        if (m && m->rel && strcmp(m->rel, "setjmp.craft") == 0)
            hs.setjmp = true;
    }
    /* generated set */
    cw_include(w, "stdint.h", true);
    cw_include(w, "stddef.h", true);
    cw_include(w, "craft_base.h", false);
    if (hs.stdlib)
        cw_include(w, "stdlib.h", true);
    if (hs.setjmp)
        cw_include(w, "setjmp.h", true);
    if (hs.trap)
        cw_include(w, "craft_trap.h", false);
    if (hs.thread)
        cw_include(w, "craft_thread.h", false);
    if (hs.dyn)
        cw_include(w, "craft_dyn.h", false);
    emit_config_layout_checks(e);
    return true;
}
