// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr53084.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) annotation is dropped.
// c-note: the static const char *const foo[] = {"foo" + 1} becomes a
// c-note: local "oo" char array whose first element is passed; pointer
// c-note: indexing in bar is inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn bar_fn(p: ptr const c_char) -> void {
    unsafe {
        if (p[0] != ('o' as c_char) || p[1] != ('o' as c_char) || p[2] != (0 as c_char)) {
            abort();
        }
    }
}
fn main() -> i32 {
    var oo: [3]c_char = ['o' as c_char, 'o' as c_char, 0 as c_char];
    var fooarr: [1]ptr const c_char = [(&oo[0]) as ptr const c_char];
    bar_fn(fooarr[0]);
    return 0;
}
