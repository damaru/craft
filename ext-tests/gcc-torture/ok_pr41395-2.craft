// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr41395-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: like pr41395-1: u.vec is declared [1] but C accesses
// c-note: u.vec[16]; accesses go through a ptr c_short to
// c-note: u.vec[0] with pointer arithmetic. The anonymous union
// c-note: and inner struct a are named (the a member is unused).
// c-note: malloc comes from cinclude stdlib.h; sizeof type-checks
// c-note: and is kept; __attribute__((noinline)) is dropped.
// c-note: Union/pointer accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
use libc = cinclude("stdlib.h");
struct VecA_s {
    i: i32,
    j: i32,
    k: i32
}
union VecU_u {
    vec: [1]c_short,
    a: VecA_s
}
struct VEC_char_base {
    num: c_uint,
    alloc: c_uint,
    u: VecU_u
}
fn foo(p: ptr VEC_char_base, i: i32) -> c_short {
    var pp: ptr VEC_char_base = p;
    var r: c_short = 0;
    unsafe {
        var base: ptr c_short = (&(*pp).u.vec[0]) as ptr c_short;
        base[i] = 0 as c_short;
        var q: ptr c_short = base + (16 as usize);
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
    if (foo(p, 16) != (1 as c_short)) {
        abort();
    }
    return 0;
}
