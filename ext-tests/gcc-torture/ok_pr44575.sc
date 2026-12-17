// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr44575.c
// tags: portable c99 needs-libc gcc-ext
// c-note: va_arg has no SafeC form: check is concretized to the two
// c-note: struct S arguments main actually passes (arg1, arg2), in
// c-note: order; the switch becomes match on (z << 4) | i; a is a
// c-note: var global array of structs (float fields rule out const).
struct S { a: [3]f32 }
var a: [5]S = [S { a: [0.0, ..] }, ..];
var fails: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn check(z: i32, arg1: S, arg2: S) -> void {
    var arg: S = S { a: [0.0, ..] };
    var p: ptr S = null;
    var j: i32 = 0;
    var k: i32 = 0;
    for (var i: i32 = 2; i < 4; i += 1) {
        p = null;
        j += 1;
        k += 2;
        match ((z << 4) | i) {
            18 | 19 => {
                unsafe {
                    p = (&a[2]) as ptr S;
                }
                if (i == 2) {
                    arg = arg1;
                } else {
                    arg = arg2;
                }
            }
            default => {
                unsafe {
                    fails += 1;
                }
            }
        }
        unsafe {
            if (p != null && (*p).a[2] != arg.a[2]) {
                fails += 1;
            }
            if (fails != 0) {
                break;
            }
        }
    }
}
fn main() -> i32 {
    unsafe {
        a[2].a[2] = -49026.0;
    }
    unsafe {
        var a2: S = a[2];
        check(1, a2, a2);
    }
    unsafe {
        if (fails != 0) {
            abort();
        }
    }
    return 0;
}
