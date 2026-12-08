#include "resolve.h"

#include <string.h>

#include "modules.h"
#include "prelude.h"
#include "sema.h"
#include "ast_view.h"

/* Resolve one `include`/`cinclude` import item: find, load, register the
 * qualifier, and process the imported unit (recursively, cycle-checked). */
int resolve_import(Sema *s, HirUnit *u, const Node *n) {
    const char *text = NULL;
    bool quoted = false;
    bool is_c = n->aux == IMP_CINCLUDE;
    const Node *path = n->a;
    ModFind f;
    Module *m;

    if (!path)
        return 1;
    if (path->kind == NK_STRING) {
        text = intern_str(s->in, path->name, NULL);
        quoted = true;
    } else if (path->kind == NK_BARE_PATH) {
        text = intern_str(s->in, path->name, NULL);
    } else {
        sema_diag(s, SEV_ERROR, 200, node_pos(path), 0,
                  "a computed import path is not supported before M2d");
        return 1;
    }
    if (modules_find(s, u->file, text, quoted ? 1 : 0, is_c, node_pos(path), &f) != 0)
        return 1;
    m = modules_load(s, &f, node_pos(path));
    if (!m)
        return 1;
    if (m->unit == u) {
        sema_diag(s, SEV_ERROR, 202, node_pos(path), 0, "a unit cannot import itself");
        return 1;
    }
    if (m->loading) {
        char chain[512];
        size_t off = 0;

        off += (size_t)snprintf(chain + off, sizeof chain - off, "import cycle:");
        for (uint32_t i = 0; i < s->nunit_stack && off < sizeof chain; i++)
            off += (size_t)snprintf(chain + off, sizeof chain - off, "%s%s",
                                    i ? " -> " : " ", s->unit_stack[i]->path);
        if (off < sizeof chain)
            snprintf(chain + off, sizeof chain - off, " -> %s", m->path);
        sema_diag(s, SEV_ERROR, 202, node_pos(path), 0, "%s", chain);
        return 1;
    }
    (void)modules_import(s, u, m, n->name, is_c, node_pos(path));
    if (!m->exp)
        m->exp = NULL;                     /* exports are built by the unit's own processing */
    if (!m->loaded) {
        (void)unit_process(s, m->unit);     /* sets and clears m->loading itself */
        m->loaded = true;
    }
    return 0;
}
