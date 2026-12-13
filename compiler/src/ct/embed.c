#include "embed.h"

#include <stdlib.h>
#include <string.h>

#include "ct_int.h"
#include "sema/fsutil.h"
#include "sema/sema.h"

static bool utf8_valid(const char *p, size_t n) {
    size_t i = 0;

    while (i < n) {
        unsigned char c = (unsigned char)p[i];
        uint32_t cp, min;
        int extra, j;

        if (c < 0x80) {
            i++;
            continue;
        }
        if ((c & 0xE0) == 0xC0) {
            extra = 1; cp = c & 0x1F; min = 0x80;
        } else if ((c & 0xF0) == 0xE0) {
            extra = 2; cp = c & 0x0F; min = 0x800;
        } else if ((c & 0xF8) == 0xF0) {
            extra = 3; cp = c & 0x07; min = 0x10000;
        } else {
            return false;
        }
        if (i + (size_t)extra >= n)
            return false;
        for (j = 1; j <= extra; j++) {
            unsigned char cc = (unsigned char)p[i + (size_t)j];

            if ((cc & 0xC0) != 0x80)
                return false;
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (cp < min || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
            return false;
        i += (size_t)extra + 1;
    }
    return true;
}

static void unit_roots(Sema *s, const HirUnit *u, SbRoots *out, char **base_out) {
    const char *src = u && u->mod ? u->mod->real : NULL;

    if (!src && u)
        src = srcmap_path(s->map, u->file);
    *base_out = src ? fs_dirname(src) : NULL;
    out->base = *base_out;
    out->inc = s->opts.incdirs;
    out->ninc = s->opts.nincdirs;
    out->allow = s->opts.embed_allow;
    out->nallow = s->opts.nembed_allow;
}

int ct_embed(Sema *s, HirUnit *u, const char *path, bool as_str, Pos at, CtVal **out) {
    SbRoots roots;
    SbFile f = { 0 };
    char *base = NULL;
    uint64_t max = s->opts.embed_max ? s->opts.embed_max : (16u << 20);
    const char *who = as_str ? "embed_str" : "embed";
    EmbedRec *rec;
    char *bytes;
    CtVal *v;

    unit_roots(s, u, &roots, &base);
    if (sb_read(s, &roots, path, max, at, who, &f)) {
        free(base);
        return 1;
    }
    /* The limit applies to the bytes that are materialised (spec/lib/meta.md
       §5.4: "A file larger than the embed limit is E613", per file), so it is
       checked here on the length that was actually read as well: sb_read stops
       one byte past `max`, but `f.len` is the length that reaches the output
       and this is the last place that can still refuse it (review 3.3d). */
    if (f.len > max) {
        diag_add(s->diags, SEV_ERROR, 613, at,
                 "%s: '%s' is %llu bytes, above the embed limit of %llu",
                 who, path, (unsigned long long)f.len, (unsigned long long)max);
        free(f.data);
        free(base);
        return 1;
    }
    if (as_str && !utf8_valid(f.data, (size_t)f.len)) {
        diag_add(s->diags, SEV_ERROR, 610, at, "%s: '%s' is not valid UTF-8", who, path);
        free(f.data);
        free(base);
        return 1;
    }

    bytes = arena_alloc(s->arena, (size_t)f.len + 1);
    memcpy(bytes, f.data, (size_t)f.len);
    bytes[f.len] = 0;
    free(f.data);

    if (u) {
        EmbedRec *v2 = arena_alloc(s->arena, (u->nembeds + 1) * sizeof *v2);

        if (u->nembeds)
            memcpy(v2, u->embeds, u->nembeds * sizeof *v2);
        rec = &v2[u->nembeds];
        memset(rec, 0, sizeof *rec);
        rec->root_kind = f.root_kind;
        rec->rel = f.rel;
        rec->len = f.len;
        fs_sha256_hex(bytes, (size_t)f.len, rec->sha);
        u->embeds = v2;
        u->nembeds++;
    }

    v = arena_alloc(s->arena, sizeof *v);
    memset(v, 0, sizeof *v);
    v->k = as_str ? CV_STR : CV_BYTES;
    v->as.s.p = bytes;
    v->as.s.n = (size_t)f.len;
    *out = v;
    free(base);
    return 0;
}

static int bi_embed(CtCtx *cx, const CtCall *call, CtVal *out, bool as_str) {
    const CtVal *a = call->nargs ? call->args[0] : NULL;
    char *path;
    CtVal *v;

    if (!a || a->k != CV_STR) {
        ct_trap(cx, 601, call->pos, "%s() needs a string path", as_str ? "embed_str" : "embed");
        return 1;
    }
    path = xmalloc(a->as.s.n + 1);
    memcpy(path, a->as.s.p, a->as.s.n);
    path[a->as.s.n] = 0;
    if (ct_embed(cx->sema, cx->unit, path, as_str, call->pos, &v)) {
        free(path);
        return 1;
    }
    free(path);
    *out = *v;
    return 0;
}

static int bi_embed_bytes(CtCtx *cx, const CtCall *call, CtVal *out) {
    return bi_embed(cx, call, out, false);
}

static int bi_embed_str(CtCtx *cx, const CtCall *call, CtVal *out) {
    return bi_embed(cx, call, out, true);
}

void ct_register_embed(void) {
    (void)ct_register_intrinsic("std/meta", "embed", bi_embed_bytes);
    (void)ct_register_intrinsic("std/meta", "embed_str", bi_embed_str);
}
