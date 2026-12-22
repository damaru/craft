// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/or.c
// tags: portable c89
// c-note: K&R definition normalised; the 0xffff0101 mask is
// c-note: carried in a typed u64 local (a literal above i32 max
// c-note: is rejected even with a cast, E313) and cast to i32.
fn foo(a: i32) -> i32 {
    var m: u64 = 4294902017;
    return a | (m as i32);
}
