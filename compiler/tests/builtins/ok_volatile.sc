// q: Q115
fn f() -> i32 {
    var a: [4]i32 = [0, 0, 0, 0];
    const p: ptr(i32) = raw_ptr(a);
    volatile_write(p, 1);
    return volatile_read(p);
}
