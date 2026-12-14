// source: refs/rust/src/llvm-project/clang/test/Parser/arm-windows-calling-convention-handling.c
// tags: parser
// review: ok
// c-note: expected-no-diagnostics upstream on both thumbv7-windows and
// aarch64-windows with -fms-compatibility: __cdecl/__stdcall decorations on
// the definitions must parse cleanly. SafeC has no calling-convention
// specifiers, so `__cdecl`/`__stdcall` are dropped and the functions are
// ordinary definitions keeping their names, signatures and bodies. The C
// test has no main, so one is added; it checks cdecl(1,2,3,4)==10 and
// stdcall(1.0,2.0,3.0,4.0)==10.0.
fn cdecl(a: i32, b: i32, c: i32, d: i32) -> i32 {
    return a + b + c + d;
}

fn stdcall(a: f32, b: f32, c: f32, d: f32) -> f32 {
    return a + b + c + d;
}

fn main() -> i32 {
    if (cdecl(1, 2, 3, 4) != 10) {
        return 1;
    }
    if (stdcall(1.0, 2.0, 3.0, 4.0) != 10.0) {
        return 2;
    }
    return 0;
}
