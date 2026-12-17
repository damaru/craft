// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-22.c
// tags: portable c89 gcc-ext
// c-note: The GNU empty initializer int y[]={} becomes a zero-length
// c-note: array with an empty initializer list.
fn x() -> void {
    var y: [0]i32 = [];
}
