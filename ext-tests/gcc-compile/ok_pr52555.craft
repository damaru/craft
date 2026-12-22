// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52555.c
// tags: portable c89 gcc-ext needs-libc needs-cpp
// c-note: __builtin_ceilf is rewritten as an extern "C" ceilf
// c-note: declaration (incidental builtin). The function named test
// c-note: is renamed tst (reserved name). The optimize attribute and
// c-note: the dg -ffast-math option are dropped.
var farg: f32 = 0.0;
var val: c_uint = 0;
extern "C" {
    fn ceilf(x: f32) -> f32;
}
fn tst() -> void {
    unsafe {
        val = ceilf(farg) as c_uint;
    }
}
