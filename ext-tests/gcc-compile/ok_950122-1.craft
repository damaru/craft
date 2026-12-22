// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950122-1.c
// tags: portable c89
// c-note: j is a var parameter because the body assigns to it;
// c-note: return j *= i is sequenced as the truncating store then a
// c-note: widening return of the stored c_ushort value.
fn foo(i: i32, var j: c_ushort) -> i32 {
    j = ((j as i32) * i) as c_ushort;
    return j as i32;
}
