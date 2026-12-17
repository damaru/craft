// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/bzero.c
// tags: portable c89 needs-libc gcc-ext
// c-note: builtins/lib helper translated standalone (no main); the extern
// c-note: int inside_main becomes a zero-initialised var global (SafeC has
// c-note: no extern globals), read inside unsafe. #ifdef __OPTIMIZE__ kept
// c-note: unconditionally; the noinline attribute is dropped. The loop runs
// c-note: on a local c_char pointer copied from the void* parameter.

extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn bzero(s: ptr void, var n: usize) -> void {
    var p: ptr c_char = null;
    unsafe {
        p = s as ptr c_char;
    }
    while n > (0 as usize) {
        n -= 1;
        unsafe {
            *p = 0 as c_char;
            p = p + 1;
        }
    }
    unsafe {
        if (inside_main != 0) {
            abort();
        }
    }
}
