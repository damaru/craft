// expect: zero-length
// R4-09 (Q35): raw_ptr on a zero-length array is rejected with a message
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var z: [0]u8 = [0]u8{};
    unsafe {
        const p: ptr u8 = raw_ptr(z);
    }
    return 0;
}
