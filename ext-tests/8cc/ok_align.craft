// source: refs/8cc/test/align.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. offsetof is computed from field addresses of a
// c-note: probe variable (usize address difference inside unsafe);
// c-note: _Alignas(4)/(int) on a member becomes a pragma(align(4))
// c-note: c_char alias, alignas(0) a plain c_char. __alignof_is_defined
// c-note: is the constant 1. The __8cc__ long double checks are written
// c-note: against f64 (long double maps to f64). The test_constexpr
// c-note: length alignof(int) is written as the literal 4.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
pragma(align(4)) type AlChar4 = c_char;
struct Al1 { x: c_char, y: c_char }
struct Al2 { x: c_char, y: AlChar4 }
struct AlEmpty { }
struct AlS { a: c_char, b: i32 }
fn test_alignas() -> void {
    var p1: Al1 = Al1 { x: 0 as c_char, y: 0 as c_char };
    var o1: usize = 0;
    unsafe {
        o1 = (((&p1.y) as ptr u8) as usize) - (((&p1) as ptr u8) as usize);
    }
    if (((o1) as usize) != ((1) as usize)) { abort(); };
    var p2: Al2 = Al2 { x: 0 as c_char, y: 0 as AlChar4 };
    var o2: usize = 0;
    unsafe {
        o2 = (((&p2.y) as ptr u8) as usize) - (((&p2) as ptr u8) as usize);
    }
    if (((o2) as usize) != ((4) as usize)) { abort(); };
    if (((o2) as usize) != ((4) as usize)) { abort(); };
    var p3: Al1 = Al1 { x: 0 as c_char, y: 0 as c_char };
    var o3: usize = 0;
    unsafe {
        o3 = (((&p3.y) as ptr u8) as usize) - (((&p3) as ptr u8) as usize);
    }
    if (((o3) as usize) != ((1) as usize)) { abort(); };
}
fn test_alignof() -> void {
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((alignof(c_char)) as usize) != ((1) as usize)) { abort(); };
    if (((alignof(c_char)) as usize) != ((1) as usize)) { abort(); };
    if (((alignof(c_char)) as usize) != ((1) as usize)) { abort(); };
    if (((alignof(c_short)) as usize) != ((2) as usize)) { abort(); };
    if (((alignof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((alignof(f64)) as usize) != ((8) as usize)) { abort(); };
    if (((alignof([10]c_char)) as usize) != ((1) as usize)) { abort(); };
    if (((alignof([10]f64)) as usize) != ((8) as usize)) { abort(); };
    if (((alignof(AlEmpty)) as usize) != ((1) as usize)) { abort(); };
    if (((alignof(AlS)) as usize) != ((4) as usize)) { abort(); };
    if (((alignof(f64)) as usize) != ((8) as usize)) { abort(); };
    if (((alignof(f64)) as usize) != ((8) as usize)) { abort(); };
    var az: usize = alignof(c_char) - (2 as usize);
    if (((az > (0 as usize)) as i32) != ((1) as i32)) { abort(); };
}
fn test_constexpr() -> void {
    var a: [4]c_char = [0, 0, 0, 0];
    if (((sizeof(typeof(a))) as usize) != ((4) as usize)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing alignment ... ");;
    test_alignas();
    test_alignof();
    test_constexpr();
}
