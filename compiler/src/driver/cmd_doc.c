#include "cmd_sema.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "base/diag.h"
#include "base/intern.h"
#include "base/srcmap.h"
#include "base/strbuf.h"
#include "driver/cmds.h"
#include "driver/paths.h"
#include "driver/target.h"
#include "sema/hir.h"
#include "sema/prelude.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "tools/text.h"

typedef struct {
    const HirDef *d;
    char *name;
    char *kind;
    char *anchor;
    char *sig;
    char *doc;
} DItem;

typedef struct {
    char *sig;
    char *doc;
} DSat;

typedef struct {
    char *path;
    char *base;
    char *stem;
    char *page;
    char *moddoc;
    DItem *items;
    uint32_t nitems, capitems;
    DSat *sats;
    uint32_t nsats, capsats;
} DFile;

typedef struct {
    char *name;
    char *file;
    char *anchor;
} DLink;

typedef struct {
    DFile *files;
    uint32_t nfiles, capfiles;
    DLink *links;
    uint32_t nlinks, caplinks;
    Arena *ar;
    bool md;
} Docs;

static const char *kind_name(DefKind k) {
    switch (k) {
    case DK_FN: case DK_CTFN: return "function";
    case DK_METHOD: return "method";
    case DK_STRUCT: return "struct";
    case DK_ENUM: return "enum";
    case DK_UNION: return "union";
    case DK_ALIAS: return "type";
    case DK_CONST: return "const";
    case DK_VAR: return "var";
    case DK_REQ: return "protocol";
    case DK_LAW: return "law";
    default: return NULL;
    }
}

static char *astrndup(Docs *D, const char *s, size_t n) {
    return arena_strndup(D->ar, s, n);
}

static char *astr(Docs *D, const char *s) {
    return astrndup(D, s ? s : "", s ? strlen(s) : 0);
}

static char *str_trim_dup(Docs *D, const char *s, size_t n) {
    while (n > 0 && (s[0] == ' ' || s[0] == '\t' || s[0] == '\r'))
        s++, n--;
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r'))
        n--;
    return astrndup(D, s, n);
}

static char *join_lines(Docs *D, char **lines, size_t n) {
    Sb b;

    sb_init(&b);
    for (size_t i = 0; i < n; i++) {
        if (i)
            sb_putc(&b, '\n');
        sb_puts(&b, lines[i]);
    }
    {
        char *out = astr(D, sb_str(&b));

        sb_free(&b);
        return out;
    }
}

static char **collect_before(Docs *D, const char *src, size_t len, uint32_t off,
                             size_t *out_n) {
    char **rev = NULL;
    size_t n = 0, cap = 0;
    size_t line = off;

    *out_n = 0;
    if (off > len)
        return NULL;
    /* Start at the beginning of the item's first line. */
    while (line > 0 && src[line - 1] != '\n')
        line--;
    for (;;) {
        size_t ls = line, le, p;

        if (line == 0)
            break;
        le = line - 1;                 /* the newline before line */
        ls = le;
        while (ls > 0 && src[ls - 1] != '\n')
            ls--;
        p = ls;
        while (p < le && (src[p] == ' ' || src[p] == '\t'))
            p++;
        if (p + 2 < le && src[p] == '/' && src[p + 1] == '/' && src[p + 2] == '/' &&
            !(p + 3 < le && src[p + 3] == '/')) {
            size_t ts = p + 3, te = le;

            if (ts < te && src[ts] == ' ')
                ts++;
            if (te > ts && src[te - 1] == '\r')
                te--;
            if (n == cap) {
                cap = cap ? cap * 2 : 8;
                rev = xrealloc(rev, cap * sizeof *rev);
            }
            rev[n++] = astrndup(D, src + ts, te - ts);
            line = ls;
            continue;
        }
        break;
    }
    if (!n) {
        free(rev);
        return NULL;
    }
    {
        char **v = xmalloc(n * sizeof *v);

        for (size_t i = 0; i < n; i++)
            v[i] = rev[n - 1 - i];
        free(rev);
        *out_n = n;
        return v;
    }
}

