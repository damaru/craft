#include "dyn_priv.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const k_tag_names[] = {
    "Null", "Bool", "Int", "Float", "Str", "List", "Map", "Fn", "Host"
};

const char *sc_dyn_tag_name(uint32_t tag) {
    if (tag <= SC_DYN_HOST)
        return k_tag_names[tag];
    return "Unknown";
}

void scd_trap_msg(const char *msg) {
    sc_trap_explicit("dyn", 0, 0, (const uint8_t *)msg, strlen(msg));
}

void scd_trap_tag(const char *expected, uint32_t found) {
    char buf[128];
    int n = snprintf(buf, sizeof buf, "type mismatch: expected %s, found %s",
                     expected, sc_dyn_tag_name(found));
    sc_trap_explicit("dyn", 0, 0, (const uint8_t *)buf, n > 0 ? (size_t)n : 0u);
}

void scd_trap_binop(const char *op, uint32_t ta, uint32_t tb) {
    char buf[128];
    int n = snprintf(buf, sizeof buf, "invalid operands for %s: %s and %s",
                     op, sc_dyn_tag_name(ta), sc_dyn_tag_name(tb));
    sc_trap_explicit("dyn", 0, 0, (const uint8_t *)buf, n > 0 ? (size_t)n : 0u);
}

sc_dyn sc_dyn_null(void) {
    sc_dyn d;
    memset(&d, 0, sizeof d);
    return d;
}

sc_dyn sc_dyn_bool(int b) {
    sc_dyn d;
    memset(&d, 0, sizeof d);
    d.tag = SC_DYN_BOOL;
    d.aux = b ? 1u : 0u;
    return d;
}

sc_dyn sc_dyn_from_int(int64_t v) {
    sc_dyn d;
    memset(&d, 0, sizeof d);
    d.tag = SC_DYN_INT;
    d.v.i = v;
    return d;
}

sc_dyn sc_dyn_from_float(double v) {
    sc_dyn d;
    memset(&d, 0, sizeof d);
    d.tag = SC_DYN_FLOAT;
    d.v.f = v;
    return d;
}

/* Locale-independent ASCII decimal parser (no locale dependency on '.'). */
sc_dyn sc_dyn_float_text(const char *s, size_t len) {
    char stack_buf[128];
    char *buf = (len + 1u <= sizeof stack_buf) ? stack_buf : (char *)malloc(len + 1u);
    char *end = NULL;
    double v;

    if (!buf)
        scd_trap_msg("out of memory");
    memcpy(buf, s, len);
    buf[len] = '\0';
    v = strtod(buf, &end);
    if (buf != stack_buf)
        free(buf);
    return sc_dyn_from_float(v);
}

typedef struct sc_dyn_str_spill {
    size_t len;
    const char *ptr;
} sc_dyn_str_spill;

sc_dyn sc_dyn_str_static(const char *s, size_t len) {
    sc_dyn d;
    memset(&d, 0, sizeof d);
    d.tag = SC_DYN_STR;
    if (len >= UINT32_MAX) {
        /* Q196: spill strings >= 2^32-1 bytes to GC-managed DynStr header. */
        sc_dyn_str_spill *sp = (sc_dyn_str_spill *)sc_gc_alloc(sizeof *sp);
        if (!sp)
            scd_trap_msg("out of memory");
        sp->len = len;
        sp->ptr = s ? s : "";
        d.aux = UINT32_MAX;
        d.v.p = sp;
        return d;
    }
    d.aux = (uint32_t)len;
    d.v.s = s ? s : "";
    return d;
}

sc_dyn sc_dyn_str_copy(const char *s, size_t len) {
    char *cp;
    sc_dyn d;

    if (len >= UINT32_MAX)
        scd_trap_msg("string exceeds 2^32-2 bytes");
    cp = (char *)sc_gc_alloc(len + 1u);
    if (len > 0 && s)
        memcpy(cp, s, len);
    cp[len] = '\0';
    memset(&d, 0, sizeof d);
    d.tag = SC_DYN_STR;
    d.aux = (uint32_t)len;
    d.v.s = cp;
    return d;
}

sc_dyn sc_dyn_fn_new(sc_dyn_fn_ptr fn, void *env, const char *name) {
    sc_dyn_fn_t *f = (sc_dyn_fn_t *)sc_gc_alloc(sizeof *f);
    sc_dyn d;

    f->fn = fn;
    f->env = env;
    f->name = name;
    memset(&d, 0, sizeof d);
    d.tag = SC_DYN_FN;
    d.v.p = f;
    return d;
}

