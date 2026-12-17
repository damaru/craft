// source: refs/8cc/test/typeof.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: test.h expect/expect_string macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as the
// c-note: printf of the same Testing text. typeof(int) is written as
// c-note: typeof(5) (SafeC typeof takes an expression); typeof(a) for
// c-note: the char array is spelled with the array variable itself.
// c-note: typeof(typeof(char *)[4]) is written as the explicit array
// c-note: type [4]ptr c_char. char a[] = "abc" is a [4]c_char.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
fn test_basic() -> void {
    var a: typeof(5) = 5;
    if (((a) as i32) != ((5) as i32)) { abort(); };
    var b: typeof(a) = 6;
    if (((b) as i32) != ((6) as i32)) { abort(); };
}
fn test_array() -> void {
    var a: [4]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 0];
    var b: typeof(a) = ['d' as c_char, 'e' as c_char, 0, 0];
    unsafe { if (cs.strcmp(((&b[0]) as ptr const c_char), ("de")) != 0 as c_int) { abort(); } };
    if (((sizeof(typeof(b))) as usize) != ((4) as usize)) { abort(); };
    var y: [4]ptr c_char = [null, null, null, null];
    if (((sizeof(typeof(y)) / sizeof(typeof(y[0]))) as usize) != ((4) as usize)) { abort(); };
    var z: typeof(a[0]) = 'z' as c_char;
    if (((z) as i32) != (('z' as i32) as i32)) { abort(); };
}
fn test_alt() -> void {
    var a: typeof(5) = 10;
    if (((a) as i32) != ((10) as i32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing typeof ... ");;
    test_basic();
    test_array();
    test_alt();
}
