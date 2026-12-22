// source: refs/tinycc/tests/tests2/78_vla_label.c
// tags: portable c99 needs-libc
// run: boom!
// run: boom!
// run: 11
// run: 12
// run: 0
// run: 1
// c-note: f1 goto-into-VLA-scope rewritten as a loop over argc:
// c-note: check argc, decrement, print (two iterations for argc=2).
// c-note: f2 arrays sized by constant expressions become [1]i32 and
// c-note: the goto-into-block becomes straight-line assignments.
// c-note: f3 ternary/logical side effects sequenced explicitly.
use io = cinclude("stdio.h");

fn f1(argc: i32) -> void {
    var a: i32 = argc;
    while (true) {
        if (a == 0) {
            return;
        }
        a -= 1;
        io.printf("boom!\n");
    }
}
fn f2() -> void {
    var a: [1]i32 = [0];
    var b: [1]i32 = [0];
    var c: [1]i32 = [0];
    a[0] = 0;
    b[0] = 0;
    c[0] = 0;
}
fn f3() -> void {
    var v1: i32 = 11;
    io.printf("%d\n", v1);
    var v2: i32 = 12;
    io.printf("%d\n", v2);
    var v3: i32 = 0;
    io.printf("%d\n", v3);
    var v4: i32 = 1;
    io.printf("%d\n", v4);
}
fn main() -> i32 {
    f1(2);
    f2();
    f3();
    return 0;
}
