// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-12.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: dg lines (assemble, stack-size 9999*4 hint) dropped except
// c-note: that the large local arrays are materialised as written
// c-note: (994/999/9999/9949 elements, zero-filled). Parameters named
// c-note: x (colliding with fn x) are renamed xp.
fn x(xp: i32) -> i32 {
    return 3 + xp;
}
fn a(xp: i32) -> i32 {
    var y: [994]i32 = [0, ..];
    return 3 + xp;
}
fn b(xp: i32) -> i32 {
    var y: [999]i32 = [0, ..];
    return 2 * (xp + 3);
}
fn A(xp: i32) -> i32 {
    var y: [9999]i32 = [0, ..];
    return 2 * (xp + 3);
}
fn B(xp: i32) -> i32 {
    var y: [9949]i32 = [0, ..];
    return 3 + xp;
}
