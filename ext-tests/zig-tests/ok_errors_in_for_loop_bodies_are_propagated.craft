// source: refs/zig/test/errors/errors_in_for_loop_bodies_are_propagated
// tags: portable zig
// c-note: @popCount(u8, bits) with 2 args kept as manual popcount loop over array elements; Zig arg-count error dropped
fn popcount(v: u8) -> i32 {
    var x: i32 = v as i32;
    var c: i32 = 0;
    var i: i32 = 0;
    while (i < 8) {
        if ((x & 1) != 0) { c += 1; }
        x >>= 1;
        i += 1;
    }
    return c;
}

fn entry() -> void {
    var arr: [100]u8 = [0, ..];
    var sum: i32 = 0;
    for (var i: usize = 0; i < 100; i += 1) {
        sum += popcount(arr[i]);
    }
    if (sum != 0) { sum = 1; }
}
