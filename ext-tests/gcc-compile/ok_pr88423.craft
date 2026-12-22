// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr88423.c
// tags: portable c89 needs-cpp
// c-note: the #include of ../../gcc.dg/20030309-1.c is inlined by hand;
// c-note: its dg options are dropped. The casts of the void *t to each
// c-note: struct pointer are inside unsafe, and (*tp).x is the explicit
// c-note: dereference form.
struct A0_s {
    x: i32
}
struct A1_s {
    x: i32,
    y: [1]i32
}
struct A2_s {
    x: i32,
    y: [2]i32
}
struct A3_s {
    x: i32,
    y: [3]i32
}
struct A4_s {
    x: i32,
    y: [4]i32
}
var s: ptr void = null;
var u: i32 = 0;
fn main() -> i32 {
    var x: i32 = 0;
    var t: ptr void = null;
    var uv: i32 = 0;
    unsafe {
        t = s;
        uv = u;
    }
    match uv {
        0 => {
            var tp: ptr A0_s = null;
            unsafe {
                tp = t as ptr A0_s;
                x = (*tp).x;
            }
        }
        1 => {
            var tp: ptr A1_s = null;
            unsafe {
                tp = t as ptr A1_s;
                x = (*tp).x;
            }
        }
        2 => {
            var tp: ptr A2_s = null;
            unsafe {
                tp = t as ptr A2_s;
                x = (*tp).x;
            }
        }
        3 => {
            var tp: ptr A3_s = null;
            unsafe {
                tp = t as ptr A3_s;
                x = (*tp).x;
            }
        }
        4 => {
            var tp: ptr A4_s = null;
            unsafe {
                tp = t as ptr A4_s;
                x = (*tp).x;
            }
        }
        default => {
            x = 0;
        }
    }
    return x;
}
