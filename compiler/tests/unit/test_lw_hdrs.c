#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "tyfix.h"
#include "lower/emit_int.h"
#include "sema/tcfg.h"

/* M6c1 c30: configuration layout claims in the CHECKS section. */

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

int main(void) {
    TyFix f;
    Cw *w;
    Emit e;
    TargetCfg cfg;
    LayoutModel model;
    char *out;

    tyfix_new(&f);
    tcfg_host(&cfg);
    layout_model_from(&cfg, &model);
    w = cw_new(f.arena, f.map, "t.craft", false);
    memset(&e, 0, sizeof e);
    e.a = f.arena;
    e.cw = w;
    e.cfg = &cfg;
    e.model = &model;
    e.tctx = f.tc;
    e.d = f.diags;
    emit_config_layout_checks(&e);
    out = render(w);
    CHECK(strstr(out, "#include <stddef.h>") != NULL);
    CHECK(strstr(out, "#include <stdint.h>") != NULL);
    CHECK(strstr(out, "#include \"craft_base.h\"") != NULL);
    CHECK(strstr(out, "sizeof(void *) * 8") != NULL);
    CHECK(strstr(out, "sizeof(size_t) * 8") != NULL);
    CHECK(strstr(out, "SC_ALIGNOF(sc_max_align_t)") != NULL);
    CHECK(strstr(out, "typedef char sc_layout_chk_") != NULL);
    free(out);
    tyfix_free(&f);
    TEST_MAIN_END();
}
