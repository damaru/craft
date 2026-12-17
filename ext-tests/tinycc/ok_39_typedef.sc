// source: refs/tinycc/tests/tests2/39_typedef.c
// tags: portable c89 needs-libc
// run: 1
// run: 12,34
// run: 12,34
// run: 1 2 3 
// run: 1 2 3 4 
// run: 12
// run: 16
// run: 1 2 3 4 5 6 7 
// run: 1 2 3 4 5 6 7 
// c-note: compound literals (t){1,2,3} become local arrays; pointer steps
// c-note: are sequenced inside unsafe. typeof(tints) is the unsized int[];
// c-note: concretised to [3]i32/[4]i32 for the sized initialisations.
// c-note: sizeof of a compound literal is sizeof of the array type.
// c-note: typedef-only extern declarations (ca/cb/b/func types) are
// c-note: dropped: they declare no definitions used by main.
use io = cinclude("stdio.h");

struct FunStruct { i: i32, j: i32 }
fn func(i: i32) -> i32 { return i + 1; }
fn set_anon_super() -> i32 { return 42; }
fn main() -> i32 {
    var a: i32 = 1;
    io.printf("%d\n", a);
    var b: FunStruct = FunStruct { i: 0, j: 0 };
    b.i = 12;
    b.j = 34;
    io.printf("%d,%d\n", b.i, b.j);
    var c: ptr FunStruct = null;
    c = (&b) as ptr FunStruct;
    unsafe {
        io.printf("%d,%d\n", (*c).i, (*c).j);
    }
    var i: i32 = 0;
    var p: ptr i32 = null;
    var arr3: [3]i32 = [1, 2, 3];
    var arr4: [4]i32 = [1, 2, 3, 4];
    p = (&arr3[0]) as ptr i32;
    for (i = 0; i < 3; i += 1) {
        unsafe {
            io.printf("%d ", *p);
            p = p + 1;
        }
    }
    io.printf("\n");
    p = (&arr4[0]) as ptr i32;
    for (i = 0; i < 4; i += 1) {
        unsafe {
            io.printf("%d ", *p);
            p = p + 1;
        }
    }
    io.printf("\n");
    io.printf("%d\n", sizeof([3]i32) as i32);
    io.printf("%d\n", sizeof([4]i32) as i32);
    var t3: [3]i32 = [1, 2, 3];
    var t4: [4]i32 = [4, 5, 6, 7];
    p = (&t3[0]) as ptr i32;
    for (i = 0; i < 3; i += 1) {
        unsafe {
            io.printf("%d ", *p);
            p = p + 1;
        }
    }
    p = (&t4[0]) as ptr i32;
    for (i = 0; i < 4; i += 1) {
        unsafe {
            io.printf("%d ", *p);
            p = p + 1;
        }
    }
    io.printf("\n");
    var t5: [3]i32 = [1, 2, 3];
    var t6: [4]i32 = [4, 5, 6, 7];
    p = (&t5[0]) as ptr i32;
    for (i = 0; i < 3; i += 1) {
        unsafe {
            io.printf("%d ", *p);
            p = p + 1;
        }
    }
    p = (&t6[0]) as ptr i32;
    for (i = 0; i < 4; i += 1) {
        unsafe {
            io.printf("%d ", *p);
            p = p + 1;
        }
    }
    io.printf("\n");
    return 0;
}
