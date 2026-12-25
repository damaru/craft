#include "cmds.h"

#include "base/diag.h"
#include "base/srcmap.h"
#include "ccdrv.h"
#include "cmd_sema.h"
#include "driver/paths.h"
#include "target.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int cmd_pipeline(Session *s);

int cmd_unimplemented(Session *s) {
    const char *name = s->opt->cmd ? s->opt->cmd : "?";

    fprintf(stderr, "craft: error: %s: not implemented\n", name);
    return 2;
}

/* Load the selected target preset or file. With no --target the host
   configuration is used; a named preset resolves in the toolchain's targets
   directory and a value containing '/' is a user file (Q158). */
static int target_cfg_load(const Options *o, TargetCfg *tcfg) {
    Paths paths;
    bool have_paths;
    SrcMap *sm;
    Diags *d;
    TargetCfg loaded;
    bool ok;

    if (!o->target) {
        tcfg_host(tcfg);
        return 0;
    }
    have_paths = paths_find(o->argv0, &paths);
    sm = srcmap_new();
    d = diags_new(sm);
    (void)srcmap_add(sm, "<command line>", "", 0);
    memset(&loaded, 0, sizeof loaded);
    ok = target_load(have_paths ? &paths : NULL, o->target, &loaded, d);
    if (!ok) {
        diags_print(d, o->json ? stdout : stderr, o->json);
        diags_free(d);
        srcmap_free(sm);
        if (have_paths)
            paths_free(&paths);
        return 2;
    }
    diags_free(d);
    srcmap_free(sm);
    if (have_paths)
        paths_free(&paths);
    *tcfg = loaded;
    return 0;
}

static int target_cfg_set(TargetCfg *tcfg, const char *key, const char *val) {
    if (!val)
        return 0;
    if (tcfg_set(tcfg, key, val) != 0) {
        fprintf(stderr, "craft: error: invalid %s '%s'\n", key, val);
        target_free(tcfg);
        return 2;
    }
    return 0;
}

/* `debug` and `test_mode` are fields of the hashed text, and `--ptr-bits`
   is the one option that can be unhonourable; every command that checks or
   compiles goes through this one construction so the hash is the same. */
int cmd_target_cfg(const Options *o, TargetCfg *tcfg) {
    if (target_cfg_load(o, tcfg) != 0)
        return 2;
    tcfg->debug = !o->release;
    if (o->freestanding)
        tcfg->hosted = false;
    tcfg->test_mode = o->test_mode;
    if (target_cfg_set(tcfg, "gc-binding", o->gc_binding) != 0)
        return 2;
    if (target_cfg_set(tcfg, "thread-binding", o->thread_binding) != 0)
        return 2;
    if (target_cfg_set(tcfg, "os-binding", o->os_binding) != 0)
        return 2;
    if (target_cfg_set(tcfg, "math-binding", o->math_binding) != 0)
        return 2;
    if (target_cfg_set(tcfg, "simd", o->simd_mode) != 0)
        return 2;
    for (size_t i = 0; i < o->ntarget_keys; i++) {
        const char *arg = o->target_keys[i];
        const char *eq = arg ? strchr(arg, '=') : NULL;
        char *key;
        size_t klen;
        int rc;

        if (!arg || !eq || eq == arg) {
            fputs("craft: error: --target-key needs K=V\n", stderr);
            target_free(tcfg);
            return 2;
        }
        klen = (size_t)(eq - arg);
        key = (char *)xmalloc(klen + 1);
        memcpy(key, arg, klen);
        key[klen] = '\0';
        rc = tcfg_set(tcfg, key, eq + 1);
        if (rc != 0) {
            fprintf(stderr, "craft: error: invalid --target-key value '%s'\n",
                    eq + 1);
            free(key);
            target_free(tcfg);
            return 2;
        }
        free(key);
    }
    if (o->ptr_bits) {
        if (tcfg_set(tcfg, "ptr-bits", o->ptr_bits) != 0) {
            fputs("craft: error: --ptr-bits needs 32 or 64\n", stderr);
            target_free(tcfg);
            return 2;
        }
        /* The pointer width decides the width of usize/isize on every ABI the
           compiler supports (the prim table is resized alongside it), so the
           two constants cannot disagree. tcfg_set's ptr-bits case resizes
           the layout entries but leaves usize_bits at the host value, so
           `--ptr-bits 32` used to report PTR_BITS 32 and USIZE_BITS 64 for a
           32-bit usize (D-generics). Driver-owned derivation, sema/tcfg.c keeps
           the setters. */
        if (tcfg_set(tcfg, "usize-bits", o->ptr_bits) != 0) {
            fputs("craft: error: --ptr-bits needs 32 or 64\n", stderr);
            target_free(tcfg);
            return 2;
        }
    }
    return 0;
}

/* The C-compiler options the language must refuse (ccflags.c's bad_flag:
   -ffast-math, -Ofast and the rest of the set - Q172). Every command that
   accepts --cc-flag goes through cc_options, which is the one place that
   knows all three sources of a C flag (--cc-flag, CRAFT_CFLAGS, the target
   file's cflags) and names the offending one in the E409 diagnostic.
   Returns 0, or 2 after printing it. */
int cmd_cc_flags_check(Session *s, const TargetCfg *tcfg) {
    char **v = NULL;
    size_t n = 0;
    bool ok;

    if (!s || !s->opt)
        return 0;
    ok = cc_options(tcfg, s->opt, &v, &n, s->diags);
    for (size_t i = 0; i < n; i++)
        free(v[i]);
    free(v);
    if (ok)
        return 0;
    /* The diagnostic is about the command line, not about a source file, but
       cc_options records it at Pos{0,0} and diags_print resolves that through
       the session SrcMap. No command has read a source into that map at this
       point (only the stage pipeline does), so the entry added here is the
       one the position resolves against. */
    (void)srcmap_add(s->map, "<command line>", "", 0);
    diags_print(s->diags, s->opt->json ? stdout : stderr, s->opt->json);
    return 2;
}

static const Cmd cmd_table[] = {
    { "compile", cmd_compile, "process a unit and write its interface" },
    { "check", cmd_check, "parse and check sources" },
    { "build", cmd_build, "build an executable" },
    { "link", cmd_link, "link compiled units into a program" },
    { "test", cmd_test, "run the program's tests" },
    { "demangle", cmd_demangle, "demangle Craft C names" },
    { "api", cmd_api, "inspect public signatures, laws, and capabilities" },
    { "fmt", cmd_fmt, "format Craft source files" },
    { "doc", cmd_doc, "generate HTML or Markdown API documentation" },
    { "lsp", cmd_lsp, "run the Craft language server over stdio" },
    { "cache", cmd_cache, "clean or verify the interface cache" },
    { NULL, NULL, NULL },
};

const Cmd *cmd_next(const Cmd *prev) {
    const Cmd *next = prev ? prev + 1 : cmd_table;
    return next->name ? next : NULL;
}

const Cmd *cmd_find(const char *name) {
    for (const Cmd *c = cmd_table; c->name; c++)
        if (strcmp(c->name, name) == 0)
            return c;
    return NULL;
}
