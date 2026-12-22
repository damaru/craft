// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990625-2.c
// tags: portable c89
fn broken030599(n: ptr i32) -> void {
    var x: i32 = 0;
    for (var i: i32 = 0; i < 32; i += 1) {
        x = 0;
        x += 1;
        if ((i & 4) != 0) {
            x += 1;
        }
        x += 1;
    }
}