static char *collect_module_doc(Docs *D, const char *src, size_t len) {
    Sb b;
    size_t i = 0;
    bool any = false;

    sb_init(&b);
    if (len >= 3 && memcmp(src, "\xEF\xBB\xBF", 3) == 0)
        i = 3;
    while (i < len) {
        size_t ls = i, le = i;

        while (le < len && src[le] != '\n')
            le++;
        while (ls < le && (src[ls] == ' ' || src[ls] == '\t'))
            ls++;
        if (ls + 2 < le && src[ls] == '/' && src[ls + 1] == '/' && src[ls + 2] == '!') {
            size_t ts = ls + 3, te = le;

            if (ts < te && src[ts] == ' ')
                ts++;
            if (te > ts && src[te - 1] == '\r')
                te--;
            if (any)
                sb_putc(&b, '\n');
            sb_putn(&b, src + ts, te - ts);
            any = true;
            i = le + (le < len);
            continue;
        }
        if (ls == le || (ls + 1 < le && src[ls] == '/' && src[ls + 1] == '/')) {
            i = le + (le < len);
            continue;
        }
        break;
    }
    {
        char *out = astr(D, sb_str(&b));

        sb_free(&b);
        return out;
    }
}

static char *extract_head(Docs *D, const char *src, size_t len, uint32_t lo,
                          uint32_t hi) {
    Sb b;
    int depth = 0;
    bool str = false, chr = false, block_comment = false, line_comment = false;
    size_t i;

    sb_init(&b);
    if (lo > len)
        lo = (uint32_t)len;
    if (hi > len)
        hi = (uint32_t)len;
    for (i = lo; i < hi; i++) {
        char c = src[i], n = i + 1 < hi ? src[i + 1] : '\0';

        if (line_comment) {
            if (c == '\n')
                line_comment = false;
            continue;
        }
        if (block_comment) {
            if (c == '*' && n == '/') {
                block_comment = false;
                i++;
            }
            continue;
        }
        if (str || chr) {
            sb_putc(&b, c);
            if (c == '\\' && i + 1 < hi) {
                sb_putc(&b, n);
                i++;
            } else if ((str && c == '"') || (chr && c == '\'')) {
                str = chr = false;
            }
            continue;
        }
        if (c == '/' && n == '/') {
            line_comment = true;
            i++;
            continue;
        }
        if (c == '/' && n == '*') {
            block_comment = true;
            i++;
            continue;
        }
        if (c == '"') {
            str = true;
            sb_putc(&b, c);
            continue;
        }
        if (c == '\'') {
            chr = true;
            sb_putc(&b, c);
            continue;
        }
        if (c == '(' || c == '[')
            depth++;
        else if ((c == ')' || c == ']') && depth > 0)
            depth--;
        if (depth == 0 && (c == '{' || c == ';'))
            break;
        sb_putc(&b, c);
    }
    {
        char *s = str_trim_dup(D, sb_str(&b), sb_len(&b));

        /* collapse runs of whitespace (including newlines) to one space */
        size_t m = strlen(s), o = 0;
        bool sp = false;
        char *out = astrndup(D, s, m);

        for (size_t k = 0; k < m; k++) {
            char c = s[k];

            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                sp = true;
                continue;
            }
            if (sp && o > 0)
                out[o++] = ' ';
            sp = false;
            out[o++] = c;
        }
        out[o] = '\0';
        sb_free(&b);
        return out;
    }
}

static void file_add_item(Docs *D, DFile *f, const HirDef *d, const char *src,
                          size_t srclen) {
    DItem it;
    memset(&it, 0, sizeof it);
    it.d = d;
    it.kind = astr(D, kind_name(d->kind));
    if (d->kind == DK_METHOD && d->as.fn.self_ty && d->as.fn.self_ty->name) {
        const char *rn = intern_str_any(d->as.fn.self_ty->name);
        const char *mn = d->name ? intern_str_any(d->name) : "?";
        Sb b;

        sb_init(&b);
        sb_printf(&b, "%s.%s", rn ? rn : "?", mn ? mn : "?");
        it.name = astr(D, sb_str(&b));
        sb_free(&b);
    } else {
        it.name = astr(D, d->name ? intern_str_any(d->name) : "?");
    }
    {
        Sb a;

        sb_init(&a);
        for (const char *p = it.name; *p; p++)
            sb_putc(&a, (isalnum((unsigned char)*p) || *p == '_' || *p == '-') ? *p : '-');
        for (int k = 0; k < (int)f->nitems; k++)
            if (strcmp(f->items[k].anchor, sb_str(&a)) == 0) {
                sb_putc(&a, '-');
                sb_printf(&a, "%u", (unsigned)(f->nitems + 1));
                break;
            }
        it.anchor = astr(D, sb_str(&a));
        sb_free(&a);
    }
    if (d->ast) {
        const char *p = src;
        size_t slen = srclen;

        if (d->ast->span.file != 0 && d->ast->span.file != (FileId)~(uint32_t)0) {
            /* Source text is for the root unit; expanded/imported nodes keep
               their own span but fall back to the root text when unavailable. */
            p = src;
        }
        it.sig = extract_head(D, p, slen, d->ast->span.lo, d->ast->span.hi);
        {
            size_t nl = 0;
            char **vs = collect_before(D, p, slen, d->ast->span.lo, &nl);

            if (vs && nl) {
                it.doc = join_lines(D, vs, nl);
                free(vs);
            } else {
                it.doc = astr(D, "");
            }
        }
    } else {
        it.sig = astr(D, it.name);
        it.doc = astr(D, "");
    }
    if (f->nitems == f->capitems) {
        f->capitems = f->capitems ? f->capitems * 2 : 16;
        f->items = xrealloc(f->items, f->capitems * sizeof *f->items);
    }
    f->items[f->nitems++] = it;
}

