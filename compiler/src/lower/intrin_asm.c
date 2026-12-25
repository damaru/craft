#include "lower/emit_int.h"
#include "lower/intrin.h"

#include <stdio.h>
#include <string.h>

#include "base/strbuf.h"
#include "sema/hir.h"

static const char *asm_sym_str(Emit *e, Sym sym) {
    TyCtx *tc = e && e->cw ? cw_tyctx(e->cw) : NULL;
    const char *s = (tc && sym) ? tyctx_sym_str(tc, sym) : NULL;

    return s ? s : "";
}

static const char *asm_class_constraint(Emit *e, const char *cls) {
    const char *tname = (e && e->cfg && e->cfg->name) ? e->cfg->name : "";
    bool is_arm64 = strstr(tname, "aarch64") != NULL || strstr(tname, "arm64") != NULL;
    bool is_x86 = strstr(tname, "x86") != NULL || strstr(tname, "amd64") != NULL;

    if (strcmp(cls, "freg") == 0 || strcmp(cls, "vreg") == 0) {
        if (is_arm64)
            return "w";
        if (is_x86)
            return "x";
        return "f";
    }
    return "r";
}

static void sb_append_c_escaped(Sb *sb, const char *s, size_t n) {
    for (size_t i = 0; i < n; i++) {
        unsigned char ch = (unsigned char)s[i];
        if (ch == '\\' || ch == '"') {
            sb_putc(sb, '\\');
            sb_putc(sb, (char)ch);
        } else if (ch == '\n') {
            sb_puts(sb, "\\n");
        } else if (ch == '\r') {
            sb_puts(sb, "\\r");
        } else if (ch == '\t') {
            sb_puts(sb, "\\t");
        } else {
            sb_putc(sb, (char)ch);
        }
    }
}

/* Translate Craft `{0}` / `{{` / `}}` template syntax into GCC/Clang extended
   asm template syntax using `gcc_idx[craft_idx]`. */
static void format_asm_template(Sb *out, const char *tpl, size_t len,
                                const uint32_t *gcc_idx, uint32_t nops,
                                bool extended) {
    size_t i = 0;

    sb_putc(out, '"');
    while (i < len) {
        char ch = tpl[i];
        if (ch == '{') {
            if (i + 1 < len && tpl[i + 1] == '{') {
                sb_putc(out, '{');
                i += 2;
                continue;
            }
            size_t j = i + 1;
            uint32_t idx = 0;
            bool any = false;
            while (j < len && tpl[j] >= '0' && tpl[j] <= '9') {
                any = true;
                idx = idx * 10u + (uint32_t)(tpl[j] - '0');
                j++;
            }
            if (any && j < len && tpl[j] == '}' && idx < nops) {
                sb_printf(out, "%%%u", (unsigned)gcc_idx[idx]);
                i = j + 1;
                continue;
            }
        } else if (ch == '}' && i + 1 < len && tpl[i + 1] == '}') {
            sb_putc(out, '}');
            i += 2;
            continue;
        } else if (ch == '%' && extended) {
            /* Preserve existing %0..%9 or %% when user wrote GCC syntax,
               otherwise escape literal % as %%. */
            if (i + 1 < len && (tpl[i + 1] == '%' || (tpl[i + 1] >= '0' && tpl[i + 1] <= '9'))) {
                sb_putc(out, '%');
                sb_putc(out, tpl[i + 1]);
                i += 2;
                continue;
            }
            sb_puts(out, "%%");
            i++;
            continue;
        }
        sb_append_c_escaped(out, &tpl[i], 1);
        i++;
    }
    sb_putc(out, '"');
}

static bool has_clobber(Emit *e, const HirAsm *a, const char *want) {
    for (uint32_t i = 0; i < a->nclobbers; i++)
        if (strcmp(asm_sym_str(e, a->clobbers[i]), want) == 0)
            return true;
    return false;
}

