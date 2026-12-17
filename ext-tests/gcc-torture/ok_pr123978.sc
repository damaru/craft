// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr123978.c
// tags: portable c89 needs-libc gcc-ext
// c-note: [[gnu::noipa]] is dropped; __builtin_memset becomes the extern
// c-note: "C" memset and __builtin_abort becomes abort. sizeof(unsigned)
// c-note: is folded to the literal 4 as the multiplier. Pointer field
// c-note: accesses are inside unsafe through a copied pointer parameter.
struct A { b: c_uint, c: c_uint, d: ptr c_uint }
extern "C" {
    fn abort() -> void;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
}
fn foo(a: ptr A) -> i32 {
    var ap: ptr A = a;
    unsafe {
        var n: usize = (4 as usize) * ((*ap).b as usize) * ((*ap).c as usize);
        memset((*ap).d as ptr void, 0, n);
    }
    return 0;
}
fn main() -> i32 {
    var av: A = A { b: 15, c: 15, d: null };
    var b: [256]c_uint = [85 as c_uint, ..];
    unsafe {
        av.d = (&b[0]) as ptr c_uint;
    }
    foo((&av) as ptr A);
    for (var i: i32 = 0; i < 225; i += 1) {
        if (b[i as usize] != 0) { abort(); }
    }
    return 0;
}
