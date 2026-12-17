// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ssad-run.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the __nothrow__/__leaf__/__const__ attributes on abs are
// c-note: dropped. The ptr parameters are copied to locals before
// c-note: indexing/arithmetic (E003); indexing pointers and the
// c-note: *result store are inside unsafe. The C for-loop declarations
// c-note: become SafeC for-loop variables.
extern "C" {
    fn abort() -> void;
    fn abs(x: c_int) -> c_int;
}
fn foo(w: ptr c_schar, i: i32, x: ptr c_schar, j: i32) -> i32 {
    var wp: ptr c_schar = w;
    var xp: ptr c_schar = x;
    var tot: i32 = 0;
    for (var a: i32 = 0; a < 16; a += 1) {
        for (var b: i32 = 0; b < 16; b += 1) {
            var d: c_int = 0;
            unsafe {
                d = ((wp[b as usize] as c_int) - (xp[b as usize] as c_int));
            }
            tot = tot + (abs(d) as i32);
        }
        unsafe {
            wp = wp + i;
            xp = xp + j;
        }
    }
    return tot;
}
fn bar(w: ptr c_schar, x: ptr c_schar, i: i32, result: ptr i32) -> void {
    var rp: ptr i32 = result;
    var r: i32 = foo(w, 16, x, i);
    unsafe {
        *rp = r;
    }
}
fn main() -> i32 {
    var m: [256]c_schar = [0, ..];
    var n: [256]c_schar = [0, ..];
    var sum: i32 = 0;
    for (var i: i32 = 0; i < 256; i += 1) {
        if ((i % 2) == 0) {
            m[i as usize] = (((i % 8) * 2) + 1) as c_schar;
            n[i as usize] = (-(i % 8)) as c_schar;
        } else {
            m[i as usize] = (-(((i % 8) * 2) + 2)) as c_schar;
            n[i as usize] = (-((i % 8) >> 1)) as c_schar;
        }
    }
    bar((&m[0]) as ptr c_schar, (&n[0]) as ptr c_schar, 16, (&sum) as ptr i32);
    if (sum != 2368) {
        abort();
    }
    return 0;
}
