#include "cmd_sema.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lower/mangle.h"
#include "options.h"
#include "session.h"

/* Replace every complete C identifier in S[0..N) that begins with `sc_` by
   its the language spelling. Unmangled names and identifiers that are not a valid
   mangled name are copied unchanged. Returns false on a write error. */
static bool demangle_text(FILE *out, const char *s, size_t n) {
    size_t i = 0;

    while (i < n) {
        unsigned char c = (unsigned char)s[i];

        if (isalpha(c) || c == '_') {
            size_t start = i;
            size_t got;

            while (i < n) {
                unsigned char d = (unsigned char)s[i];

                if (!(isalnum(d) || d == '_'))
                    break;
                i++;
            }
            {
                size_t len = i - start;
                char namebuf[256];
                char stackbuf[256];
                char *name;
                char *tmp;
                size_t cap;

                if (len < 3 || strncmp(s + start, "sc_", 3) != 0)
                    goto plain;
                name = len < sizeof namebuf ? namebuf : xmalloc(len + 1);
                memcpy(name, s + start, len);
                name[len] = '\0';
                cap = len + 64;
                tmp = cap <= sizeof stackbuf ? stackbuf : xmalloc(cap);
                got = demangle(name, tmp, cap);
                if (name != namebuf)
                    free(name);
                if (got > 0 && (got != len || memcmp(tmp, s + start, len) != 0)) {
                    bool okw = fwrite(tmp, 1, got, out) == got;

                    if (tmp != stackbuf)
                        free(tmp);
                    if (!okw)
                        return false;
                    continue;
                }
                if (tmp != stackbuf)
                    free(tmp);
            }
        plain:
            if (fwrite(s + start, 1, i - start, out) != i - start)
                return false;
        } else {
            if (fputc(c, out) == EOF)
                return false;
            i++;
        }
    }
    return true;
}

static bool demangle_arg(FILE *out, const char *arg) {
    if (!demangle_text(out, arg, strlen(arg)))
        return false;
    return fputc('\n', out) != EOF;
}

static int demangle_stdin(FILE *in, FILE *out) {
    char *buf = NULL;
    size_t n = 0, cap = 0;
    bool ok;

    for (;;) {
        size_t got;

        if (n == cap) {
            cap = cap ? cap * 2 : 4096;
            buf = xrealloc(buf, cap);
        }
        got = fread(buf + n, 1, cap - n, in);
        n += got;
        if (got == 0) {
            if (ferror(in)) {
                free(buf);
                return 2;
            }
            break;
        }
    }
    ok = demangle_text(out, buf ? buf : "", n);
    free(buf);
    return ok ? 0 : 2;
}

int cmd_demangle(Session *s) {
    const Options *o = s ? s->opt : NULL;

    if (!o || o->nfiles == 0)
        return demangle_stdin(stdin, stdout);
    for (size_t i = 0; i < o->nfiles; i++) {
        if (!o->files[i])
            continue;
        if (!demangle_arg(stdout, o->files[i]))
            return 2;
    }
    return 0;
}
