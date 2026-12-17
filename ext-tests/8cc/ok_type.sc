// source: refs/8cc/test/type.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. The decl-only functions declare zero-initialised
// c-note: SafeC vars of the named C types (implicit int is i32, _Bool
// c-note: and bool are bool, long double is f64). Pointer declarators
// c-note: become ptr types as written. typedefs become type aliases
// c-note: (IntAlias, ArrAlias, StrType over TypedefTag); the char
// c-note: typedef x is inlined as c_char/i32 sizes. The shadowed
// c-note: block variables a and c (SafeC forbids shadowing) are
// c-note: renamed a2/c2. max_align_t under __8cc__ is f64-sized.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
type IntAlias = i32;
type ArrAlias = [3]i32;
struct TypedefTag { x: i32 }
type StrType = TypedefTag;
fn test_type() -> void {
    var a: c_char = 0 as c_char;
    var b: c_short = 0 as c_short;
    var c: i32 = 0;
    var d: c_long = 0 as c_long;
    var e: c_longlong = 0 as c_longlong;
    var f: c_short = 0 as c_short;
    var g: c_long = 0 as c_long;
    var h: c_longlong = 0 as c_longlong;
    var i: c_long = 0 as c_long;
    var j: f32 = 0.0 as f32;
    var k: f64 = 0.0;
    var l: f64 = 0.0;
    var m: bool = false;
    var n: bool = false;
}
fn test_signed() -> void {
    var a: c_schar = 0 as c_schar;
    var b: c_short = 0 as c_short;
    var c: i32 = 0;
    var d: c_long = 0 as c_long;
    var e: c_longlong = 0 as c_longlong;
    var f: c_short = 0 as c_short;
    var g: c_long = 0 as c_long;
    var h: c_longlong = 0 as c_longlong;
}
fn test_unsigned() -> void {
    var a: c_uchar = 0 as c_uchar;
    var b: c_ushort = 0 as c_ushort;
    var c: c_uint = 0 as c_uint;
    var d: c_ulong = 0 as c_ulong;
    var e: c_ulonglong = 0 as c_ulonglong;
    var f: c_ushort = 0 as c_ushort;
    var g: c_ulong = 0 as c_ulong;
    var h: c_ulonglong = 0 as c_ulonglong;
}
fn test_storage_class() -> void {
    var a: i32 = 0;
    var b: i32 = 0;
    var c: i32 = 0;
    var d: i32 = 0;
    var e: i32 = 0;
    var f: i32 = 0;
}
fn test_pointer() -> void {
    var a: ptr i32 = null;
    if (((sizeof(typeof(a))) as usize) != ((8) as usize)) { abort(); };
    var b: [5]ptr i32 = [null, null, null, null, null];
    if (((sizeof(typeof(b))) as usize) != ((40) as usize)) { abort(); };
    var c: ptr [5]i32 = null;
    if (((sizeof(typeof(c))) as usize) != ((8) as usize)) { abort(); };
}
fn test_unusual_order() -> void {
    var a: ptr const ptr const i32 = null;
}
fn test_typedef() -> void {
    var a: IntAlias = 5;
    if (((a) as i32) != ((5) as i32)) { abort(); };
    var b: ArrAlias = [1, 2, 3];
    if (((b[1]) as i32) != ((2) as i32)) { abort(); };
    var c: StrType = TypedefTag { x: 0 };
    c.x = 5;
    if (((c.x) as i32) != ((5) as i32)) { abort(); };
    {
        var x: i32 = 3;
        if (((x) as i32) != ((3) as i32)) { abort(); };
    }
    {
        var a2: i32 = sizeof(c_char) as i32;
        var x2: i32 = 5;
        var c2: i32 = sizeof(typeof(x2)) as i32;
        if (((a2) as i32) != ((1) as i32)) { abort(); };
        if (((x2) as i32) != ((5) as i32)) { abort(); };
        if (((c2) as i32) != ((4) as i32)) { abort(); };
    }
}
fn test_align() -> void {
    if (((sizeof(f64)) as usize) != ((8) as usize)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing type system ... ");;
    test_type();
    test_signed();
    test_unsigned();
    test_storage_class();
    test_pointer();
    test_unusual_order();
    test_typedef();
    test_align();
}
