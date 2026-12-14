// q: Q115
// raw_ptr itself is safe (§13.1); volatile_read/volatile_write are the unsafe
// operations (§12.3), so they are written inside an unsafe block.
fn f() -> i32 {
    var a: [4]i32 = [0, 0, 0, 0];
    const p: ptr(i32) = raw_ptr(a);
    unsafe {
        volatile_write(p, 1);
        return volatile_read(p);
    }
}
