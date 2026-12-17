// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040824-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_prefetch rewritten as the plain pointer arithmetic
// c-note: it wraps (x + 0x8000), computed and discarded; prefetch has
// c-note: no semantic effect to preserve.
fn foo(x: ptr c_char) -> void {
    var t: ptr c_char = null;
    unsafe {
        t = x + 32768;
    }
    var u: i32 = 0;
    unsafe {
        u = (t as usize) as i32;
    }
}
