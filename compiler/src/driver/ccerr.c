#include "ccerr.h"

#include <ctype.h>
#include <stdint.h>
#include <string.h>

#include "base/codes.h"

static bool ident_char(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

static const char *kind_word(LchkKind k) {
    switch (k) {
    case LC_WIDTH: return "width";
    case LC_SIZE: return "size";
    case LC_ALIGN: return "align";
    case LC_OFFSET: return "offset";
    }
    return "layout";
}

/* Find the first `sc_layout_chk_<N>` in TEXT whose N names an entry of
   CHECKS. Both GCC and Clang print the typedef identifier in the rejection. */
static bool find_check(const char *text, const LayoutChk *checks, size_t nchecks,
                       size_t *at, unsigned *cid) {
    const char *p = text;
    static const char pfx[] = "sc_layout_chk_";

    (void)nchecks;
    if (!text || !checks)
        return false;
    while ((p = strstr(p, pfx)) != NULL) {
        const char *q = p + sizeof pfx - 1;
        uint64_t v = 0;
        size_t digits = 0;

        if (p > text && ident_char(p[-1])) {
            p++;
            continue;
        }
        while (*q >= '0' && *q <= '9') {
            if (v > (uint64_t)UINT32_MAX / 16) {
                v = (uint64_t)UINT32_MAX + 1;
                break;
            }
            v = v * 10 + (uint64_t)(*q - '0');
            q++;
            digits++;
        }
        if (digits && (q == text + strlen(text) || !ident_char(*q)) &&
            v <= UINT32_MAX) {
            *at = (size_t)(p - text);
            *cid = (unsigned)v;
            return true;
        }
        p++;
    }
    return false;
}

static const LayoutChk *check_by_id(const LayoutChk *checks, size_t nchecks,
                                    unsigned id) {
    size_t i;

    for (i = 0; i < nchecks; i++)
        if (checks[i].id == id)
            return &checks[i];
    return NULL;
}

unsigned ccerr_classify(const char *text, const LayoutChk *checks,
                        size_t nchecks, unsigned *check_id) {
    size_t at = 0;
    unsigned id = UINT32_MAX;
    const LayoutChk *c;

    if (check_id)
        *check_id = UINT32_MAX;
    if (!find_check(text, checks, nchecks, &at, &id))
        return E_405;
    c = check_by_id(checks, nchecks, id);
    if (!c)
        return E_405;
    if (check_id)
        *check_id = id;
    return c->kind == LC_WIDTH ? E_405 : E_408;
}

int ccerr_report(Diags *d, const char *text, const char *target,
                 const LayoutChk *checks, size_t nchecks, const char *c_file) {
    size_t at = 0;
    unsigned id = UINT32_MAX;
    const char *tgt = target && *target ? target : "unknown target";
    DiagId did;
    unsigned code;

    if (!d)
        return 0;
    if (!text)
        text = "";
    if (!find_check(text, checks, nchecks, &at, &id) ||
        !(check_by_id(checks, nchecks, id) != NULL)) {
        if (c_file && *c_file)
            did = diag_add(d, SEV_ERROR, E_405, (Pos){ 0, 0 },
                           "C compiler rejected generated C file '%s'", c_file);
        else
            did = diag_add(d, SEV_ERROR, E_405, (Pos){ 0, 0 },
                           "C compiler rejected generated C");
        code = E_405;
    } else {
        const LayoutChk *c = check_by_id(checks, nchecks, id);
        const char *what;
        const char *expr;

        if (!c)
            return 0;
        what = c->what && *c->what ? c->what : "layout";
        expr = c->c_expr && *c->c_expr ? c->c_expr : "the C value";

        if (c->kind == LC_WIDTH) {
            did = diag_add(d, SEV_ERROR, E_405, (Pos){ 0, 0 },
                           "width layout check %u failed for %s on target %s: "
                           "expected %llu, C value '%s'",
                           id, what, tgt, (unsigned long long)c->expect, expr);
            code = E_405;
        } else {
            did = diag_add(d, SEV_ERROR, E_408, (Pos){ 0, 0 },
                           "%s layout check %u failed for %s on target %s: "
                           "expected %llu, C value '%s'",
                           kind_word(c->kind), id, what, tgt,
                           (unsigned long long)c->expect, expr);
            code = E_408;
        }
    }
    if (text[0] != '\0')
        diag_note(d, did, (Pos){ 0, 0 }, "%s", text);
    return (int)code;
}
