/* Program check 4 (spec/modules-and-tooling.md section 5, spec/rules.md
   B.9): every unit of the program was compiled against the same
   prelude/laws.craft hash. The hash is recorded in the unit's interface: the proof stage's
   @laws record carries the unit's prelude hash, and a future writer may also
   place it in @config as a configuration key. This check compares the
   recorded values across the units and reports E406 naming both units when
   they disagree. */

#include "link.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "base/codes.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "sema/fsutil.h"
#include "sema/sexp.h"

static void chk_diag(Diags *d, unsigned code, const char *fmt, ...) {
    char buf[1024];
    va_list ap;

    if (!d)
        return;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diag_add(d, SEV_ERROR, code, (Pos){ 0, 0 }, "%s", buf);
}

static SexpDoc *parse_iface(Arena *a, const char *path, const char *text,
                            size_t len, bool *ok) {
    SrcMap *sm = srcmap_new();
    Diags *td = diags_new(sm);
    FileId f = srcmap_add(sm, path ? path : "<interface>", text, len);
    SexpDoc *doc = sexp_doc_new_in(a);

    *ok = sexp_read(doc, td, f, text, len) != NULL;
    if (!*ok) {
        sexp_doc_free(doc);
        doc = NULL;
    }
    diags_free(td);
    srcmap_free(sm);
    return doc;
}

static const char *unit_label(const BuildPlan *p, size_t i, const char *iface) {
    const char *rel = build_plan_rel(p, i);

    if (rel && *rel)
        return rel;
    return iface && *iface ? iface : "?";
}

static bool node_text(const SexpNode *n, const char **s, size_t *len) {
    if (!n)
        return false;
    if (n->kind == SEXP_ATOM) {
        *s = sexp_atom_text(n, len);
        return *s != NULL;
    }
    if (n->kind == SEXP_STRING) {
        *s = sexp_str_data(n, len);
        return *s != NULL;
    }
    return false;
}

static bool is_hex64(const char *s, size_t n) {
    size_t i;

    if (!s || n != 64)
        return false;
    for (i = 0; i < n; i++) {
        char c = s[i];

        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
              (c >= 'A' && c <= 'F')))
            return false;
    }
    return true;
}

static bool node_hex64(const SexpNode *n, char out[65]) {
    const char *s;
    size_t len;

    if (!node_text(n, &s, &len) || !is_hex64(s, len))
        return false;
    memcpy(out, s, 64);
    out[64] = '\0';
    return true;
}

static bool find_hex_desc(const SexpNode *n, char out[65]) {
    const SexpNode *k;

    if (!n)
        return false;
    if (node_hex64(n, out))
        return true;
    if (n->kind != SEXP_LIST)
        return false;
    for (k = n->kids; k; k = k->next)
        if (find_hex_desc(k, out))
            return true;
    return false;
}

static bool key_is_prelude_laws(const char *k, size_t n) {
    static const char *const keys[] = {
        "prelude", "laws", "prelude-hash", "prelude_hash", "laws-hash",
        "laws_hash", "prelude-laws", "prelude_laws", "prelude-sha256",
        "prelude_sha256", "laws-sha256", "laws_sha256"
    };
    size_t i;

    for (i = 0; i < sizeof keys / sizeof keys[0]; i++)
        if (strlen(keys[i]) == n && memcmp(keys[i], k, n) == 0)
            return true;
    return false;
}

static bool record_names_prelude(const char *h) {
    return h && (strcmp(h, "prelude") == 0 ||
                 strncmp(h, "prelude-", 8) == 0 ||
                 strncmp(h, "prelude_", 8) == 0 ||
                 strcmp(h, "laws-hash") == 0 || strcmp(h, "laws_hash") == 0 ||
                 strcmp(h, "laws-sha256") == 0 || strcmp(h, "laws_sha256") == 0);
}

/* Walk a section form for a record naming the prelude hash. Both
   `(prelude "HEX"...)` (with optional `(sha256 "HEX")` nesting) and
   `(kv "prelude" "HEX")` configuration records are accepted. */
static bool walk_hash(const SexpNode *n, char out[65]) {
    const SexpNode *k;

    if (!n || n->kind != SEXP_LIST)
        return false;
    for (k = n->kids; k; k = k->next) {
        const char *h;

        if (k->kind != SEXP_LIST)
            continue;
        h = sexp_atom_text(sexp_head(k), NULL);
        if (record_names_prelude(h) && find_hex_desc(k, out))
            return true;
        if (h && strcmp(h, "kv") == 0) {
            const char *key;
            size_t kn;

            if (node_text(sexp_child(k, 1), &key, &kn) &&
                key_is_prelude_laws(key, kn) &&
                node_hex64(sexp_child(k, 2), out))
                return true;
        }
        if (walk_hash(k, out))
            return true;
    }
    return false;
}

static bool doc_prelude_hash(const SexpDoc *doc, char out[65]) {
    static const char *const secs[] = { "laws", "config", "unit" };
    size_t i;

    for (i = 0; i < sizeof secs / sizeof secs[0]; i++) {
        const SexpSection *sec = sexp_section_find(doc, secs[i]);

        if (sec && walk_hash(sec->form, out))
            return true;
    }
    return false;
}

int lchk_prelude(LinkCtx *c) {
    Arena *a;
    char base_hash[65];
    const char *base_label = NULL;
    const char *first_missing = NULL;
    bool have_base = false;
    size_t n, i;
    int rc = 0;

    if (!c || !c->plan)
        return 2;
    a = arena_new();
    base_hash[0] = '\0';
    n = build_plan_count(c->plan);
    for (i = 0; i < n; i++) {
        const char *iface;

        if (build_plan_skip(c->plan, i) || build_plan_provided(c->plan, i))
            continue;
        iface = build_plan_iface(c->plan, i);
        const char *label = unit_label(c->plan, i, iface);
        char *text;
        size_t len = 0;
        SexpDoc *doc;
        bool ok = false, has;
        char hash[65];

        if (!iface || !*iface) {
            chk_diag(c->d, E_406,
                     "link check prelude: unit '%s' has no interface", label);
            rc = 2;
            break;
        }
        text = fs_read_all(iface, &len);
        if (!text) {
            chk_diag(c->d, E_404,
                     "link check prelude: cannot read interface '%s' of unit '%s'",
                     iface, label);
            rc = 2;
            break;
        }
        doc = parse_iface(a, iface, text, len, &ok);
        if (!ok || !doc) {
            free(text);
            chk_diag(c->d, E_114,
                     "link check prelude: malformed interface '%s' of unit '%s'",
                     iface, label);
            rc = 2;
            break;
        }
        has = doc_prelude_hash(doc, hash);
        if (has) {
            if (!have_base) {
                memcpy(base_hash, hash, sizeof base_hash);
                base_label = label;
                have_base = true;
            } else if (strcmp(base_hash, hash) != 0) {
                chk_diag(c->d, E_406,
                         "program check prelude failed: unit '%s' recorded "
                         "prelude/laws.craft sha256 %s, but unit '%s' recorded %s",
                         label, hash, base_label, base_hash);
                rc = 1;
            }
        } else if (!first_missing) {
            first_missing = label;
        }
        free(text);
        sexp_doc_free(doc);
    }
    if (rc == 0 && have_base && first_missing) {
        chk_diag(c->d, E_406,
                 "program check prelude failed: unit '%s' recorded no "
                 "prelude/laws.craft hash, but unit '%s' recorded %s",
                 first_missing, base_label, base_hash);
        rc = 1;
    }
    arena_free(a);
    return rc;
}
