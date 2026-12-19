#include "lower/emit_int.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "base/intern.h"
#include "base/strbuf.h"
#include "lower/cconst.h"
#include "sema/hir.h"

/* c35: item attributes and target features (Requirement 44, Q204).  The
   text returned by emit_fn_attrs is the C declaration-specifier fragment
   (for example "inline __attribute__((noinline))") placed before the return
   type by emit_fn.c.  `inline` is C99 and is lowered for every family; the
   GCC/Clang `__attribute__` forms are rejected with E410 elsewhere, except
   `cold` and `hot`, which are hints dropped with a build-report note. */

static const char *fam_name(const CcInfo *cc) {
    switch (cc ? cc->fam : CC_UNKNOWN) {
    case CC_GCC: return "gcc";
    case CC_CLANG: return "clang";
    case CC_MSVC: return "msvc";
    default: return "unknown";
    }
}

static bool gnu_family(const CcInfo *cc) {
    return cc && (cc->fam == CC_GCC || cc->fam == CC_CLANG);
}

static const char *sym_text(Emit *e, Sym s) {
    const char *t;

    if (!s)
        return "";
    if (e && e->tctx)
        t = tyctx_sym_str(e->tctx, s);
    else if (e && e->sema_tc && e->sema_tc->tctx)
        t = tyctx_sym_str(e->sema_tc->tctx, s);
    else
        t = intern_str_any(s);
    return t ? t : "";
}

static const char *fn_label(Emit *e, const HirDef *fn) {
    return fn ? sym_text(e, fn->name) : "?";
}

void emitx_note(Emit *e, const char *kind, const char *symbol,
                const char *name, const char *value) {
    EmitNote *n;

    if (!e)
        return;
    if (e->nnotes == e->capnotes) {
        size_t cap = e->capnotes ? e->capnotes * 2 : 8;
        EmitNote *v = e->a ? arena_alloc(e->a, cap * sizeof *v)
                           : NULL;

        if (!v)
            return;
        if (e->nnotes)
            memcpy(v, e->notes, e->nnotes * sizeof *v);
        e->notes = v;
        e->capnotes = cap;
    }
    n = &e->notes[e->nnotes++];
    n->kind = kind ? kind : "";
    n->symbol = symbol ? symbol : "";
    n->name = name ? name : "";
    n->value = value ? value : "";
}

void emitx_error(Emit *e, unsigned code, Pos at, const char *fmt, ...) {
    va_list ap;

    if (!e)
        return;
    e->errors++;
    e->failed = true;
    if (!e->d)
        return;
    va_start(ap, fmt);
    {
        char buf[512];

        vsnprintf(buf, sizeof buf, fmt, ap);
        diag_add(e->d, SEV_ERROR, code, at, "%s", buf);
    }
    va_end(ap);
}

static void attr_unsupported(Emit *e, const HirDef *fn, const char *name) {
    emitx_error(e, E_410, fn ? fn->pos : (Pos){0, 0},
                "attribute '%s' on '%s' is not available for C compiler family '%s'",
                name, fn_label(e, fn), fam_name(e ? e->cc : NULL));
}

static void attr_extension_note(Emit *e, const HirDef *fn, const char *name,
                                const char *value) {
    emitx_note(e, "attribute", fn_label(e, fn), name, value ? value : "");
}

const char *emit_fn_attrs(Emit *e, const HirDef *fn) {
    uint32_t flags;
    bool gnu;
    Sb sb;
    char *out;
    const char *body;

    if (!fn)
        return "";
    flags = fn->attrs.flags;
    gnu = gnu_family(e ? e->cc : NULL);
    sb_init(&sb);

    if (flags & PA_INLINE) {
        sb_puts(&sb, "inline");
        attr_extension_note(e, fn, "inline", "");
    }
    if (flags & PA_NOINLINE) {
        if (gnu) {
            if (sb.n)
                sb_putc(&sb, ' ');
            sb_puts(&sb, "__attribute__((noinline))");
            attr_extension_note(e, fn, "noinline", "");
        } else {
            attr_unsupported(e, fn, "noinline");
        }
    }
    if (flags & PA_COLD) {
        if (gnu) {
            if (sb.n)
                sb_putc(&sb, ' ');
            sb_puts(&sb, "__attribute__((cold))");
            attr_extension_note(e, fn, "cold", "");
        } else {
            emitx_note(e, "hint-dropped", fn_label(e, fn), "cold", "");
        }
    }
    if (flags & PA_HOT) {
        if (gnu) {
            if (sb.n)
                sb_putc(&sb, ' ');
            sb_puts(&sb, "__attribute__((hot))");
            attr_extension_note(e, fn, "hot", "");
        } else {
            emitx_note(e, "hint-dropped", fn_label(e, fn), "hot", "");
        }
    }
    if (flags & PA_NAKED) {
        if (gnu) {
            if (sb.n)
                sb_putc(&sb, ' ');
            sb_puts(&sb, "__attribute__((naked))");
            attr_extension_note(e, fn, "naked", "");
        } else {
            attr_unsupported(e, fn, "naked");
        }
    }
    if (flags & PA_INTERRUPT) {
        if (gnu) {
            if (sb.n)
                sb_putc(&sb, ' ');
            sb_puts(&sb, "__attribute__((interrupt))");
            attr_extension_note(e, fn, "interrupt", "");
        } else {
            attr_unsupported(e, fn, "interrupt");
        }
    }
    if (fn->attrs.section) {
        body = sym_text(e, fn->attrs.section);
        if (gnu && e && e->cw) {
            const char *lit = cstr_bytes(e->cw, (const uint8_t *)body,
                                         strlen(body));

            if (sb.n)
                sb_putc(&sb, ' ');
            sb_printf(&sb, "__attribute__((section(%s)))", lit ? lit : "\"\"");
            attr_extension_note(e, fn, "section", body);
        } else {
            attr_unsupported(e, fn, "section");
        }
    }
    if (flags & PA_WEAK) {
        if (gnu) {
            if (sb.n)
                sb_putc(&sb, ' ');
            sb_puts(&sb, "__attribute__((weak))");
            attr_extension_note(e, fn, "weak", "");
        } else {
            attr_unsupported(e, fn, "weak");
        }
    }
    if (flags & PA_USED) {
        if (gnu) {
            if (sb.n)
                sb_putc(&sb, ' ');
            sb_puts(&sb, "__attribute__((used))");
            attr_extension_note(e, fn, "used", "");
        } else {
            attr_unsupported(e, fn, "used");
        }
    }
    if (fn->attrs.nfeatures) {
        size_t k;
        Sb list;

        sb_init(&list);
        for (k = 0; k < fn->attrs.nfeatures; k++) {
            const char *f = sym_text(e, fn->attrs.features[k]);

            if (k)
                sb_putc(&list, ',');
            sb_puts(&list, f);
        }
        if (gnu && e && e->cw) {
            const char *txt = sb_str(&list);
            const char *lit = cstr_bytes(e->cw, (const uint8_t *)txt,
                                         strlen(txt));

            if (sb.n)
                sb_putc(&sb, ' ');
            sb_printf(&sb, "__attribute__((target(%s)))", lit ? lit : "\"\"");
            attr_extension_note(e, fn, "target_features", txt);
        } else {
            attr_unsupported(e, fn, "target_features");
        }
        sb_free(&list);
    }

    if (sb.n == 0) {
        sb_free(&sb);
        return "";
    }
    out = e && e->a ? arena_strndup(e->a, sb_str(&sb), sb.n)
                    : NULL;
    sb_free(&sb);
    return out ? out : "";
}
