// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr45771.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memcmp is rewritten as a plain memcmp extern
// c-note: declaration (incidental builtin; cinclude string.h has no
// c-note: memcmp). data is a const array; its address is taken to a
// c-note: ptr const void inside unsafe.
extern "C" {
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
const data: [2048]i32 = [0, ..];
fn foo(ptr_arg: ptr void) -> void {
    var dp: ptr const void = null;
    var pp: ptr const void = null;
    unsafe {
        dp = (&data[0 as usize]) as ptr const void;
        pp = ptr_arg as ptr const void;
    }
    memcmp(dp, pp, 1);
}