/* Inline assembly intrinsic emitter (IN_ASM). */
void intrin_asm_emit(Emit *e, const SirCall *c, const char *dst) {
    const HirAsm *a;
    const SirLocal *outs;
    const char *tpl;
    size_t tlen;
    bool is_pure, extended;
    uint32_t nops, nout = 0, nin = 0;
    uint32_t gcc_idx[64];
    Sb sb;

    (void)dst;
    if (!e || !e->cw || !c)
        return;
    a = c->u.call.callee.asm_desc;
    outs = c->u.call.callee.asm_outs;
    if (!a) {
        if (c->u.call.nargs > 0) {
            const char *raw = emitx_operand(e, &c->u.call.args[0]);
            if (raw && raw[0]) {
                em_printf(e, "__asm__ volatile(%s);", raw);
                return;
            }
        }
        em_printf(e, "__asm__ volatile(\"\");");
        return;
    }

    tpl = a->tpl ? asm_sym_str(e, a->tpl) : "";
    tlen = strlen(tpl);
    nops = a->nops < 64 ? a->nops : 64;
    is_pure = (a->opts & ASM_OPT_PURE) != 0;

    /* Map Craft operand indices to GCC extended-asm indices (outputs first, then inputs). */
    for (uint32_t i = 0; i < nops; i++) {
        uint8_t k = a->ops[i].kind;
        if (k == HASM_OUT || k == HASM_LATEOUT || k == HASM_INOUT)
            gcc_idx[i] = nout++;
    }
    for (uint32_t i = 0; i < nops; i++) {
        uint8_t k = a->ops[i].kind;
        if (k == HASM_IN || k == HASM_CONST)
            gcc_idx[i] = nout + nin++;
    }

    bool add_mem = !(a->opts & (ASM_OPT_NOMEM | ASM_OPT_READONLY)) && !has_clobber(e, a, "memory");
    bool add_cc = !(a->opts & ASM_OPT_PRESERVES_FLAGS) && !has_clobber(e, a, "cc");
    extended = nops > 0 || a->nclobbers > 0 || add_mem || add_cc;

    sb_init(&sb);
    sb_puts(&sb, "{\n");

    /* Declare local register variables for physical-register operands. */
    for (uint32_t i = 0; i < nops; i++) {
        const HirAsmOp *op = &a->ops[i];
        const char *ct, *rn;

        if (!op->is_phys || op->kind == HASM_CONST)
            continue;
        ct = (op->expr && op->expr->ty) ? ctype_of(e->cw, ty_prune(op->expr->ty)) : "uintptr_t";
        if (!ct)
            ct = "uintptr_t";
        rn = asm_sym_str(e, op->reg);
        sb_printf(&sb, "    __extension__ register %s _sc_asm_r%u __asm__(\"%s\")",
                  ct, (unsigned)i, rn);
        if (op->kind == HASM_IN || op->kind == HASM_INOUT) {
            const char *val = (i < c->u.call.nargs) ? emitx_operand(e, &c->u.call.args[i]) : "0";
            sb_printf(&sb, " = (%s)", val ? val : "0");
        }
        sb_puts(&sb, ";\n");
    }

    sb_puts(&sb, "    __asm__ ");
    if (!is_pure)
        sb_puts(&sb, "volatile ");
    sb_putc(&sb, '(');
    format_asm_template(&sb, tpl, tlen, gcc_idx, nops, extended);

    if (extended) {
        /* Outputs */
        sb_puts(&sb, " : ");
        uint32_t emitted = 0;
        for (uint32_t i = 0; i < nops; i++) {
            const HirAsmOp *op = &a->ops[i];
            const char *cls, *pfx, *var;

            if (op->kind != HASM_OUT && op->kind != HASM_LATEOUT && op->kind != HASM_INOUT)
                continue;
            if (emitted++)
                sb_puts(&sb, ", ");
            cls = op->is_phys ? "r" : asm_class_constraint(e, asm_sym_str(e, op->reg));
            if (op->kind == HASM_INOUT)
                pfx = "+";
            else if (op->kind == HASM_LATEOUT || op->is_phys)
                pfx = "=";
            else
                pfx = "=&";
            if (op->is_phys) {
                sb_printf(&sb, "\"%s%s\"(_sc_asm_r%u)", pfx, cls, (unsigned)i);
            } else {
                var = (outs && outs[i] != SIR_NONE) ? emit_local_cname(e, outs[i]) : "_sc_asm_unused";
                sb_printf(&sb, "\"%s%s\"(%s)", pfx, cls, var);
            }
        }

        /* Inputs */
        sb_puts(&sb, " : ");
        emitted = 0;
        for (uint32_t i = 0; i < nops; i++) {
            const HirAsmOp *op = &a->ops[i];
            const char *val;

            if (op->kind != HASM_IN && op->kind != HASM_CONST)
                continue;
            if (emitted++)
                sb_puts(&sb, ", ");
            if (op->kind == HASM_CONST) {
                val = (i < c->u.call.nargs) ? emitx_operand(e, &c->u.call.args[i]) : "0";
                sb_printf(&sb, "\"i\"(%s)", val ? val : "0");
            } else if (op->is_phys) {
                sb_printf(&sb, "\"r\"(_sc_asm_r%u)", (unsigned)i);
            } else {
                const char *cls = asm_class_constraint(e, asm_sym_str(e, op->reg));
                val = (i < c->u.call.nargs) ? emitx_operand(e, &c->u.call.args[i]) : "0";
                sb_printf(&sb, "\"%s\"(%s)", cls, val ? val : "0");
            }
        }

        /* Clobbers */
        sb_puts(&sb, " : ");
        emitted = 0;
        for (uint32_t i = 0; i < a->nclobbers; i++) {
            if (emitted++)
                sb_puts(&sb, ", ");
            sb_printf(&sb, "\"%s\"", asm_sym_str(e, a->clobbers[i]));
        }
        if (add_cc) {
            if (emitted++)
                sb_puts(&sb, ", ");
            sb_puts(&sb, "\"cc\"");
        }
        if (add_mem) {
            if (emitted++)
                sb_puts(&sb, ", ");
            sb_puts(&sb, "\"memory\"");
        }
    }
    sb_puts(&sb, ");\n");

    /* Copy back physical-register outputs into SIR output temps. */
    for (uint32_t i = 0; i < nops; i++) {
        const HirAsmOp *op = &a->ops[i];

        if (!op->is_phys)
            continue;
        if (op->kind != HASM_OUT && op->kind != HASM_LATEOUT && op->kind != HASM_INOUT)
            continue;
        if (outs && outs[i] != SIR_NONE) {
            const char *var = emit_local_cname(e, outs[i]);
            sb_printf(&sb, "    %s = _sc_asm_r%u;\n", var, (unsigned)i);
        }
    }
    if (a->opts & ASM_OPT_NORETURN)
        sb_puts(&sb, "    __builtin_unreachable();\n");
    sb_puts(&sb, "  }");

    em_printf(e, "%s", sb_str(&sb));
    sb_free(&sb);
}
