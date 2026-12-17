// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920428-1.c
// tags: portable c89 needs-libc
// c-note: implicit-int x/main are normalized; a[*s++] |= 1 is sequenced
// c-note: (*s read, s incremented, then a[idx] updated); (int)ss+1 ==
// c-note: (int)s compares usize casts of the pointers in unsafe; the
// c-note: "" literal becomes a [1]c_char array; s is a var parameter.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn x(var s: ptr const c_char) -> i32 {
    var a: [1]c_char = [0];
    var ss: ptr const c_char = s;
    var ch: c_char = 0;
    unsafe {
        ch = *s;
        s = s + 1;
    }
    var idx: i32 = ch as i32;
    a[idx] = a[idx] | (1 as c_char);
    var eq: bool = false;
    unsafe {
        eq = ((ss as usize) + (1 as usize)) == (s as usize);
    }
    return eq as i32;
}
fn main() -> i32 {
    var estr: [1]c_char = [0];
    if (x((&estr[0]) as ptr const c_char) != 1) {
        abort();
    }
    exit(0);
    return 0;
}
