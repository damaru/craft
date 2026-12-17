// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021204-1.c
// tags: portable c89 needs-libc
// c-note: string literal kept in a c_char array; ternary evaluated with
// c-note: if/else; char pointer subtraction computed as a usize difference;
// c-note: global z read and pointer arithmetic are inside unsafe.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
var z: i32 = 0;
fn foo(x: i32) -> void {
    if (x != 1) {
        abort();
    }
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var lit: [5]c_char = ['t' as c_char, 'e' as c_char, 's' as c_char, 't' as c_char, 0 as c_char];
    var a: ptr c_char = (&lit[0]) as ptr c_char;
    var b: ptr c_char = null;
    var arg: i32 = 0;
    unsafe {
        b = a + 2;
        if (z > 0) {
            arg = ((b as usize) - (a as usize)) as i32;
        } else {
            arg = (((b as usize) - (a as usize)) as i32) - 1;
        }
    }
    foo(arg);
    exit(0);
    return 0;
}
