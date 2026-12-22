// source: refs/tinycc/tests/tests2/130_large_argument.c
// tags: portable c89 needs-libc
// run: 1 2
// run: 3 4 5
// run: 13 12 11 10 9 8 7 6 5 4 3 2 1
// c-note: Sparse designated initializers ([200] = 1) cannot be
// c-note: spelled as array literals, so the globals are zero-filled
// c-note: and set in main inside unsafe (with copies made there for
// c-note: the var-global reads). Param in is renamed inp (reserved).
use io = cinclude("stdio.h");
struct large1 { a: [768]i32 }
struct large2 { a: [1920]i32 }
fn pass_large_struct1(inp: large1) -> void {
    io.printf("%d %d\n", inp.a[200], inp.a[767]);
}
fn pass_large_struct2(inp: large2) -> void {
    io.printf("%d %d %d\n", inp.a[200], inp.a[1023], inp.a[1919]);
}
fn pass_many_args(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: i32, j: i32, k: i32, l: i32, m: i32) -> void {
    io.printf("%d %d %d %d %d %d %d %d %d %d %d %d %d\n", a, b, c, d, e, f, g, h, i, j, k, l, m);
}
var l1: large1 = large1 { a: [0, ..] };
var l2: large2 = large2 { a: [0, ..] };
fn main() -> i32 {
    unsafe {
        l1.a[200] = 1;
        l1.a[767] = 2;
        l2.a[200] = 3;
        l2.a[1023] = 4;
        l2.a[1919] = 5;
        var t1: large1 = l1;
        var t2: large2 = l2;
        pass_large_struct1(t1);
        pass_large_struct2(t2);
    }
    pass_many_args(13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1);
    return 0;
}
