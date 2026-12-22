// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr64260.c
// tags: portable c89 needs-libc gcc-ext
// c-note: globals a/b are renamed ga/gb and accessed in unsafe;
// c-note: --t is sequenced before the test; the &= compound
// c-note: assignments are sequenced through the local pointer;
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 1;
var gb: i32 = 0;
fn foo_fn(p: c_char) -> void {
    var t: i32 = 0;
    unsafe {
        while (gb < 1) {
            var sp: ptr i32 = (&ga) as ptr i32;
            t -= 1;
            if (t != 0) {
                *sp = *sp & (p as i32);
            }
            *sp = *sp & 1;
            gb += 1;
        }
    }
}
fn main() -> i32 {
    foo_fn(0 as c_char);
    unsafe {
        if (ga != 0) {
            abort();
        }
    }
    return 0;
}
