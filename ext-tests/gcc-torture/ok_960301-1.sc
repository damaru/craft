// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960301-1.c
// tags: portable c89 needs-libc
// c-note: the 4-bit bit-field field becomes a plain c_uint field
// c-note: masked to 4 bits on assignment; the anonymous 12-bit
// c-note: padding field is dropped. No sizeof or byte reads test
// c-note: the layout. Struct tag foo and variable foo share one
// c-note: namespace in SafeC, so they become foo_s and foo_f.
// c-note: Global accesses are inside unsafe.
struct foo_s { field: c_uint }
var foo_f: foo_s = foo_s { field: 0 };
var oldfoo: c_uint = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn bar(k: c_uint) -> i32 {
    unsafe {
        oldfoo = foo_f.field;
        foo_f.field = k & (15 as c_uint);
    }
    if (k != (0 as c_uint)) {
        return 1;
    }
    return 2;
}
fn main() -> i32 {
    if (bar((1 as c_uint)) != 1) {
        abort();
    }
    exit(0);
    return 0;
}
