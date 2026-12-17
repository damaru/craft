// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930513-1.c
// tags: portable c89 needs-cpp
// c-note: the #if else branch is taken (__INT_MAX__ is not below
// c-note: 2147483647 on this target). The bit-fields are widened
// c-note: to plain i32 fields (only post-increment and comparison
// c-note: with 0 are observed); f2++ == 0 is sequenced as
// c-note: save, increment, compare inside unsafe.
struct s {
    f1: i32,
    f2: i32
}
fn f(x: ptr s) -> i32 {
    unsafe {
        var old: i32 = (*x).f2;
        (*x).f2 = old + 1;
        return (old == 0) as i32;
    }
}
