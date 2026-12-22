// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42049.c
// tags: portable c89 needs-libc
// c-note: strcpy is declaration-only extern "C". The string literals
// c-note: "abc"/"def" become local [4]c_char arrays whose address is
// c-note: taken (a str does not coerce to ptr const c_char here).
// c-note: Pointer reads/writes are sequenced inside unsafe.
extern "C" {
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
}
struct S {
    s: [4]c_char
}
fn foo(x: i32, y: ptr ptr c_char) -> i32 {
    var a: ptr const c_char = null;
    var b: ptr const c_char = null;
    var sarr: [9]S = [S { s: [0, 0, 0, 0] }, ..];
    var i: c_long = 0;
    var abc: [4]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 0 as c_char];
    var def: [4]c_char = ['d' as c_char, 'e' as c_char, 'f' as c_char, 0 as c_char];
    if (x > 1) {
        unsafe {
            a = y[1 as usize] as ptr const c_char;
        }
    } else {
        a = (&abc[0]) as ptr const c_char;
    }
    if (x > 2) {
        unsafe {
            b = y[2 as usize] as ptr const c_char;
        }
    } else {
        b = (&def[0]) as ptr const c_char;
    }
    var d0: ptr c_char = (&sarr[0].s[0]) as ptr c_char;
    strcpy(d0, a);
    var d1: ptr c_char = (&sarr[1].s[0]) as ptr c_char;
    strcpy(d1, b);
    for (i = 2 as c_long; (i < ((x as c_long) - (2 as c_long))) && (i < (8 as c_long)); i += 1 as c_long) {
        var src: ptr const c_char = null;
        var dst: ptr c_char = null;
        unsafe {
            src = y[((i + (1 as c_long)) as usize)] as ptr const c_char;
            dst = (&sarr[i as usize].s[0]) as ptr c_char;
        }
        strcpy(dst, src);
    }
    unsafe {
        sarr[i as usize].s[0] = 0 as c_char;
    }
    return 0;
}
