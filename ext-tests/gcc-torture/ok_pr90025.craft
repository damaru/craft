// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr90025.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; __builtin_bswap32 is rewritten with byte
// c-note: shifts; the ((uint32 *) s)[2] store is a ptr c_uint cast
// c-note: and index assignment inside unsafe; "foobar"[i] becomes
// c-note: the foobar_arr array.
extern "C" {
    fn abort() -> void;
}
const foobar_arr: [6]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 'b' as c_char, 'a' as c_char, 'r' as c_char];
fn bar(p: ptr c_char) -> void {
    var pp: ptr c_char = p;
    var i: i32 = 0;
    while (i < 6) {
        var ch: c_char = 0;
        unsafe {
            ch = pp[i];
        }
        if (ch != foobar_arr[i]) {
            abort();
        }
        i += 1;
    }
    while (i < 32) {
        var ch2: c_char = 0;
        unsafe {
            ch2 = pp[i];
        }
        if (ch2 != (0 as c_char)) {
            abort();
        }
        i += 1;
    }
}
fn foo(x: c_uint) -> void {
    var s: [32]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 'b' as c_char, 'a' as c_char, 'r' as c_char, 0, ..];
    var swapped: c_uint = (((x & (255 as c_uint)) << 24) | ((((x >> 8) & (255 as c_uint)) << 16)) | ((((x >> 16) & (255 as c_uint)) << 8)) | (x >> 24));
    var sp: ptr c_uint = null;
    unsafe {
        sp = (&s[0]) as ptr c_uint;
        sp[2] = swapped;
    }
    bar((&s[0]) as ptr c_char);
}
fn main() -> i32 {
    foo(0 as c_uint);
    return 0;
}
