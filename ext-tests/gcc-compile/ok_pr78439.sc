// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr78439.c
// tags: portable c99
// c-note: The anonymous inner struct member is named
// c-note: demangle_component_inner. The struct field named type is
// c-note: renamed typ (type is reserved). fn3 and fn4 are extern C
// c-note: declarations. The chained assignment in fn1 is sequenced.
// c-note: The VLAs e[d.num_comps] and f[d.num_subs] are concretised
// c-note: away to single locals: only their decayed pointers are used.
enum demangle_component_type {
    DEMANGLE_COMPONENT_THROW_SPEC
}
struct demangle_component_inner {
    left: ptr demangle_component,
    right: ptr demangle_component
}
struct demangle_component {
    typ: demangle_component_type,
    inner: demangle_component_inner
}
struct d_info {
    comps: ptr demangle_component,
    next_comp: i32,
    num_comps: i32,
    subs: ptr demangle_component,
    num_subs: i32,
    is_conversion: i32
}
extern "C" {
    fn fn3(p: ptr i32) -> i32;
    fn fn4(p: ptr d_info, n: i32) -> void;
}
var a: i32 = 0;
var b: i32 = 0;
fn fn1(p1: i32, p2: ptr d_info) -> void {
    unsafe {
        (*p2).num_comps = (2 * p1);
        (*p2).num_subs = p1;
        (*p2).next_comp = p1;
        (*p2).is_conversion = 0;
    }
}
fn fn2() -> void {
    var c: i32 = 0;
    var d: d_info = d_info { comps: null, next_comp: 0, num_comps: 0, subs: null, num_subs: 0, is_conversion: 0 };
    unsafe {
        b = 0;
    }
    var ap: ptr i32 = null;
    unsafe {
        ap = ((&a) as ptr i32);
    }
    c = fn3(ap);
    fn1(c, ((&d) as ptr d_info));
    var ebuf: demangle_component = demangle_component { typ: demangle_component_type.DEMANGLE_COMPONENT_THROW_SPEC, inner: demangle_component_inner { left: null, right: null } };
    var fbuf: ptr demangle_component = null;
    d.comps = ((&ebuf) as ptr demangle_component);
    unsafe {
        d.subs = (((&fbuf) as ptr ptr demangle_component) as ptr demangle_component);
    }
    fn4(((&d) as ptr d_info), 1);
}
