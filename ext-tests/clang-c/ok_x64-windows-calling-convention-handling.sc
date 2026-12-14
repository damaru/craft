// source: refs/rust/src/llvm-project/clang/test/Parser/x64-windows-calling-convention-handling.c
// tags: parser
// review: ok
// c-note: upstream checks __cdecl/__stdcall under x86_64-windows/mingw/cygwin
// triples with no diagnostics. SafeC has no calling-convention specifiers,
// so both are dropped; int/float become i32/f32. main is added (the C test
// has none).
fn cdecl(a: i32, b: i32, c: i32, d: i32) -> i32 {
    return a + b + c + d;
}

fn stdcall(a: f32, b: f32, c: f32, d: f32) -> f32 {
    return a + b + c + d;
}

fn main() -> i32 {
    var s: i32 = cdecl(1, 2, 3, 4);
    var t: f32 = stdcall(1.0, 2.0, 3.0, 4.0);
    var u: f32 = t - 10.0;
    t = u + 10.0;
    return s - 10;
}
