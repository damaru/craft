#include "dyn_priv.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

sc_vm_t *sc_vm_new(void) {
    sc_vm_t *vm = (sc_vm_t *)calloc(1, sizeof *vm);
    if (!vm)
        scd_trap_msg("out of memory");
    return vm;
}

void sc_vm_free(sc_vm_t *vm) {
    if (!vm)
        return;
    free(vm->fns);
    free(vm);
}

void sc_vm_register(sc_vm_t *vm, const char *name, sc_dyn_fn_ptr fn, void *env) {
    size_t i;

    if (!vm || !name || !fn)
        return;
    for (i = 0; i < vm->n; i++) {
        if (strcmp(vm->fns[i].name, name) == 0) {
            vm->fns[i].fn = fn;
            vm->fns[i].env = env;
            return;
        }
    }
    if (vm->n == vm->cap) {
        size_t ncap = vm->cap ? vm->cap * 2u : 8u;
        ScVmEntry *ne = (ScVmEntry *)realloc(vm->fns, ncap * sizeof *ne);
        if (!ne)
            scd_trap_msg("out of memory");
        vm->fns = ne;
        vm->cap = ncap;
    }
    vm->fns[vm->n].name = name;
    vm->fns[vm->n].fn = fn;
    vm->fns[vm->n].env = env;
    vm->n++;
}

sc_dyn sc_vm_call(sc_vm_t *vm, const char *name, const sc_dyn *args, size_t nargs) {
    size_t i;

    if (vm && name) {
        for (i = 0; i < vm->n; i++) {
            if (strcmp(vm->fns[i].name, name) == 0)
                return vm->fns[i].fn(args, nargs, vm->fns[i].env);
        }
    }
    {
        char buf[128];
        int n = snprintf(buf, sizeof buf, "unknown vm function: %s", name ? name : "<null>");
        sc_trap_explicit("dyn", 0, 0, (const uint8_t *)buf, n > 0 ? (size_t)n : 0u);
    }
    return sc_dyn_null();
}

sc_dyn sc_dyn_int(sc_vm_t *vm, int64_t v) { (void)vm; return sc_dyn_from_int(v); }
sc_dyn sc_dyn_float(sc_vm_t *vm, double v) { (void)vm; return sc_dyn_from_float(v); }
sc_dyn sc_dyn_str(sc_vm_t *vm, const char *s, size_t len) { (void)vm; return sc_dyn_str_copy(s, len); }
sc_dyn sc_dyn_map(sc_vm_t *vm) { (void)vm; return sc_dyn_map_new(); }
sc_dyn sc_dyn_list(sc_vm_t *vm) { (void)vm; return sc_dyn_list_new(); }
sc_dyn sc_dyn_host(sc_vm_t *vm, void *ptr, const char *type_name, void (*finalizer)(void *)) {
    (void)vm;
    return sc_dyn_host_new(ptr, type_name, finalizer);
}
