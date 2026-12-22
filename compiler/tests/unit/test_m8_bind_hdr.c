#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "driver/bindtab.h"
#include "driver/hdr_emit.h"

int main(void) {
    const BindDesc *b;

    b = bindtab_find(BK_THREAD, "posix");
    assert(b && strcmp(b->archives[0], "libsc_thread_posix.a") == 0);
    assert(strcmp(b->libs[0], "-lpthread") == 0);
    assert(strcmp(b->pins[0], "sc_gc_thread_register") == 0);

    b = bindtab_find(BK_GC, "boehm");
    assert(b && strcmp(b->archives[0], "libsc_gc_boehm.a") == 0);
    assert(strcmp(b->libs[0], "-lgc") == 0);

    b = bindtab_find(BK_MATH, "core-math");
    assert(b && strcmp(b->archives[0], "libsc_math_core.a") == 0 &&
           strcmp(b->archives[1], "libsc_math_exact.a") == 0);

    b = bindtab_find(BK_MATH, "system");
    assert(b && strcmp(b->libs[0], "-lm") == 0);

    b = bindtab_none_stubs();
    assert(b && strcmp(b->archives[0], "libsc_os_none.a") == 0);

    /* Header emission round-trip check */
    {
        const char *decls[] = { "typedef struct Point { int32_t x; int32_t y; } Point;" };
        const HdrFnProto fns[] = {
            { "int32_t", "add_points", "Point a, Point b" }
        };
        HdrSpec spec;
        const char *path = "/tmp/craft_test_m8_hdr.h";
        FILE *fp;
        char buf[1024];
        size_t n;

        spec.guard = "mylib.h";
        spec.decls = decls;
        spec.ndecls = 1;
        spec.fns = fns;
        spec.nfns = 1;

        assert(hdr_emit_file(&spec, path) == 0);
        fp = fopen(path, "r");
        assert(fp != NULL);
        n = fread(buf, 1, sizeof buf - 1, fp);
        buf[n] = '\0';
        fclose(fp);
        remove(path);

        assert(strstr(buf, "#ifndef MYLIB_H") != NULL);
        assert(strstr(buf, "extern \"C\"") != NULL);
        assert(strstr(buf, "void sc_program_init(int argc, char **argv);") != NULL);
        assert(strstr(buf, "int32_t add_points(Point a, Point b);") != NULL);
    }

    puts("PASS test_m8_bind_hdr");
    return 0;
}
