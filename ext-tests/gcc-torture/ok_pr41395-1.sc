// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr41395-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: vec is declared [1] but C accesses vec[8] past it into
// c-note: the malloc(...+256) slack; in SafeC the accesses go
// c-note: through a ptr c_short to vec[0] with pointer arithmetic
// c-note: (declared [1] cannot be indexed at 8). malloc comes from
// c-note: cinclude stdlib.h; sizeof(VEC) type-checks and is kept;
// c-note: __attribute__((noinline)) is dropped. Accesses in unsafe.
extern "C" {
    fn abort() -> void;
}
use libc = cinclude("stdlib.h");
struct VEC_char_base {
    num: c_uint,
    alloc: c_uint,
    vec: [1]c_short
}
fn foo(p: ptr VEC_char_base, i: i32) -> c_short {
    var pp: ptr VEC_char_base = p;
    var r: c_short = 0;
    unsafe {
        var base: ptr c_short = (&(*pp).vec[0]) as ptr c_short;
        base[i] = 0 as c_short;
        var q: ptr c_short = base + (8 as usize);
        *q = 1 as c_short;
        r = base[i];
    }
    return r;
}
fn main() -> i32 {
    var p: ptr VEC_char_base = null;
    unsafe {
        p = libc.malloc(sizeof(VEC_char_base) + (256 as usize)) as ptr VEC_char_base;
    }
    if (foo(p, 8) != (1 as c_short)) {
        abort();
    }
    return 0;
}
