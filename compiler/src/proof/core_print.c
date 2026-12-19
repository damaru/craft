#include "core.h"

#include <stdio.h>

static const char *sym_txt(const Core *c, Sym s) {
    const char *t;

    if (!s)
        return "_";
    t = intern_str(core_interner((Core *)c), s, NULL);
    return t ? t : "_";
}

static const char *op_txt(COp op) {
    switch (op) {
    case OP_ADD:  return "add";
    case OP_SUB:  return "sub";
    case OP_MUL:  return "mul";
    case OP_DIV:  return "div";
    case OP_REM:  return "rem";
    case OP_NEG:  return "neg";
    case OP_SHL:  return "shl";
    case OP_SHR:  return "shr";
    case OP_BAND: return "band";
    case OP_BOR:  return "bor";
    case OP_BXOR: return "bxor";
    case OP_BNOT: return "bnot";
    case OP_NOT:  return "not";
    case OP_LAND: return "land";
    case OP_LOR:  return "lor";
    case OP_EQ:   return "eq";
    case OP_NE:   return "ne";
    case OP_LT:   return "lt";
    case OP_LE:   return "le";
    case OP_GT:   return "gt";
    case OP_GE:   return "ge";
    default:      return "op";
    }
}

static void print_escaped_str(const uint8_t *bytes, size_t len, FILE *out) {
    size_t i;

    fputc('"', out);
    for (i = 0; i < len; i++) {
        uint8_t ch = bytes[i];
        if (ch == '"')       fputs("\\\"", out);
        else if (ch == '\\') fputs("\\\\", out);
        else if (ch == '\n') fputs("\\n", out);
        else if (ch == '\r') fputs("\\r", out);
        else if (ch == '\t') fputs("\\t", out);
        else if (ch >= 0x20 && ch < 0x7f) fputc((int)ch, out);
        else fprintf(out, "\\x%02x", (unsigned)ch);
    }
    fputc('"', out);
}

void core_print_ty(const Core *c, CId ty, FILE *out) {
    const CNode *nd = core_get(c, ty);
    uint32_t i;

    if (!nd || nd->k != CK_TYPE) {
        fputs("unit", out);
        return;
    }
    switch ((CTyKind)nd->ty) {
    case CTY_BOOL: fputs("bool", out); break;
    case CTY_CHAR: fputs("char", out); break;
    case CTY_UNIT: fputs("unit", out); break;
    case CTY_STR:  fputs("str", out); break;
    case CTY_PROP: fputs("prop", out); break;
    case CTY_INT: {
        unsigned bits = (unsigned)(nd->lit & 0xffu);
        bool sgn = (nd->lit & UINT64_C(0x100)) != 0;
        fprintf(out, "%c%u", sgn ? 'i' : 'u', bits);
        break;
    }
    case CTY_ARRAY:
        fputs("(array ", out);
        core_print_ty(c, nd->n ? nd->kid[0] : 0, out);
        fprintf(out, " %llu)", (unsigned long long)nd->lit);
        break;
    case CTY_SLICE:
        fputs("(slice ", out);
        core_print_ty(c, nd->n ? nd->kid[0] : 0, out);
        fputc(')', out);
        break;
    case CTY_TUPLE:
        fputs("(tuple", out);
        for (i = 0; i < nd->n; i++) {
            fputc(' ', out);
            core_print_ty(c, nd->kid[i], out);
        }
        fputc(')', out);
        break;
    case CTY_STRUCT:
        fprintf(out, "(struct %s", sym_txt(c, nd->name));
        for (i = 0; i < nd->n; i++) {
            fputc(' ', out);
            core_print_ty(c, nd->kid[i], out);
        }
        fputc(')', out);
        break;
    case CTY_ENUM:
        fprintf(out, "(enum %s", sym_txt(c, nd->name));
        for (i = 0; i < nd->n; i++) {
            fputc(' ', out);
            core_print_ty(c, nd->kid[i], out);
        }
        fputc(')', out);
        break;
    case CTY_PARAM:
        fprintf(out, "(param %s %llu)", sym_txt(c, nd->name), (unsigned long long)nd->lit);
        break;
    case CTY_FN:
        fputs("(fn (", out);
        for (i = 0; i + 1 < nd->n; i++) {
            if (i) fputc(' ', out);
            core_print_ty(c, nd->kid[i], out);
        }
        fputs(") ", out);
        core_print_ty(c, nd->n ? nd->kid[nd->n - 1] : 0, out);
        fputc(')', out);
        break;
    default:
        fputs("unit", out);
        break;
    }
}

