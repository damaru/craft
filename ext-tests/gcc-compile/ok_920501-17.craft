// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-17.c
// tags: portable c89
// c-note: The static const char x[] becomes a local str var; the
// c-note: local named x (shadowing the function) is renamed xs. Its
// c-note: terminating NUL (xs[1]) is stored into y[0] as c_char.
fn x() -> void {
    var xs: str = "x";
    var y: [2]c_char = [0, ..];
    y[0] = xs[1] as c_char;
}
