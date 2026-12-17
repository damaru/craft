// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr82913.c
// tags: portable c89
// c-note: foo falls off the end of an int function; a return 0 is added.
// c-note: a != b widens a to c_ulong (the C usual conversion).
var a: c_uint = 0;
var b: c_ulong = 0;
fn foo() -> i32 {
    unsafe {
        a = a + (1 as c_uint);
        b = 0 as c_ulong;
    }
    return 0;
}
fn bar(x: i32) -> c_ulong {
    unsafe {
        if ((foo() == 0) || (a == (0 as c_uint))) {
            var c: i32 = 0;
            if ((a as c_ulong) != b) {
                c = 1;
            }
            if (c != x) {
                return a as c_ulong;
            }
        }
    }
    return 0 as c_ulong;
}
