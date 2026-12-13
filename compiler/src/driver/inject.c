#include "inject.h"

#include <stdlib.h>
#include <string.h>

static bool sev_parse(const char *s, Severity *out) {
    if (strcmp(s, "error") == 0) { *out = SEV_ERROR; return true; }
    if (strcmp(s, "warning") == 0) { *out = SEV_WARNING; return true; }
    if (strcmp(s, "note") == 0) { *out = SEV_NOTE; return true; }
    return false;
}

static bool num_parse(const char *s, size_t n, unsigned *out) {
    unsigned v = 0;

    if (n == 0)
        return false;
    if (n > 1 && (s[0] == 'E' || s[0] == 'e')) {
        s++;
        n--;
    }
    for (size_t i = 0; i < n; i++) {
        if (s[i] < '0' || s[i] > '9')
            return false;
        v = v * 10 + (unsigned)(s[i] - '0');
    }
    *out = v;
    return true;
}

static bool token(const char **p, const char **start, size_t *len) {
    const char *s = *p;
    const char *c = strchr(s, ':');

    if (!c)
        return false;
    *start = s;
    *len = (size_t)(c - s);
    *p = c + 1;
    return true;
}

bool inject_parse(const char *spec, Inject *out, char *err, size_t errn) {
    const char *p = spec;
    const char *tok;
    size_t n;
    char buf[64];

    memset(out, 0, sizeof *out);
    if (!token(&p, &tok, &n) || n >= sizeof buf)
        goto bad;
    memcpy(buf, tok, n);
    buf[n] = 0;
    if (strcmp(buf, "lint") == 0) {
        const char *name;
        size_t nn;

        out->lint = true;
        if (!token(&p, &name, &nn) || nn >= sizeof buf)
            goto bad;
        memcpy(buf, name, nn);
        buf[nn] = 0;
        if (!lint_find(buf, &out->id))
            goto bad;
    } else {
        if (!sev_parse(buf, &out->sev))
            goto bad;
        if (!token(&p, &tok, &n) || !num_parse(tok, n, &out->code))
            goto bad;
    }
    if (!token(&p, &tok, &n) || !num_parse(tok, n, &out->off))
        goto bad;
    out->msg = xmalloc(strlen(p) + 1);
    memcpy(out->msg, p, strlen(p) + 1);
    return true;

bad:
    if (err && errn)
        snprintf(err, errn, "invalid --inject-diag: %s", spec);
    return false;
}

void inject_apply(Diags *d, FileId f, const Inject *in) {
    Pos at = { f, in->off };

    if (in->lint)
        diag_lint(d, in->id, at, "%s", in->msg);
    else
        diag_add(d, in->sev, in->code, at, "%s", in->msg);
}

void inject_free(Inject *in) {
    if (!in)
        return;
    free(in->msg);
    in->msg = NULL;
}
