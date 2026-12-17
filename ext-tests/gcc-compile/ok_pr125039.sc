// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr125039.c
// tags: portable c89
// c-note: The self-initializers double b = b, c = c (uninitialised in
// c-note: C) become 0.0; the ternary b == c ? b : c is sequenced.
fn foo() -> void {
    var b: f64 = 0.0;
    var c: f64 = 0.0;
    if (c != 0.0) {
        c = -c;
    }
    var d: f64 = 0.0;
    if (b == c) {
        d = b;
    } else {
        d = c;
    }
    if (c != d) {
        foo();
    }
}
