#include "cmd_sema.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tools/fmt.h"
#include "tools/text.h"

static char *slurp_stdin(size_t *len) {
    char *buf = NULL;
    size_t cap = 0, n = 0;

    for (;;) {
        size_t got;

        if (n == cap) {
            cap = cap ? cap * 2 : 8192;
            buf = xrealloc(buf, cap + 1);
        }
        got = fread(buf + n, 1, cap - n, stdin);
        n += got;
        if (got == 0)
            break;
    }
    if (!buf)
        buf = xmalloc(1);
    buf[n] = '\0';
    *len = n;
    return buf;
}

int cmd_fmt(Session *s) {
    const Options *o = s->opt;
    char **files;
    size_t nfiles, i;
    int rc = 0;

    if (o->fmt_stdin) {
        size_t len = 0, outlen = 0;
        char *src = slurp_stdin(&len);
        char *err = NULL;
        char *out = craft_fmt_source("<stdin>", src, len, &outlen, &err);

        if (!out) {
            fprintf(stderr, "craft: error: fmt: %s\n", err ? err : "cannot format");
            free(err);
            free(src);
            return 2;
        }
        if (o->check) {
            if (outlen != len || memcmp(out, src, len) != 0)
                rc = 1;
        } else {
            fwrite(out, 1, outlen, stdout);
        }
        free(out);
        free(src);
        return rc;
    }

    files = tool_collect_craft(o->files, o->nfiles, &nfiles);
    for (i = 0; i < nfiles; i++) {
        size_t len = 0, outlen = 0;
        char *src = tool_read_file(files[i], &len);
        char *err = NULL;
        char *out;

        if (!src) {
            fprintf(stderr, "craft: error: cannot read %s\n", files[i]);
            rc = 2;
            continue;
        }
        out = craft_fmt_source(files[i], src, len, &outlen, &err);
        if (!out) {
            fprintf(stderr, "craft: error: fmt %s: %s\n", files[i],
                    err ? err : "cannot format");
            free(err);
            free(src);
            if (rc == 0)
                rc = 2;
            continue;
        }
        if (outlen != len || memcmp(out, src, len) != 0) {
            if (o->check) {
                printf("%s\n", files[i]);
                if (rc == 0)
                    rc = 1;
            } else {
                FILE *fp = fopen(files[i], "wb");

                if (!fp || fwrite(out, 1, outlen, fp) != outlen ||
                    fclose(fp) != 0) {
                    fprintf(stderr, "craft: error: cannot write %s\n", files[i]);
                    if (fp)
                        (void)fclose(fp);
                    if (rc == 0)
                        rc = 2;
                }
            }
        }
        free(out);
        free(src);
    }
    tool_free_list(files, nfiles);
    return rc;
}
