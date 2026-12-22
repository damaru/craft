// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/900516-1.c
// tags: portable c89
// c-note: The K&R definition is normalised to a typed parameter (c
// c-note: is an implicit i32, the undeclared return type is i32). The
// c-note: ternary is sequenced with if/else; !x on a nonzero float is
// c-note: 0, written as an explicit test.
fn f(c: i32) -> i32 {
    var v: f64 = 0.0;
    if (c != 0) {
        v = 2.0;
    } else {
        v = 1.0;
    }
    if (v != 0.0) {
        return 0;
    }
    return 0;
}
