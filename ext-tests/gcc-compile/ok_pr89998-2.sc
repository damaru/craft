// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr89998-2.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: the dg -fno-printf-return-value option is dropped;
// c-note: the included pr89998-1.c content is inlined here.
// c-note: sprintf/snprintf keep the C declarations (unsigned
// c-note: int return) as foreign variadic functions; their
// c-note: results convert to i32 for the C int return values.
// c-note: The const char *t string becomes a named str const
// c-note: whose raw_ptr is taken inside unsafe.
extern "C" {
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_uint;
    fn snprintf(s: ptr c_char, len: usize, fmt: ptr const c_char, ...) -> c_uint;
}
const bar_s: str = "bar";
fn f1(s: ptr c_char) -> i32 {
    return sprintf(s, "foo") as i32;
}
fn f2(s: ptr c_char) -> i32 {
    return sprintf(s, "%d", 123) as i32;
}
fn f3(p: ptr i32, s: ptr c_char) -> i32 {
    var t: ptr const c_char = null;
    unsafe {
        t = raw_ptr(bar_s) as ptr const c_char;
    }
    return sprintf(s, "%s", t) as i32;
}
fn f4(s: ptr c_char) -> i32 {
    return snprintf(s, 8, "foo") as i32;
}
fn f5(s: ptr c_char) -> i32 {
    return snprintf(s, 8, "%d", 123) as i32;
}
fn f6(p: ptr i32, s: ptr c_char) -> i32 {
    var t: ptr const c_char = null;
    unsafe {
        t = raw_ptr(bar_s) as ptr const c_char;
    }
    return snprintf(s, 8, "%s", t) as i32;
}
