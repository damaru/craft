#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Generates one-function-per-file `none` OS stub sources from runtime/include/craft_os.h
 * (spec/bindings.md §1.5). Each stub calls sc_trap_stub(family, fn). */

static const char *family_of(const char *fn) {
    if (strncmp(fn, "sc_fs_", 6) == 0)   return "fs";
    if (strncmp(fn, "sc_proc_", 8) == 0) return "proc";
    if (strncmp(fn, "sc_net_", 7) == 0)  return "net";
    if (strncmp(fn, "sc_time_", 8) == 0) return "time";
    return "os";
}

int main(int argc, char **argv) {
    FILE *in;
    char line[1024];
    char outpath[1024];
    int count = 0;

    if (argc != 3) {
        fprintf(stderr, "usage: genstub <craft_os.h> <out_dir>\n");
        return 2;
    }
    in = fopen(argv[1], "r");
    if (!in) {
        perror(argv[1]);
        return 1;
    }

    while (fgets(line, sizeof line, in)) {
        char *p = line;
        char *lp, *sc, *fn_start, *fn_end;
        char fn[128];
        size_t flen;
        FILE *out;

        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '/' || *p == '\0' || *p == '\n' ||
            strncmp(p, "typedef", 7) == 0 || strncmp(p, "extern", 6) == 0)
            continue;
        lp = strchr(p, '(');
        sc = strchr(p, ';');
        if (!lp || !sc || lp > sc)
            continue;

        fn_end = lp;
        while (fn_end > p && (fn_end[-1] == ' ' || fn_end[-1] == '\t'))
            fn_end--;
        fn_start = fn_end;
        while (fn_start > p && (isalnum((unsigned char)fn_start[-1]) || fn_start[-1] == '_'))
            fn_start--;
        flen = (size_t)(fn_end - fn_start);
        if (flen < 4 || flen >= sizeof fn || strncmp(fn_start, "sc_", 3) != 0)
            continue;
        memcpy(fn, fn_start, flen);
        fn[flen] = '\0';

        /* Strip trailing ';' and newline from prototype. */
        *sc = '\0';
        snprintf(outpath, sizeof outpath, "%s/%s.c", argv[2], fn);
        out = fopen(outpath, "w");
        if (!out) {
            perror(outpath);
            fclose(in);
            return 1;
        }
        fprintf(out, "#include \"craft_os.h\"\n");
        fprintf(out, "#include \"craft_trap.h\"\n\n");
        fprintf(out, "%s {\n", p);
        fprintf(out, "    sc_trap_stub(\"%s\", \"%s\");\n", family_of(fn), fn);
        fprintf(out, "}\n");
        fclose(out);
        count++;
    }
    fclose(in);

    /* Emit ABI sentinel for none binding. */
    snprintf(outpath, sizeof outpath, "%s/sc_os_abi_none.c", argv[2]);
    {
        FILE *out = fopen(outpath, "w");
        if (!out) { perror(outpath); return 1; }
        fputs("#include \"craft_os.h\"\nconst int sc_os_abi_1 = 1;\n", out);
        fclose(out);
    }

    if (count == 0) {
        fprintf(stderr, "genstub: no sc_* prototypes found in %s\n", argv[1]);
        return 1;
    }
    return 0;
}
