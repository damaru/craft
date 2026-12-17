// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/nestfunc-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the GNU nested function nested is lifted to a top-level
// c-note: fn nested_fn (SafeC has no nested functions or
// c-note: trampolines); it captures only the global z, renamed z_g
// c-note: and accessed in unsafe. foo is defined before main.
var z_g: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn nested_fn(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32) -> i32 {
    unsafe {
        z_g = c + d + e + f + g;
    }
    if (a > 2 * b) {
        return a - b;
    }
    return b - a;
}
fn foo(a: i32, b: i32, fp: (i32, i32, i32, i32, i32, i32, i32) -> i32) -> i32 {
    return fp(a, b, a, b, a, b, a);
}
fn main() -> i32 {
    var sum: i32 = 0;
    for (var i: i32 = 0; i < 10; i += 1) {
        for (var j: i32 = 0; j < 10; j += 1) {
            for (var k: i32 = 0; k < 10; k += 1) {
                var diff: i32 = if (j > k) { j - k } else { k - j };
                sum += foo(i, diff, nested_fn);
            }
        }
    }
    if (sum != 2300) {
        abort();
    }
    var zv: i32 = 0;
    unsafe {
        zv = z_g;
    }
    if (zv != 0x1b) {
        abort();
    }
    exit(0);
    return 0;
}
