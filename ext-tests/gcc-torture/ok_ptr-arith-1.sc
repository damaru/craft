// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ptr-arith-1.c
// tags: portable c89 needs-libc
// c-note: the string literal becomes a [13]c_char array (a str does
// c-note: not coerce to ptr c_char); &s[i + 3 - 1] is sequenced as an
// c-note: index computation inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f_fn(s: ptr c_char, i: c_uint) -> ptr c_char {
    unsafe {
        var idx: i32 = (i as i32) + 3 - 1;
        return (&s[idx]) as ptr c_char;
    }
}
fn main() -> i32 {
    var arr: [13]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 'k' as c_char, 'l' as c_char, 0];
    var strp: ptr c_char = (&arr[0]) as ptr c_char;
    var x2: ptr c_char = f_fn(strp, 12 as c_uint);
    unsafe {
        if (strp + 14 != x2) {
            abort();
        }
    }
    exit(0);
    return 0;
}
