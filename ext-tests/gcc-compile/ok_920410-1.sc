// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920410-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: The function-local union is moved to file scope (E399 for
// c-note: local types) and named fu. Union reads are inside unsafe;
// &~1 is spelled & -2. __builtin_printf is rewritten as libc printf
// c-note: via cinclude. main falls off the end in C; return 0 added.
// c-note: c_float is a prelude name (E209), renamed c_float2.
use io = cinclude("stdio.h");
union fu {
    f: f32,
    i: i32
}
fn alloc_float(f: f32) -> i32 {
    var u: fu = fu { f: 0.0 };
    u.f = f;
    var r: i32 = 0;
    unsafe {
        r = u.i & -2;
    }
    return r;
}
fn c_float2(obj: i32) -> f32 {
    var u: fu = fu { f: 0.0 };
    var r: f32 = 0.0;
    unsafe {
        u.i = obj;
        r = u.f;
    }
    return r;
}
fn main() -> i32 {
    var x: i32 = alloc_float(1.2);
    var y: i32 = alloc_float(5.7);
    var z: i32 = alloc_float(c_float2(x) * c_float2(y));
    var dv: f64 = c_float2(z) as f64;
    io.printf("%g\n", dv);
    return 0;
}
