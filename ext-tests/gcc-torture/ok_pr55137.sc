// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr55137.c
// tags: portable c89 needs-libc needs-cpp
// c-note: __INT_MAX__ is the i32 literal 2147483647; it is routed
// c-note: through an i32 local before conversion to c_uint. The
// c-note: relational results of foo become explicit 0/1 i32 locals,
// c-note: and the two main conditions are sequenced into locals.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_uint) -> i32 {
    var v: c_uint = x + (1 as c_uint);
    var vi: i32 = (v as i32) + 1;
    if (vi < (x as i32)) {
        return 1;
    }
    return 0;
}
fn bar_fn(x: c_uint) -> i32 {
    return ((x + (1 as c_uint)) as i32) + 1;
}
fn baz(x: c_uint) -> c_uint {
    return x + (1 as c_uint);
}
fn main() -> i32 {
    var maxv: c_uint = (2147483647 as i32) as c_uint;
    var fv: i32 = foo(maxv);
    var bv: i32 = bar_fn(maxv);
    var br: i32 = if (bv < 2147483647) { 1 } else { 0 };
    var zv: c_uint = baz(maxv);
    var zr: i32 = if (((zv as i32) + 1) < 2147483647) { 1 } else { 0 };
    if (fv != br || fv != zr) {
        abort();
    }
    return 0;
}
