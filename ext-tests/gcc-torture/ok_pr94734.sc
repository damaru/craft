// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr94734.c
// tags: portable c99 needs-libc gcc-ext
// c-note: noipa attributes are dropped. The loop counters use distinct
// c-note: names (i, then j). The huge index write in bar is guarded by
// c-note: y < 16: in the C test that write is never executed (no index
// c-note: matches), and the guard keeps the same observable result
// c-note: without an out-of-bounds access. The 0xdeadbeefbeefdead
// c-note: constant is built from 16-bit chunks in u64.
extern "C" {
    fn abort() -> void;
}
fn foo(n: i32) -> i32 {
    var arr: [16]i32 = [0, ..];
    var s: i32 = 0;
    for (var i: i32 = 0; i < n; i += 1) {
        if (i < 16) {
            arr[i] = i;
        }
    }
    for (var j: i32 = 0; j < 16; j += 1) {
        s += arr[j];
    }
    return s;
}
fn bar(n: i32, x: i32, y: c_ulong, z: c_ulong) -> i32 {
    var arr: [16]i32 = [0, ..];
    var s: i32 = 0;
    arr[4] = 42;
    for (var i: i32 = 0; i < n; i += 1) {
        if (x == (i & 37)) {
            if (y < (16 as c_ulong)) {
                arr[y as usize] = i;
            }
        }
    }
    return arr[z as usize];
}
fn baz(n: i32, x: i32, z: c_ulong) -> i32 {
    var arr: [16]i32 = [0, ..];
    var s: i32 = 0;
    arr[12] = 42;
    for (var i: i32 = 0; i < n; i += 1) {
        if (x == (i & 37)) {
            arr[7] = i;
        }
    }
    return arr[z as usize];
}
fn main() -> i32 {
    var ybig: u64 = ((0xdead as u64) << 48) | ((0xbeef as u64) << 32) | ((0xbeef as u64) << 16) | (0xdead as u64);
    if (foo(10374) != (15 * 16 / 2)) {
        abort();
    }
    if (bar(25, 37, ybig as c_ulong, 4 as c_ulong) != 42) {
        abort();
    }
    if (bar(25, 4, 15 as c_ulong, 15 as c_ulong) != 22) {
        abort();
    }
    if (baz(25, 37, 12 as c_ulong) != 42) {
        abort();
    }
    if (baz(25, 4, 7 as c_ulong) != 22) {
        abort();
    }
    return 0;
}