void core_print_node(const Core *c, CId id, FILE *out) {
    const CNode *nd = core_get(c, id);
    uint32_t i;

    if (!nd) {
        fputs("none", out);
        return;
    }
    switch (nd->k) {
    case CK_TYPE:
        core_print_ty(c, id, out);
        break;
    case CK_LIT_INT:
        fputs("(lit ", out);
        core_print_ty(c, nd->ty, out);
        fprintf(out, " %llu)", (unsigned long long)nd->lit);
        break;
    case CK_LIT_BOOL:
        fprintf(out, "(lit-bool %s)", nd->lit ? "true" : "false");
        break;
    case CK_LIT_CHAR:
        fprintf(out, "(lit-char %llu)", (unsigned long long)nd->lit);
        break;
    case CK_LIT_STR: {
        size_t len = 0;
        const uint8_t *bytes = core_str_bytes(c, id, &len);
        fputs("(lit-str ", out);
        print_escaped_str(bytes ? bytes : (const uint8_t *)"", len, out);
        fputc(')', out);
        break;
    }
    case CK_VAR:
        fprintf(out, "(var %s)", sym_txt(c, nd->name));
        break;
    case CK_BVAR:
        fprintf(out, "(bvar %llu)", (unsigned long long)nd->lit);
        break;
    case CK_PRIM:
        fprintf(out, "(prim %s ", op_txt(nd->op));
        core_print_ty(c, nd->ty, out);
        for (i = 0; i < nd->n; i++) {
            fputc(' ', out);
            core_print_node(c, nd->kid[i], out);
        }
        fputc(')', out);
        break;
    case CK_CAST:
        fputs("(cast ", out);
        core_print_ty(c, nd->ty, out);
        fputc(' ', out);
        core_print_node(c, nd->n ? nd->kid[0] : 0, out);
        fputc(')', out);
        break;
    case CK_CALL: {
        uint32_t nt = (uint32_t)nd->lit;
        fprintf(out, "(call %s (", sym_txt(c, nd->name));
        for (i = 0; i < nt && i < nd->n; i++) {
            if (i) fputc(' ', out);
            core_print_ty(c, nd->kid[i], out);
        }
        fputc(')', out);
        for (i = nt; i < nd->n; i++) {
            fputc(' ', out);
            core_print_node(c, nd->kid[i], out);
        }
        fputc(')', out);
        break;
    }
    case CK_IF:
        fputs("(if ", out);
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 2 ? nd->kid[2] : 0, out);
        fputc(')', out);
        break;
    case CK_MATCH:
        fputs("(match ", out);
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        for (i = 1; i < nd->n; i++) {
            fputc(' ', out);
            core_print_node(c, nd->kid[i], out);
        }
        fputc(')', out);
        break;
    case CK_ARM:
        fputs("(arm ", out);
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(')', out);
        break;
    case CK_LET:
        fprintf(out, "(let %s ", sym_txt(c, nd->name));
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(')', out);
        break;
    case CK_TUPLE:
        fputs("(tuple", out);
        for (i = 0; i < nd->n; i++) { fputc(' ', out); core_print_node(c, nd->kid[i], out); }
        fputc(')', out);
        break;
    case CK_STRUCT:
        fprintf(out, "(struct %s", sym_txt(c, nd->name));
        for (i = 0; i < nd->n; i++) { fputc(' ', out); core_print_node(c, nd->kid[i], out); }
        fputc(')', out);
        break;
    case CK_ARRAY:
        fputs("(array", out);
        for (i = 0; i < nd->n; i++) { fputc(' ', out); core_print_node(c, nd->kid[i], out); }
        fputc(')', out);
        break;
    case CK_VARIANT:
        fprintf(out, "(variant %s %llu", sym_txt(c, nd->name), (unsigned long long)nd->lit);
        for (i = 0; i < nd->n; i++) { fputc(' ', out); core_print_node(c, nd->kid[i], out); }
        fputc(')', out);
        break;
    case CK_FIELD:
        fprintf(out, "(field %s %llu ", sym_txt(c, nd->name), (unsigned long long)nd->lit);
        core_print_node(c, nd->n ? nd->kid[0] : 0, out);
        fputc(')', out);
        break;
    case CK_INDEX:
        fputs("(index ", out);
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(')', out);
        break;
    case CK_SLICE_RANGE:
        fputs("(slice ", out);
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 2 ? nd->kid[2] : 0, out);
        fputc(')', out);
        break;
    case CK_LEN:
        fputs("(len ", out);
        core_print_node(c, nd->n ? nd->kid[0] : 0, out);
        fputc(')', out);
        break;
    case CK_SIZEOF:
        fputs("(sizeof ", out);
        core_print_ty(c, nd->n ? nd->kid[0] : 0, out);
        fputc(')', out);
        break;
    case CK_ALIGNOF:
        fputs("(alignof ", out);
        core_print_ty(c, nd->n ? nd->kid[0] : 0, out);
        fputc(')', out);
        break;
    case CK_OLD:
        fputs("(old ", out);
        core_print_node(c, nd->n ? nd->kid[0] : 0, out);
        fputc(')', out);
        break;
    case CK_CAST_EQ:
        fputs("(cast-eq ", out);
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_ty(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 2 ? nd->kid[2] : 0, out);
        fputc(')', out);
        break;
    case CK_LAM:
        fprintf(out, "(lam %s ", sym_txt(c, nd->name));
        core_print_ty(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(')', out);
        break;
    case CK_APP:
        fputs("(app ", out);
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(')', out);
        break;
    case CK_PAT_WILD: fputc('_', out); break;
    case CK_PAT_VAR:  fprintf(out, "(pvar %s)", sym_txt(c, nd->name)); break;
    case CK_PAT_LIT:
        fputs("(plit ", out);
        core_print_node(c, nd->n ? nd->kid[0] : 0, out);
        fputc(')', out);
        break;
    case CK_PAT_VARIANT:
        fprintf(out, "(pvariant %s %llu", sym_txt(c, nd->name), (unsigned long long)nd->lit);
        for (i = 0; i < nd->n; i++) { fputc(' ', out); core_print_node(c, nd->kid[i], out); }
        fputc(')', out);
        break;
    case CK_PAT_TUPLE:
        fputs("(ptuple", out);
        for (i = 0; i < nd->n; i++) { fputc(' ', out); core_print_node(c, nd->kid[i], out); }
        fputc(')', out);
        break;
    case CK_EQ:
        fputs("(eq ", out);
        core_print_ty(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 2 ? nd->kid[2] : 0, out);
        fputc(')', out);
        break;
    case CK_HOLDS:
        fputs("(holds ", out);
        core_print_node(c, nd->n ? nd->kid[0] : 0, out);
        fputc(')', out);
        break;
    case CK_IMPL:
        fputs("(impl ", out);
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(')', out);
        break;
    case CK_FORALL:
        fprintf(out, "(pi %s ", sym_txt(c, nd->name));
        core_print_ty(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(')', out);
        break;
    case CK_EXISTS:
        fprintf(out, "(exists %s ", sym_txt(c, nd->name));
        core_print_ty(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(')', out);
        break;
    case CK_REFL:
        fputs("(refl ", out);
        core_print_node(c, nd->n ? nd->kid[0] : 0, out);
        fputc(')', out);
        break;
    case CK_REWRITE:
        fputs("(rewrite ", out);
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 2 ? nd->kid[2] : 0, out);
        fputc(')', out);
        break;
    case CK_ABSURD:
        fputs("(absurd ", out);
        core_print_node(c, nd->n ? nd->kid[0] : 0, out);
        fputc(')', out);
        break;
    case CK_PLAM:
        fprintf(out, "(plam %s ", sym_txt(c, nd->name));
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(')', out);
        break;
    case CK_PAPP:
        fputs("(papp ", out);
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(')', out);
        break;
    case CK_LEMMA:
        fprintf(out, "(lemma %s", sym_txt(c, nd->name));
        for (i = 0; i < nd->n; i++) { fputc(' ', out); core_print_node(c, nd->kid[i], out); }
        fputc(')', out);
        break;
    case CK_IH:
        fprintf(out, "(ih %s", sym_txt(c, nd->name));
        for (i = 0; i < nd->n; i++) { fputc(' ', out); core_print_node(c, nd->kid[i], out); }
        fputc(')', out);
        break;
    case CK_CONSTH:
        fprintf(out, "(consth %s ", sym_txt(c, nd->name));
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 2 ? nd->kid[2] : 0, out);
        fputc(')', out);
        break;
    case CK_TODO: fputs("(todo)", out); break;
    case CK_BLOCK:
        fputs("(block", out);
        for (i = 0; i < nd->n; i++) { fputc(' ', out); core_print_node(c, nd->kid[i], out); }
        fputc(')', out);
        break;
    case CK_VARDECL:
        fprintf(out, "(vardecl %s ", sym_txt(c, nd->name));
        core_print_ty(c, nd->ty, out);
        if (nd->n && nd->kid[0]) {
            fputc(' ', out);
            core_print_node(c, nd->kid[0], out);
        }
        fputc(')', out);
        break;
    case CK_ASSIGN:
        fputs("(assign ", out);
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(')', out);
        break;
    case CK_WHILE:
        fputs("(while ", out);
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 2 ? nd->kid[2] : 0, out);
        fputc(')', out);
        break;
    case CK_FORRANGE:
        fprintf(out, "(for-range %s ", sym_txt(c, nd->name));
        core_print_node(c, nd->n > 0 ? nd->kid[0] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 1 ? nd->kid[1] : 0, out);
        fputc(' ', out);
        core_print_node(c, nd->n > 2 ? nd->kid[2] : 0, out);
        fputc(')', out);
        break;
    case CK_BREAK:    fputs("(break)", out); break;
    case CK_CONTINUE: fputs("(continue)", out); break;
    case CK_RETURN:
        fputs("(return", out);
        if (nd->n && nd->kid[0]) {
            fputc(' ', out);
            core_print_node(c, nd->kid[0], out);
        }
        fputc(')', out);
        break;
    default:
        fputs("(none)", out);
        break;
    }
}

void core_print_fn(const Core *c, const CFn *fn, FILE *out) {
    uint32_t i;

    if (!fn)
        return;
    fprintf(out, "(fn %s (tparams", sym_txt(c, fn->name));
    for (i = 0; i < fn->ntp; i++) {
        fputc(' ', out);
        core_print_ty(c, fn->tparams[i], out);
    }
    fputs(") (params", out);
    for (i = 0; i < fn->np; i++) {
        const char *m = fn->pmode && fn->pmode[i] == PM_MUT ? "mut"
                      : fn->pmode && fn->pmode[i] == PM_REF ? "ref" : "val";
        fprintf(out, " (%s ", sym_txt(c, fn->pnames ? fn->pnames[i] : 0));
        core_print_ty(c, fn->ptys[i], out);
        fprintf(out, " %s)", m);
    }
    fputs(") (ret ", out);
    core_print_ty(c, fn->ret, out);
    fputs(") (body ", out);
    core_print_node(c, fn->body, out);
    fputs("))\n", out);
}
