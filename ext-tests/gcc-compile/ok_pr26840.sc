// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr26840.c
// tags: portable c89
// c-note: the function-local extern struct s t is a defined
// c-note: file-scope var t (TI-43); it is borrowed inside unsafe.
// c-note: the void * rr to struct s * assignment is cast inside
// c-note: unsafe, as are the field accesses through r and g.
struct s {
    field1: c_uchar,
    field2: i32
}
var t: s = s { field1: 0, field2: 0 };
extern "C" {
    fn f1(rr: ptr ptr void) -> i32;
    fn f2(g: ptr void) -> void;
}
fn get_globals() -> ptr s {
    var r: ptr s = null;
    var rr: ptr void = null;
    if (f1((&rr) as ptr ptr void) != 0) {
        return null;
    }
    unsafe {
        r = rr as ptr s;
    }
    if (r == null) {
        unsafe {
            r = (&t) as ptr s;
        }
    }
    unsafe {
        (*r).field1 = (1 as c_uchar);
    }
    return r;
}
fn atexit_common(dso: ptr const void) -> void {
    var g: ptr s = get_globals();
    if (g == null) {
        return;
    }
    var gv: ptr void = null;
    var has: bool = false;
    unsafe {
        gv = g as ptr void;
        has = (*g).field1 != (0 as c_uchar);
    }
    if (has) {
        unsafe {
            (*g).field2 = 0;
        }
        f2(gv);
    } else {
        f2(gv);
    }
}
