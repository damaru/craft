// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr88693.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; __builtin_strlen/memset/memcpy become the
// cinclude string.h functions called inside unsafe (sizeof(b) and
// c-note: sizeof(u) are the literals 100 and 9); the static u arrays
// c-note: become file-scope const arrays ubar/ubaz.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
const ubar: [9]c_uchar = ['a' as c_uchar, 'b' as c_uchar, 'c' as c_uchar, 'd' as c_uchar, 'e' as c_uchar, 'f' as c_uchar, 'g' as c_uchar, 'h' as c_uchar, 'i' as c_uchar];
const ubaz: [9]c_uchar = ['j' as c_uchar, 'k' as c_uchar, 'l' as c_uchar, 'm' as c_uchar, 'n' as c_uchar, 'o' as c_uchar, 'p' as c_uchar, 'q' as c_uchar, 'r' as c_uchar];
fn foo(p: ptr c_char) -> void {
    var pp: ptr c_char = p;
    unsafe {
        if (cs.strlen(pp as ptr const c_char) != 9) {
            abort();
        }
    }
}
fn quux(p: ptr c_char) -> void {
    var pp: ptr c_char = p;
    for (var i: i32 = 0; i < 100; i += 1) {
        var ch: c_char = 0;
        unsafe {
            ch = pp[i];
        }
        if (ch != ('x' as c_char)) {
            abort();
        }
    }
}
fn qux() -> void {
    var b: [100]c_char = [0, ..];
    unsafe {
        cs.memset((&b[0]) as ptr void, 'x' as c_int, 100 as usize);
    }
    quux((&b[0]) as ptr c_char);
}
fn bar() -> void {
    var b: [100]c_char = [0, ..];
    unsafe {
        cs.memcpy((&b[0]) as ptr void, (&ubar[0]) as ptr const void, 9 as usize);
    }
    b[9] = 0;
    foo((&b[0]) as ptr c_char);
}
fn baz() -> void {
    var b: [100]c_char = [0, ..];
    unsafe {
        cs.memcpy((&b[0]) as ptr void, (&ubaz[0]) as ptr const void, 9 as usize);
    }
    b[9] = 0;
    foo((&b[0]) as ptr c_char);
}
fn main() -> i32 {
    qux();
    bar();
    baz();
    return 0;
}
