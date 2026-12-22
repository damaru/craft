// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920808-1.c
// tags: portable c89 gcc-ext
// c-note: K&R definition normalised; implicit-int return becomes void.
// c-note: the GNU statement expressions ({;}) in the for header and
// c-note: body are empty and dropped; the comma before i++ is
// c-note: sequenced away. g is an implicit declaration in C and becomes
// c-note: an extern "C" declaration here.
extern "C" {
    fn g() -> i32;
}
fn f(var i: i32) -> void {
    for (i = 1; i <= 2; i += 1) {
        g();
    }
}
