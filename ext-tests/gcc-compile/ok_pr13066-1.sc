// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr13066-1.c
// tags: portable c89
// c-note: The mixed int/pointer predicate is evaluated inside unsafe
// c-note: (all four operands are var globals); the bool inequality
// c-note: spells C's != on the two sub-results.
var g: ptr void = null;
var c: ptr void = null;
var a: i32 = 0;
var b: i32 = 0;
fn f() -> i32 {
    unsafe {
        if (((0 == a) != ((b != 0) || (g == c)))) {
            return 1;
        }
    }
    return 0;
}
