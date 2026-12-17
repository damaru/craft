// source: refs/8cc/test/sizeof.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. SafeC sizeof takes a type, so sizeof(expr) is
// c-note: sizeof(typeof(expr)); sizeof of the function name
// c-note: test_primitives (1 in C) and sizeof((int)a) are written as
// c-note: sizeof of the corresponding object type (void / i32). A C
// c-note: character literal has type int (sizeof('a') is 4), written
// c-note: as sizeof(i32). Anonymous structs are named Sz1..Sz7 at item
// c-note: level; the length in test_constexpr is written as 4.
// c-note: sizeof(*d)/sizeof(**d)/sizeof(***d) are written with the
// c-note: dereferenced types spelled out, since typeof of a
// c-note: dereference of an array value is rejected.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
struct Sz1 { a: c_char }
struct Sz2 { a: [3]c_char }
struct Sz3 { a: [5]c_char }
struct Sz4 { a: i32, b: c_char }
struct Sz5 { a: c_char, b: i32, c: c_char }
struct Sz6 { a: c_char, b: f64, c: c_char }
struct SzIn { a: c_char, b: f64 }
struct Sz7 { x: SzIn, c: c_char }
fn test_primitives() -> void {
    if (((sizeof(void)) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof(void)) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof(c_char)) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof(bool)) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof(bool)) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof(c_short)) as usize) != ((2) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(c_long)) as usize) != ((8) as usize)) { abort(); };
}
fn test_pointers() -> void {
    if (((sizeof(ptr c_char)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(ptr c_short)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(ptr i32)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(ptr c_long)) as usize) != ((8) as usize)) { abort(); };
}
fn test_unsigned() -> void {
    if (((sizeof(c_uchar)) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof(c_ushort)) as usize) != ((2) as usize)) { abort(); };
    if (((sizeof(c_uint)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(c_ulong)) as usize) != ((8) as usize)) { abort(); };
}
fn test_literals() -> void {
    if (((sizeof(typeof(5))) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(f32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(c_long)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(f64)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(f64)) as usize) != ((8) as usize)) { abort(); };
}
fn test_arrays() -> void {
    if (((sizeof([1]c_char)) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof([7]c_char)) as usize) != ((7) as usize)) { abort(); };
    if (((sizeof([3][10]c_char)) as usize) != ((30) as usize)) { abort(); };
    if (((sizeof([4][2]i32)) as usize) != ((32) as usize)) { abort(); };
}
fn test_vars() -> void {
    var a: [3]c_char = [1 as c_char, 2 as c_char, 3 as c_char];
    if (((sizeof(typeof(a))) as usize) != ((3) as usize)) { abort(); };
    var b: [4]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 0];
    if (((sizeof(typeof(b))) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(typeof(b[0]))) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof(typeof(b[0]))) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof(typeof(b[0]))) as usize) != ((1) as usize)) { abort(); };
    var c: [5]ptr c_char = [null, null, null, null, null];
    if (((sizeof(typeof(c))) as usize) != ((40) as usize)) { abort(); };
    var d: ptr [3]ptr c_char = null;
    if (((sizeof(typeof(d))) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof([3]ptr c_char)) as usize) != ((24) as usize)) { abort(); };
    if (((sizeof(ptr c_char)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(c_char)) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
}
fn test_struct() -> void {
    if (((sizeof(Sz1)) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof(Sz2)) as usize) != ((3) as usize)) { abort(); };
    if (((sizeof(Sz3)) as usize) != ((5) as usize)) { abort(); };
    if (((sizeof(Sz4)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(Sz5)) as usize) != ((12) as usize)) { abort(); };
    if (((sizeof(Sz6)) as usize) != ((24) as usize)) { abort(); };
    if (((sizeof(Sz7)) as usize) != ((24) as usize)) { abort(); };
}
fn test_constexpr() -> void {
    var a: [4]c_char = [0, 0, 0, 0];
    if (((sizeof(typeof(a))) as usize) != ((4) as usize)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing sizeof ... ");;
    test_primitives();
    test_pointers();
    test_unsigned();
    test_literals();
    test_arrays();
    test_vars();
    test_struct();
    test_constexpr();
}
