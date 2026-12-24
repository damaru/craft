#ifndef SC_CRAFT_DYN_H
#define SC_CRAFT_DYN_H

#include <stddef.h>
#include <stdint.h>

/* the language dyn Dyn 16-byte tagged union & host API (spec/dyn.md §2, §4; spec/lib/dyn.md). */

typedef enum sc_dyn_tag {
    SC_DYN_NULL = 0,
    SC_DYN_BOOL,
    SC_DYN_INT,
    SC_DYN_FLOAT,
    SC_DYN_STR,
    SC_DYN_LIST,
    SC_DYN_MAP,
    SC_DYN_FN,
    SC_DYN_HOST
} sc_dyn_tag;

typedef struct sc_dyn_list sc_dyn_list_t;
typedef struct sc_dyn_map  sc_dyn_map_t;
typedef struct sc_dyn_fn   sc_dyn_fn_t;
typedef struct sc_dyn_host sc_dyn_host_t;
typedef struct sc_vm       sc_vm_t;

typedef struct sc_dyn {
    uint32_t tag;
    uint32_t aux; /* SC_DYN_STR: byte length (<= UINT32_MAX); SC_DYN_BOOL: 0/1 */
    union {
        int64_t i;
        double f;
        const char *s;
        void *p;
    } v;
} sc_dyn;

typedef char sc_dyn_size_check[(sizeof(sc_dyn) == 16) ? 1 : -1];

typedef sc_dyn (*sc_dyn_fn_ptr)(const sc_dyn *args, size_t nargs, void *env);

/* Tag names and constructors */
const char *sc_dyn_tag_name(uint32_t tag);
sc_dyn sc_dyn_null(void);
sc_dyn sc_dyn_bool(int b);
sc_dyn sc_dyn_from_int(int64_t v);
sc_dyn sc_dyn_from_float(double v);
sc_dyn sc_dyn_float_text(const char *s, size_t len);
sc_dyn sc_dyn_str_static(const char *s, size_t len);
sc_dyn sc_dyn_str_copy(const char *s, size_t len);
sc_dyn sc_dyn_list_new(void);
sc_dyn sc_dyn_map_new(void);
typedef struct sc_dyn_slice_like {
    const sc_dyn *ptr;
    size_t len;
} sc_dyn_slice_like;

typedef sc_dyn (*sc_dyn_raw_fn_ptr)(sc_dyn_slice_like args);

sc_dyn sc_dyn_fn_new(sc_dyn_fn_ptr fn, void *env, const char *name);
sc_dyn sc_dyn_fn_new_raw(sc_dyn_raw_fn_ptr fn);
/* the language gc closure box { fn, drop, env } passed by value (same SysV layout). */
typedef struct sc_dyn_closure_box {
    void *fn;
    void (*drop)(void *);
    void *env;
} sc_dyn_closure_box;
sc_dyn sc_dyn_fn_new_closure(sc_dyn_closure_box c);
sc_dyn sc_dyn_host_new(void *ptr, const char *type_name, void (*finalizer)(void *));
sc_dyn sc_dyn_host_new_vt(void *ptr, const void *vt);
void   *sc_dyn_host_parts(sc_dyn d, const void **out_vt);
sc_dyn sc_dyn_call(sc_dyn d, const sc_dyn *args, size_t nargs);

/* Dynamic-file helpers (spec/dyn.md §3 rule 3) */
sc_dyn sc_dyn_index_get(sc_dyn d, sc_dyn key);
void   sc_dyn_index_set(sc_dyn d, sc_dyn key, sc_dyn val);
sc_dyn sc_dyn_invoke(sc_dyn d, const char *name, size_t name_len,
                     const sc_dyn *args, size_t nargs);
sc_dyn sc_dyn_get_prop(sc_dyn d, const char *name, size_t name_len);

/* Inspection & extraction (as_* trap on mismatch; try_* return 1/0) */
int           sc_dyn_truthy(sc_dyn d);
int           sc_dyn_as_bool(sc_dyn d);
int64_t       sc_dyn_as_int(sc_dyn d);
double        sc_dyn_as_float(sc_dyn d);
double        sc_dyn_to_f64(sc_dyn d);
const char   *sc_dyn_as_str(sc_dyn d, size_t *out_len);
sc_dyn_list_t *sc_dyn_as_list(sc_dyn d);
sc_dyn_map_t  *sc_dyn_as_map(sc_dyn d);
void         *sc_dyn_as_host(sc_dyn d, const char **out_type);

