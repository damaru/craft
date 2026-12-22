// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920615-1.c
// tags: portable c99
// c-note: designated initialisers [0]=5 and [10]=12 are sequenced:
// c-note: the array is zero-filled and element 10 is then stored.
fn f() -> void {
    var x: [20]i32 = [5, ..];
    x[10] = 12;
}
