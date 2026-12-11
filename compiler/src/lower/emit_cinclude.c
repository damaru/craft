#include "lower/emit_cinclude.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "lower/ctype.h"
#include "lower/view.h"
#include "sema/cinclude.h"
#include "sema/hir.h"
#include "sema/sema.h"

/* Plan requirement 5d: the nine headers the C99 table subset covers.  A
   `cinclude` outside it has no translated declarations, so it is a hard
   E600-slice failure rather than a silent include. */
static const char *const whitelist[] = {
    "stdio.h", "stdlib.h", "string.h", "math.h", "stdint.h",
    "stdbool.h", "stddef.h", "limits.h", "ctype.h", NULL
};

static void set_err(EmitCx *cx, const char *fmt, ...) {
    va_list ap;

    if (!cx)
        return;
    va_start(ap, fmt);
    vsnprintf(cx->err, sizeof cx->err, fmt, ap);
    va_end(ap);
}

static bool whitelisted(const char *name) {
    for (uint32_t i = 0; whitelist[i]; i++)
        if (strcmp(whitelist[i], name) == 0)
            return true;
    return false;
}

static void def_header(const Sema *s, const HirUnit *u, const HirDef *d,
                       char *out, size_t cap) {
    const char *txt;
    size_t len = 0;
    uint32_t b, e, i;

    out[0] = 0;
    if (!s || !u || !d || d->pos.file != u->file)
        return;
    txt = srcmap_text(s->map, d->pos.file, &len);
    if (!txt || d->pos.off > len)
        return;
    b = d->pos.off;
    while (b > 0 && txt[b - 1] != '\n')
        b--;
    e = d->pos.off;
    while (e < len && txt[e] != '\n')
        e++;
    for (i = b; i + 10 <= e; i++) {
        uint32_t k = 0;

        if (memcmp(txt + i, "// header:", 10) != 0)
            continue;
        i += 10;
        while (i < e && (txt[i] == ' ' || txt[i] == '\t'))
            i++;
        if (i < e && (txt[i] == '<' || txt[i] == '"')) {
            char close = txt[i] == '<' ? '>' : '"';

            i++;
            while (i < e && txt[i] != close && k + 1 < cap)
                out[k++] = txt[i++];
        } else {
            while (i < e && txt[i] != ' ' && txt[i] != '\t' && k + 1 < cap)
                out[k++] = txt[i++];
        }
        out[k] = 0;
        return;
    }
}

/* The C99 table's declarations are what a whitelisted header exposes.  One
   whose C type cannot be spelled is not emitted into SafeC; the omission is
   recorded in the generated C rather than failing the build (requirement 5d,
   "skipped with a note recorded in the emitted C"). */
static void note_omissions(EmitCx *cx, const char *header) {
    Module *c99 = NULL;
    Cw *w = cx->w;

    if (!cx->sema)
        return;
    for (uint32_t i = 0; i < cx->sema->nmods; i++)
        if (cx->sema->mods[i]->rel &&
            strcmp(cx->sema->mods[i]->rel, "c99.sc") == 0 &&
            cx->sema->mods[i]->provided) {
            c99 = cx->sema->mods[i];
            break;
        }
    if (!c99 || !c99->unit || !c99->unit->scope)
        return;
    for (uint32_t i = 0; i < c99->unit->scope->n; i++) {
        const HirDef *d = c99->unit->scope->v[i];
        const Type *ft;
        const HirDef *const *ps;
        uint32_t np = 0, k;
        char hdr[128], key[256];
        bool bad = false;

        if (!d || !d->name)
            continue;
        def_header(cx->sema, c99->unit, d, hdr, sizeof hdr);
        if (hdr[0] == 0 || strcmp(hdr, header) != 0)
            continue;
        ft = lv_def_type(d);
        if (!ft)
            continue;                    /* not elaborated: no verdict yet */
        if (lv_ty_kind(ft) == TY_FN) {
            bool untyped = false;

            ps = lv_fn_params(d, &np);
            for (k = 0; k < np; k++) {
                if (!lv_def_type(ps[k])) {
                    untyped = true;
                    break;
                }
                bad = bad || ctype_of(w, lv_def_type(ps[k])) == NULL;
            }
            if (untyped || !lv_fn_result(d))
                continue;
            bad = bad || ctype_of(w, lv_fn_result(d)) == NULL;
        } else {
            bad = ctype_of(w, ft) == NULL;
        }
        if (!bad)
            continue;
        snprintf(key, sizeof key, "cinc-omit:%s:%s", header,
                 lv_def_text(cx->tctx, d));
        if (!cw_once(w, key))
            continue;
        cw_printf(w, CW_FOREIGN,
                  "/* E600-slice: %s: declaration '%s' skipped (type could not be spelled) */\n",
                  header, lv_def_text(cx->tctx, d));
    }
}

bool emit_cinclude(EmitCx *cx, const HirUnit *u) {
    const CincRec *recs;

    if (!cx || !cx->w || !u)
        return false;
    recs = u->cincs;
    for (uint32_t i = 0; i < u->ncincs; i++) {
        const CincRec *r = &recs[i];

        if (!r->name) {
            set_err(cx, "E600-slice: cinclude has no header name");
            return false;
        }
        if (!whitelisted(r->name)) {
            set_err(cx, "E600-slice: cinclude of '%s' is not supported yet", r->name);
            return false;
        }
        cw_include(cx->w, r->name, !r->quoted);
    }
    for (uint32_t i = 0; i < u->ncincs; i++)
        if (recs[i].name && whitelisted(recs[i].name))
            note_omissions(cx, recs[i].name);
    return true;
}
