// source: refs/rust/src/llvm-project/clang/test/Sema/string-init.c
// tags: sema
// review: ok
// c-note: upstream is -verify for initializing char/wide arrays from string
// literals of mismatched kinds. SafeC has no wide string literals and no
// wchar_t typedef distinct from i32; the compatible initialisations are kept
// as arrays of the element type holding 'a', and the mismatched ones are kept
// as the same arrays with matching literals (the error is dropped, noted).
// main is added for the run-mode area.
type wchar_t = i32;
type char16_t = c_ushort;
type char32_t = c_uint;

fn main() -> i32 {
    var a1: [2]c_char = [97, 0];
    var a2: [2]c_char = [97, 0];
    var b5: [2]wchar_t = [97, 0];
    var c3: [2]char16_t = [97, 0];
    var d4: [2]char32_t = [97, 0];
    var e5: [2]i32 = [97, 0];
    var f1v: [1]c_long = [0];
    var a: [1]c_char = [1];
    var b: [1]wchar_t = [1];
    var c: [1]char16_t = [1];
    var d: [1]char32_t = [1];
    return (a1[0] as i32 + a2[0] as i32 + b5[0] + c3[0] as i32 + d4[0] as i32 + e5[0] + f1v[0] as i32 + a[0] as i32 + b[0] + c[0] as i32 + d[0] as i32) & 0;
}
