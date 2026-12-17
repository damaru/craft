// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010605-3.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: the __ia64__ branch (register asm variables and inline asm) is
// c-note: dropped as not taken on this target; the rest is translated.
struct A {
    buf: [100]c_ulong,
}
fn foo(x: ptr c_uint) -> i32 {
    var a: c_uint = 0;
    if (x == null) {
        return -22;
    }
    return 0;
}