typedef struct sc_dyn_raw_fn_env {
    sc_dyn_raw_fn_ptr fn;
} sc_dyn_raw_fn_env;

static sc_dyn sc_dyn_raw_fn_tramp(const sc_dyn *args, size_t nargs, void *envp) {
    sc_dyn_raw_fn_env *re = (sc_dyn_raw_fn_env *)envp;
    sc_dyn_slice_like sl;

    sl.ptr = args;
    sl.len = nargs;
    return re->fn(sl);
}

sc_dyn sc_dyn_fn_new_raw(sc_dyn_raw_fn_ptr fn) {
    sc_dyn_raw_fn_env *re = (sc_dyn_raw_fn_env *)sc_gc_alloc(sizeof *re);

    re->fn = fn;
    return sc_dyn_fn_new(sc_dyn_raw_fn_tramp, re, NULL);
}

typedef struct sc_dyn_closure_env {
    void *fn;
    void *env;
} sc_dyn_closure_env;

static sc_dyn sc_dyn_closure_tramp(const sc_dyn *args, size_t nargs, void *envp) {
    sc_dyn_closure_env *ce = (sc_dyn_closure_env *)envp;
    sc_dyn_slice_like sl;
    sc_dyn (*fn)(void *, sc_dyn_slice_like);

    sl.ptr = args;
    sl.len = nargs;
    memcpy(&fn, &ce->fn, sizeof fn);
    return fn(ce->env, sl);
}

sc_dyn sc_dyn_fn_new_closure(sc_dyn_closure_box c) {
    sc_dyn_closure_env *ce = (sc_dyn_closure_env *)sc_gc_alloc(sizeof *ce);

    ce->fn = c.fn;
    ce->env = c.env;
    return sc_dyn_fn_new(sc_dyn_closure_tramp, ce, "closure");
}

sc_dyn sc_dyn_host_new(void *ptr, const char *type_name, void (*finalizer)(void *)) {
    sc_dyn_host_t *h = (sc_dyn_host_t *)sc_gc_alloc(sizeof *h);
    sc_dyn d;

    h->ptr = ptr;
    h->type_name = type_name;
    h->finalizer = finalizer;
    h->vt = NULL;
    memset(&d, 0, sizeof d);
    d.tag = SC_DYN_HOST;
    d.v.p = h;
    return d;
}

sc_dyn sc_dyn_host_new_vt(void *ptr, const void *vt) {
    sc_dyn_host_t *h = (sc_dyn_host_t *)sc_gc_alloc(sizeof *h);
    sc_dyn d;

    h->ptr = ptr;
    h->type_name = NULL;
    h->finalizer = NULL;
    h->vt = vt;
    memset(&d, 0, sizeof d);
    d.tag = SC_DYN_HOST;
    d.v.p = h;
    return d;
}

void *sc_dyn_host_parts(sc_dyn d, const void **out_vt) {
    sc_dyn_host_t *h;
    if (d.tag != SC_DYN_HOST)
        scd_trap_tag("Host", d.tag);
    h = (sc_dyn_host_t *)d.v.p;
    if (out_vt)
        *out_vt = h ? h->vt : NULL;
    return h ? h->ptr : NULL;
}

sc_dyn sc_dyn_call(sc_dyn d, const sc_dyn *args, size_t nargs) {
    sc_dyn_fn_t *f;
    if (d.tag != SC_DYN_FN)
        scd_trap_tag("Fn", d.tag);
    f = (sc_dyn_fn_t *)d.v.p;
    if (!f || !f->fn)
        scd_trap_msg("invalid Dyn function");
    return f->fn(args, nargs, f->env);
}

int sc_dyn_truthy(sc_dyn d) {
    if (d.tag == SC_DYN_NULL)
        return 0;
    if (d.tag == SC_DYN_BOOL)
        return d.aux != 0;
    return 1;
}

int sc_dyn_as_bool(sc_dyn d) {
    if (d.tag != SC_DYN_BOOL)
        scd_trap_tag("Bool", d.tag);
    return d.aux != 0;
}

int64_t sc_dyn_as_int(sc_dyn d) {
    if (d.tag != SC_DYN_INT)
        scd_trap_tag("Int", d.tag);
    return d.v.i;
}

double sc_dyn_as_float(sc_dyn d) {
    if (d.tag != SC_DYN_FLOAT)
        scd_trap_tag("Float", d.tag);
    return d.v.f;
}

