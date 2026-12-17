// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920410-2.c
// tags: portable c89
// c-note: The two empty for loops in the while(1) body are kept; the
// c-note: second loop counter is renamed j2 (a second for(var j) in
// c-note: one block is a redeclaration in SafeC).
fn joe() -> void {
    while (true) {
        for (var j: i32 = 0; j < 4; j += 1) {
        }
        for (var j2: i32 = 0; j2 < 4; j2 += 1) {
        }
    }
}
