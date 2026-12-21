// q: Q160
// Bounds-check elimination for simple unsigned induction loops and
// base+extent hoisting, including the empty-iteration case and a repeated
// access to the same slice sharing one guard.
// run: 6 15 18 0 20
use io = cinclude("stdio.h");

fn sum_prefix(s: []u32, n: usize) -> u32 {
    var acc: u32 = 0;
    var i: usize = 0;
    while i < n {
        acc = acc + s[i];
        i = i + 1;
    }
    return acc;
}

fn total(s: []u32) -> u32 {
    var acc: u32 = 0;
    for i in 0..s.len {
        acc = acc + s[i];
    }
    return acc;
}

fn rows(a: []u32, base: usize, n: usize) -> u32 {
    var acc: u32 = 0;
    var i: usize = 0;
    while i < n {
        acc = acc + a[base + i] + a[base + i];
        i = i + 1;
    }
    return acc;
}

fn dot(a: []u32, b: []u32, n: usize) -> u32 {
    var acc: u32 = 0;
    var i: usize = 0;
    while i < n {
        acc = acc + a[i] * b[i];
        i = i + 1;
    }
    return acc;
}

fn main() -> i32 {
    var a: [5]u32 = [1, 2, 3, 4, 5];
    const s: []u32 = a[..];
    io.printf("%d %d %d %d %d\n", sum_prefix(s, 3) as i32, total(s) as i32,
              rows(s, 1, 3) as i32, rows(s, 9, 0) as i32,
              dot(a[0..3], a[1..4], 3) as i32);
    return 0;
}