double sc_dyn_to_f64(sc_dyn d) {
    if (d.tag == SC_DYN_FLOAT)
        return d.v.f;
    if (d.tag == SC_DYN_INT)
        return (double)d.v.i;
    scd_trap_tag("Int or Float", d.tag);
    return 0.0;
}

const char *sc_dyn_as_str(sc_dyn d, size_t *out_len) {
    if (d.tag != SC_DYN_STR)
        scd_trap_tag("Str", d.tag);
    if (d.aux == UINT32_MAX && d.v.p) {
        const sc_dyn_str_spill *sp = (const sc_dyn_str_spill *)d.v.p;
        if (out_len)
            *out_len = sp->len;
        return sp->ptr ? sp->ptr : "";
    }
    if (out_len)
        *out_len = (size_t)d.aux;
    return d.v.s ? d.v.s : "";
}

sc_dyn_list_t *sc_dyn_as_list(sc_dyn d) {
    if (d.tag != SC_DYN_LIST)
        scd_trap_tag("List", d.tag);
    return (sc_dyn_list_t *)d.v.p;
}

sc_dyn_map_t *sc_dyn_as_map(sc_dyn d) {
    if (d.tag != SC_DYN_MAP)
        scd_trap_tag("Map", d.tag);
    return (sc_dyn_map_t *)d.v.p;
}

void *sc_dyn_as_host(sc_dyn d, const char **out_type) {
    sc_dyn_host_t *h;
    if (d.tag != SC_DYN_HOST)
        scd_trap_tag("Host", d.tag);
    h = (sc_dyn_host_t *)d.v.p;
    if (out_type)
        *out_type = h ? h->type_name : NULL;
    return h ? h->ptr : NULL;
}

void *sc_dyn_list_handle(sc_dyn d) {
    return (void *)sc_dyn_as_list(d);
}

void *sc_dyn_map_handle(sc_dyn d) {
    return (void *)sc_dyn_as_map(d);
}

void *sc_dyn_fn_handle(sc_dyn d) {
    if (d.tag != SC_DYN_FN)
        scd_trap_tag("Fn", d.tag);
    return d.v.p;
}

void *sc_dyn_host_handle(sc_dyn d) {
    if (d.tag != SC_DYN_HOST)
        scd_trap_tag("Host", d.tag);
    return d.v.p;
}

static sc_dyn sc_dyn_from_handle(uint32_t tag, const void *p) {
    sc_dyn d;
    memset(&d, 0, sizeof d);
    d.tag = tag;
    d.v.p = (void *)p;
    return d;
}

sc_dyn sc_dyn_from_list_handle(const void *p) { return sc_dyn_from_handle(SC_DYN_LIST, p); }
sc_dyn sc_dyn_from_map_handle(const void *p)  { return sc_dyn_from_handle(SC_DYN_MAP, p); }
sc_dyn sc_dyn_from_fn_handle(const void *p)   { return sc_dyn_from_handle(SC_DYN_FN, p); }
sc_dyn sc_dyn_from_host_handle(const void *p) { return sc_dyn_from_handle(SC_DYN_HOST, p); }

int sc_dyn_try_bool(sc_dyn d, int *out) {
    if (d.tag != SC_DYN_BOOL) return 0;
    if (out) *out = (d.aux != 0);
    return 1;
}

int sc_dyn_try_int(sc_dyn d, int64_t *out) {
    if (d.tag != SC_DYN_INT) return 0;
    if (out) *out = d.v.i;
    return 1;
}

int sc_dyn_try_float(sc_dyn d, double *out) {
    if (d.tag != SC_DYN_FLOAT) return 0;
    if (out) *out = d.v.f;
    return 1;
}

int sc_dyn_try_f64(sc_dyn d, double *out) {
    if (d.tag == SC_DYN_FLOAT) { if (out) *out = d.v.f; return 1; }
    if (d.tag == SC_DYN_INT)   { if (out) *out = (double)d.v.i; return 1; }
    return 0;
}

int sc_dyn_try_str(sc_dyn d, const char **out_ptr, size_t *out_len) {
    if (d.tag != SC_DYN_STR) return 0;
    if (d.aux == UINT32_MAX) {
        const sc_dyn_str_spill *sp = (const sc_dyn_str_spill *)d.v.p;
        if (out_ptr) *out_ptr = sp && sp->ptr ? sp->ptr : "";
        if (out_len) *out_len = sp ? sp->len : 0;
        return 1;
    }
    if (out_ptr) *out_ptr = d.v.s ? d.v.s : "";
    if (out_len) *out_len = (size_t)d.aux;
    return 1;
}
