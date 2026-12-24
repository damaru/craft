#include "conc.h"

#include <string.h>

#include "sema/sema.h"
#include "sema/tc.h"

static bool conc_is_const_ctor(const HirDef *callee) {
    const char *nm;
    const char *pnm;

    if (!callee || !callee->name || !callee->parent || !callee->parent->name)
        return false;
    if (!callee->unit || !callee->unit->mod)
        return false;
    nm = intern_str_any(callee->name);
    pnm = intern_str_any(callee->parent->name);
    if (!nm || !pnm || strcmp(nm, "new") != 0)
        return false;
    return strcmp(pnm, "Atomic") == 0 || strcmp(pnm, "Mutex") == 0 ||
           strcmp(pnm, "RwLock") == 0 || strcmp(pnm, "Condvar") == 0;
}

static bool g_conc_registered = false;

void conc_register_all(void) {
    if (g_conc_registered)
        return;
    g_conc_registered = true;
    conc_register_types();
    conc_register_sir();
    conc_register_emit();
    conc_register_const();
}

static void conc_install(Sema *s) {
    Tc *tc;

    conc_register_all();
    tc = s ? tc_for_sema(s) : NULL;
    if (tc)
        tc_set_const_ctor(tc, conc_is_const_ctor);
}

const SemaPlugin conc_plugin = {
    "conc",
    conc_install
};