static void html_escape(Sb *b, const char *s) {
    for (; s && *s; s++) {
        switch (*s) {
        case '&': sb_puts(b, "&amp;"); break;
        case '<': sb_puts(b, "&lt;"); break;
        case '>': sb_puts(b, "&gt;"); break;
        case '"': sb_puts(b, "&quot;"); break;
        default: sb_putc(b, *s); break;
        }
    }
}

static void md_text(Sb *b, const char *s) {
    for (; s && *s; s++)
        sb_putc(b, *s);
}

static bool ident_char(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

static void linkify(Docs *D, Sb *b, const char *text, bool html) {
    size_t n = strlen(text);

    for (size_t i = 0; i < n;) {
        if (isalpha((unsigned char)text[i]) || text[i] == '_') {
            size_t j = i + 1;

            while (j < n && ident_char(text[j]))
                j++;
            {
                const char *nm = astrndup(D, text + i, j - i);
                DLink *hit = NULL;

                for (uint32_t k = 0; k < D->nlinks; k++)
                    if (strcmp(D->links[k].name, nm) == 0) {
                        hit = &D->links[k];
                        break;
                    }
                if (hit) {
                    if (html) {
                        Sb tmp;

                        sb_init(&tmp);
                        sb_puts(&tmp, "href=\"");
                        html_escape(&tmp, hit->file);
                        sb_puts(&tmp, "#");
                        html_escape(&tmp, hit->anchor);
                        sb_puts(&tmp, "\"");
                        sb_puts(b, "<a ");
                        sb_puts(b, sb_str(&tmp));
                        sb_puts(b, ">");
                        html_escape(b, nm);
                        sb_puts(b, "</a>");
                        sb_free(&tmp);
                    } else {
                        sb_puts(b, "[");
                        md_text(b, nm);
                        sb_puts(b, "](");
                        sb_puts(b, hit->file);
                        sb_puts(b, "#");
                        sb_puts(b, hit->anchor);
                        sb_puts(b, ")");
                    }
                } else {
                    if (html)
                        html_escape(b, nm);
                    else
                        sb_puts(b, nm);
                }
            }
            i = j;
        } else {
            char c = text[i++];
            char tmp[2] = { c, 0 };

            if (html)
                html_escape(b, tmp);
            else
                sb_putc(b, c);
        }
    }
}

static void doc_paragraph(Docs *D, Sb *b, const char *doc, bool html) {
    if (!doc || !doc[0])
        return;
    if (html) {
        sb_puts(b, "<div class=\"doc\">");
        for (const char *p = doc; *p;) {
            const char *e = strchr(p, '\n');

            if (!e)
                e = p + strlen(p);
            sb_puts(b, "<p>");
            linkify(D, b, astrndup(D, p, (size_t)(e - p)), html);
            sb_puts(b, "</p>");
            p = *e ? e + 1 : e;
        }
        sb_puts(b, "</div>");
    } else {
        sb_puts(b, "\n");
        for (const char *p = doc; *p;) {
            const char *e = strchr(p, '\n');

            if (!e)
                e = p + strlen(p);
            sb_puts(b, "> ");
            {
                char *line = astrndup(D, p, (size_t)(e - p));

                md_text(b, line);
            }
            sb_puts(b, "\n\n");
            p = *e ? e + 1 : e;
        }
    }
}

static void add_link(Docs *D, const char *name, const char *file, const char *anchor) {
    for (uint32_t i = 0; i < D->nlinks; i++)
        if (strcmp(D->links[i].name, name) == 0 &&
            strcmp(D->links[i].file, file) == 0)
            return;
    if (D->nlinks == D->caplinks) {
        D->caplinks = D->caplinks ? D->caplinks * 2 : 64;
        D->links = xrealloc(D->links, D->caplinks * sizeof *D->links);
    }
    D->links[D->nlinks].name = astr(D, name);
    D->links[D->nlinks].file = astr(D, file);
    D->links[D->nlinks].anchor = astr(D, anchor);
    D->nlinks++;
}

static void render_page(Docs *D, const DFile *f, const char *out_dir, bool html) {
    Sb b;
    char *slash = strrchr(f->stem, '/');
    const char *plain = slash ? slash + 1 : f->stem;
    char *outpath = xmalloc(strlen(out_dir) + strlen(plain) + 16);

    sprintf(outpath, "%s/%s.%s", out_dir, plain, html ? "html" : "md");
    sb_init(&b);
    if (html) {
        sb_puts(&b, "<!doctype html><html><head><meta charset=\"utf-8\"><title>");
        html_escape(&b, plain);
        sb_puts(&b, " - Craft API</title><style>body{font-family:system-ui,sans-serif;margin:2rem;max-width:70rem;line-height:1.45}pre{background:#f5f5f5;padding:.7rem;overflow:auto}code{background:#f5f5f5;padding:.1rem .25rem}.item{border-top:1px solid #ddd;padding:.6rem 0}.doc p{margin:.4rem 0}.kind{color:#666;font-size:.85rem}#q{padding:.4rem;width:24rem}</style></head><body>");
        sb_puts(&b, "<h1>");
        html_escape(&b, plain);
        sb_puts(&b, "</h1><input id=\"q\" placeholder=\"Search symbols\" oninput=\"var q=this.value.toLowerCase();document.querySelectorAll('.item').forEach(function(e){e.style.display=e.textContent.toLowerCase().indexOf(q)<0?'none':''})}\"><p><a href=\"index.html\">Index</a></p>");
        if (f->moddoc && f->moddoc[0]) {
            sb_puts(&b, "<div class=\"doc module-doc\">");
            for (const char *p = f->moddoc; *p;) {
                const char *e = strchr(p, '\n');

                if (!e) e = p + strlen(p);
                sb_puts(&b, "<p>");
                linkify(D, &b, astrndup(D, p, (size_t)(e - p)), true);
                sb_puts(&b, "</p>");
                p = *e ? e + 1 : e;
            }
            sb_puts(&b, "</div>");
        }
        for (uint32_t i = 0; i < f->nitems; i++) {
            const DItem *it = &f->items[i];

            sb_puts(&b, "<section class=\"item\" id=\"");
            html_escape(&b, it->anchor);
            sb_puts(&b, "\"><span class=\"kind\">");
            html_escape(&b, it->kind);
            sb_puts(&b, "</span> <strong>");
            html_escape(&b, it->name);
            sb_puts(&b, "</strong><pre>");
            linkify(D, &b, it->sig, true);
            sb_puts(&b, "</pre>");
            doc_paragraph(D, &b, it->doc, true);
            if (it->d->kind == DK_REQ) {
            }
            sb_puts(&b, "</section>");
        }
        if (f->nsats) {
            sb_puts(&b, "<h2>Implementations</h2><ul>");
            for (uint32_t i = 0; i < f->nsats; i++) {
                sb_puts(&b, "<li><code>");
                html_escape(&b, f->sats[i].sig);
                sb_puts(&b, "</code></li>");
            }
            sb_puts(&b, "</ul>");
        }
        sb_puts(&b, "</body></html>");
    } else {
        sb_printf(&b, "# %s\n\n", plain);
        sb_puts(&b, "[Index](index.md)\n\n");
        if (f->moddoc && f->moddoc[0]) {
            for (const char *p = f->moddoc; *p;) {
                const char *e = strchr(p, '\n');

                if (!e) e = p + strlen(p);
                sb_puts(&b, "> ");
                md_text(&b, astrndup(D, p, (size_t)(e - p)));
                sb_puts(&b, "\n\n");
                p = *e ? e + 1 : e;
            }
        }
        for (uint32_t i = 0; i < f->nitems; i++) {
            const DItem *it = &f->items[i];

            sb_printf(&b, "## %s `%s`\n\n", it->kind, it->name);
            sb_puts(&b, "```craft\n");
            linkify(D, &b, it->sig, false);
            sb_puts(&b, "\n```\n");
            doc_paragraph(D, &b, it->doc, false);
        }
        if (f->nsats) {
            sb_puts(&b, "\n## Implementations\n\n");
            for (uint32_t i = 0; i < f->nsats; i++)
                sb_printf(&b, "- `%s`\n", f->sats[i].sig);
        }
    }
    {
        FILE *fp = fopen(outpath, "wb");

        if (fp) {
            fwrite(sb_str(&b), 1, sb_len(&b), fp);
            fclose(fp);
        }
    }
    free(outpath);
    sb_free(&b);
}

static void render_index(Docs *D, const char *out_dir, bool html) {
    Sb b;
    char *outpath = xmalloc(strlen(out_dir) + 20);

    sprintf(outpath, "%s/index.%s", out_dir, html ? "html" : "md");
    sb_init(&b);
    if (html) {
        sb_puts(&b, "<!doctype html><html><head><meta charset=\"utf-8\"><title>Craft API</title></head><body><h1>Craft API</h1><ul>");
        for (uint32_t i = 0; i < D->nfiles; i++) {
            const char *slash = strrchr(D->files[i].stem, '/');
            const char *plain = slash ? slash + 1 : D->files[i].stem;

            sb_puts(&b, "<li><a href=\"");
            html_escape(&b, plain);
            sb_puts(&b, ".html\">");
            html_escape(&b, plain);
            sb_puts(&b, "</a></li>");
        }
        sb_puts(&b, "</ul></body></html>");
    } else {
        sb_puts(&b, "# Craft API\n\n");
        for (uint32_t i = 0; i < D->nfiles; i++) {
            const char *slash = strrchr(D->files[i].stem, '/');
            const char *plain = slash ? slash + 1 : D->files[i].stem;

            sb_printf(&b, "- [%s](%s.md)\n", plain, plain);
        }
    }
    {
        FILE *fp = fopen(outpath, "wb");

        if (fp) {
            fwrite(sb_str(&b), 1, sb_len(&b), fp);
            fclose(fp);
        }
    }
    free(outpath);
    sb_free(&b);
}

int cmd_doc(Session *s) {
    const Options *o = s->opt;
    Paths paths;
    TargetCfg tcfg;
    SemaOpts so;
    Sema *sema;
    Docs D;
    char **files;
    size_t nfiles, i;
    const char *outdir = (o->out && o->out[0]) ? o->out : "doc";
    bool html = true;
    int rc = 0;

    if (o->doc_format && o->doc_format[0]) {
        if (strcmp(o->doc_format, "md") == 0 || strcmp(o->doc_format, "markdown") == 0)
            html = false;
        else if (strcmp(o->doc_format, "html") != 0) {
            fprintf(stderr, "craft: error: --format must be html or md\n");
            return 2;
        }
    }
    if (tool_mkdirs(outdir) != 0) {
        fprintf(stderr, "craft: error: cannot create output directory %s\n", outdir);
        return 2;
    }
    files = tool_collect_craft(o->files, o->nfiles, &nfiles);
    if (nfiles == 0) {
        fprintf(stderr, "craft: error: doc: no .craft files found\n");
        tool_free_list(files, nfiles);
        return 2;
    }
    (void)paths_find(o->argv0, &paths);
    if (cmd_target_cfg(o, &tcfg) != 0) {
        paths_free(&paths);
        tool_free_list(files, nfiles);
        return 2;
    }
    memset(&so, 0, sizeof so);
    so.json = o->json;
    so.incdirs = o->incdirs;
    so.nincdirs = (uint32_t)o->nincdirs;
    so.cc = o->cc;
    so.cflags = o->cc_flags;
    so.ncflags = (uint32_t)o->ncc_flags;
    so.defs = o->defs;
    so.ndefs = (uint32_t)o->ndefs;
    so.undefs = o->undefs;
    so.nundefs = (uint32_t)o->nundefs;
    so.std_dir = (o->std_dir && o->std_dir[0]) ? o->std_dir : paths.std_dir;
    so.out_dir = o->sci_dir;
    so.cache_root = o->cache_dir;
    so.no_cache = o->no_cache;
    so.build_dir = o->build_dir;
    so.tcfg = &tcfg;
    sema = sema_new(&so);
    (void)prelude_load(sema);
    memset(&D, 0, sizeof D);
    D.ar = arena_new();
    D.md = !html;

    for (i = 0; i < nfiles; i++) {
        HirUnit *u = sema_load_main(sema, files[i]);
        DFile df;

        if (!u) {
            fprintf(stderr, "craft: error: cannot read %s\n", files[i]);
            rc = 2;
            continue;
        }
        (void)unit_process(sema, u);
        if (diags_count(sema->diags, SEV_ERROR) > 0)
            rc = 1;
        memset(&df, 0, sizeof df);
        df.path = astr(&D, files[i]);
        {
            const char *base = strrchr(files[i], '/');

            base = base ? base + 1 : files[i];
            df.base = astr(&D, base);
            df.stem = astrndup(&D, files[i], strlen(files[i]) - 6);
        }
        {
            size_t len = 0;
            const char *src = srcmap_text(sema->map, u->file, &len);

            df.moddoc = src ? collect_module_doc(&D, src, len) : astr(&D, "");
            for (uint32_t k = 0; k < u->items.n; k++) {
                const HirDef *d = u->items.v[k];

                if (!d)
                    continue;
                if (d->kind == DK_SATISFY) {
                    DSat sd;
                    const HirDef *req = d->as.sat.req;
                    const char *rn = req && req->name ? intern_str_any(req->name) : "?";
                    Sb sbp;

                    memset(&sd, 0, sizeof sd);
                    if (d->ast && src) {
                        sd.sig = extract_head(&D, src, len, d->ast->span.lo, d->ast->span.hi);
                    } else {
                        sb_init(&sbp);
                        sb_printf(&sbp, "implement %s", rn);
                        if (d->as.sat.args.n) {
                            sb_putc(&sbp, '(');
                            for (uint32_t z = 0; z < d->as.sat.args.n; z++) {
                                char tb[192];

                                if (z) sb_puts(&sbp, ", ");
                                if (d->as.sat.args.v[z])
                                    sb_puts(&sbp, hty_str(sema, d->as.sat.args.v[z], tb, sizeof tb));
                            }
                            sb_putc(&sbp, ')');
                        }
                        sd.sig = astr(&D, sb_str(&sbp));
                        sb_free(&sbp);
                    }
                    sd.doc = astr(&D, "");
                    if (df.nsats == df.capsats) {
                        df.capsats = df.capsats ? df.capsats * 2 : 8;
                        df.sats = xrealloc(df.sats, df.capsats * sizeof *df.sats);
                    }
                    df.sats[df.nsats++] = sd;
                    continue;
                }
                if (!(d->flags & DF_PUB) || !kind_name(d->kind))
                    continue;
                file_add_item(&D, &df, d, src ? src : "", len);
            }
        }
        {
            const char *slash = strrchr(df.stem, '/');
            const char *plain = slash ? slash + 1 : df.stem;
            Sb pg;

            sb_init(&pg);
            sb_printf(&pg, "%s.%s", plain, html ? "html" : "md");
            df.page = astr(&D, sb_str(&pg));
            sb_free(&pg);
        }
        for (uint32_t k = 0; k < df.nitems; k++)
            add_link(&D, df.items[k].name, df.page, df.items[k].anchor);
        if (D.nfiles == D.capfiles) {
            D.capfiles = D.capfiles ? D.capfiles * 2 : 8;
            D.files = xrealloc(D.files, D.capfiles * sizeof *D.files);
        }
        D.files[D.nfiles++] = df;
    }
    if (diags_count(sema->diags, SEV_ERROR) > 0)
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
    for (i = 0; i < D.nfiles; i++)
        render_page(&D, &D.files[i], outdir, html);
    render_index(&D, outdir, html);
    for (i = 0; i < D.nfiles; i++) {
        free(D.files[i].items);
        free(D.files[i].sats);
    }
    free(D.files);
    free(D.links);
    arena_free(D.ar);
    sema_free(sema);
    target_free(&tcfg);
    paths_free(&paths);
    tool_free_list(files, nfiles);
    if (o->doc_open)
        fprintf(stderr, "craft: documentation written to %s\n", outdir);
    return rc;
}