/* GC-backed handle extraction/reconstruction (std/dyn DynList/DynMap/DynFn/HostObj). */
void *sc_dyn_list_handle(sc_dyn d);
void *sc_dyn_map_handle(sc_dyn d);
void *sc_dyn_fn_handle(sc_dyn d);
void *sc_dyn_host_handle(sc_dyn d);
sc_dyn sc_dyn_from_list_handle(const void *p);
sc_dyn sc_dyn_from_map_handle(const void *p);
sc_dyn sc_dyn_from_fn_handle(const void *p);
sc_dyn sc_dyn_from_host_handle(const void *p);

int sc_dyn_try_bool(sc_dyn d, int *out);
int sc_dyn_try_int(sc_dyn d, int64_t *out);
int sc_dyn_try_float(sc_dyn d, double *out);
int sc_dyn_try_f64(sc_dyn d, double *out);
int sc_dyn_try_str(sc_dyn d, const char **out_ptr, size_t *out_len);

/* DynList operations */
size_t sc_dyn_list_len(const sc_dyn_list_t *l);
sc_dyn sc_dyn_list_get(const sc_dyn_list_t *l, size_t idx);
int    sc_dyn_list_at(const sc_dyn_list_t *l, size_t idx, sc_dyn *out);
void   sc_dyn_list_set(sc_dyn_list_t *l, size_t idx, sc_dyn val);
void   sc_dyn_list_push(sc_dyn_list_t *l, sc_dyn val);
sc_dyn sc_dyn_list_pop(sc_dyn_list_t *l);
void   sc_dyn_list_insert_at(sc_dyn_list_t *l, size_t idx, sc_dyn val);
sc_dyn sc_dyn_list_remove(sc_dyn_list_t *l, size_t idx);

/* DynMap operations (insertion-ordered, Str keys only, O(1) lookup) */
size_t sc_dyn_map_len(const sc_dyn_map_t *m);
int    sc_dyn_map_has(const sc_dyn_map_t *m, const char *k, size_t klen);
sc_dyn sc_dyn_map_get(const sc_dyn_map_t *m, const char *k, size_t klen);
int    sc_dyn_map_at(const sc_dyn_map_t *m, const char *k, size_t klen, sc_dyn *out);
void   sc_dyn_map_set(sc_dyn_map_t *m, sc_dyn key, sc_dyn val);
void   sc_dyn_map_set_str(sc_dyn_map_t *m, const char *k, size_t klen, sc_dyn val);
int    sc_dyn_map_remove(sc_dyn_map_t *m, const char *k, size_t klen, sc_dyn *out);
sc_dyn sc_dyn_map_keys(const sc_dyn_map_t *m);
void   sc_dyn_map_entry_at(const sc_dyn_map_t *m, size_t idx,
                           const char **out_k, size_t *out_klen, sc_dyn *out_v);

/* Deep equality, ordering, and dynamic arithmetic */
int    sc_dyn_deep_eq(sc_dyn a, sc_dyn b);
int    sc_dyn_lt(sc_dyn a, sc_dyn b);
int    sc_dyn_le(sc_dyn a, sc_dyn b);
sc_dyn sc_dyn_add(sc_dyn a, sc_dyn b);
sc_dyn sc_dyn_sub(sc_dyn a, sc_dyn b);
sc_dyn sc_dyn_mul(sc_dyn a, sc_dyn b);
sc_dyn sc_dyn_div(sc_dyn a, sc_dyn b);
sc_dyn sc_dyn_rem(sc_dyn a, sc_dyn b);
sc_dyn sc_dyn_neg(sc_dyn a);
sc_dyn sc_dyn_deep_copy(sc_dyn d);

/* Host API (spec/dyn.md §4) */
sc_vm_t *sc_vm_new(void);
void     sc_vm_free(sc_vm_t *vm);
void     sc_vm_register(sc_vm_t *vm, const char *name, sc_dyn_fn_ptr fn, void *env);
sc_dyn   sc_vm_call(sc_vm_t *vm, const char *name, const sc_dyn *args, size_t nargs);
sc_dyn   sc_dyn_int(sc_vm_t *vm, int64_t v);
sc_dyn   sc_dyn_float(sc_vm_t *vm, double v);
sc_dyn   sc_dyn_str(sc_vm_t *vm, const char *s, size_t len);
sc_dyn   sc_dyn_map(sc_vm_t *vm);
sc_dyn   sc_dyn_list(sc_vm_t *vm);
sc_dyn   sc_dyn_host(sc_vm_t *vm, void *ptr, const char *type_name, void (*finalizer)(void *));

#endif
