// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43636.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_stpcpy is rewritten as a plain stpcpy extern
// c-note: declaration (incidental builtin). The extern char*[] tables
// c-note: a and b are defined here as one-element var globals.
extern "C" {
    fn stpcpy(dest: ptr c_char, src: ptr const c_char) -> ptr c_char;
}
var a_arr: [1]c_char = [0];
var b_arr: [1]ptr c_char = [null];
fn foo(var x: ptr c_char, y: i32) -> ptr c_char {
    unsafe {
        var ch: c_char = a_arr[y as usize];
        var s: ptr c_char = b_arr[ch as usize];
        x = stpcpy(x, s as ptr const c_char);
    }
    return x;
}
