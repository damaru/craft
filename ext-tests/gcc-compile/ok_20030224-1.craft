// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030224-1.c
// tags: portable c99 needs-libc
// c-note: the VLA struct field char a[z] is concretised to [5]c_char
// c-note: (z is always 5); foo is an implicit declaration and becomes
// c-note: an extern "C" fn taking the struct by value; len is a var
// c-note: parameter because the body assigns to it.
struct zzz_s {
    a: [5]c_char,
}
extern "C" {
    fn foo(x: zzz_s, y: zzz_s) -> void;
}
fn zzz(s1: ptr c_char, s2: ptr c_char, var len: i32, q: ptr i32) -> void {
    var z: i32 = 5;
    var i: c_uint = 0;
    var b: c_uint = 0;
    while (i < (len as c_uint)) {
        unsafe {
            s1[i] = s2[i];
        }
        i += 1;
    }
    b = (z & 3) as c_uint;
    var add: i32 = 0;
    if (b == (0 as c_uint)) {
        add = 0;
    } else {
        add = 1;
    }
    len = len + add + z;
    unsafe {
        *q = len;
    }
    var x: zzz_s = zzz_s { a: [0, 0, 0, 0, 0] };
    foo(x, x);
}
