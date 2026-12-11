// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/embed-10.c
// tags: portable needs-cpp c23
// c-note: dg-do compile -std=c23 -Wconversion; the test embeds __FILE__
// (this C file, 305 bytes) into a signed char array and warns (dg-warning)
// that the first byte 47...127 range conversion changes value. SafeC has
// no #embed preprocessor directive, so the embed is hand-expanded to the
// decimal byte values of embed-10.c itself (UTF-8 bytes included verbatim);
// values above 127 wrap to negative c_schar values as the warning says.
// The -Wconversion warning has no SafeC counterpart. main is added
// (compile-only C file, no main).
var a: [305]c_schar = [47, 42, 32, 84, 104, 105, 115, 32, 105, 115, 32, 97, 32, 99, 111, 109, 109, 101, 110, 116, 32, 119, 105, 116, 104, 32, 115, 111, 109, 101, 32, 85, 84, 70, 45, 56, 32, 110, 111, 110, 45, 65, 83, 67, 73, 73, 32, 99, 104, 97, 114, 97, 99, 116, 101, 114, 115, 58, 32, 195 as c_schar, 161 as c_schar, 195 as c_schar, 169 as c_schar, 195 as c_schar, 173 as c_schar, 195 as c_schar, 179 as c_schar, 195 as c_schar, 186 as c_schar, 46, 32, 32, 42, 47, 10, 47, 42, 32, 123, 32, 100, 103, 45, 100, 111, 32, 99, 111, 109, 112, 105, 108, 101, 32, 125, 32, 42, 47, 10, 47, 42, 32, 123, 32, 100, 103, 45, 111, 112, 116, 105, 111, 110, 115, 32, 34, 45, 115, 116, 100, 61, 99, 50, 51, 32, 45, 87, 99, 111, 110, 118, 101, 114, 115, 105, 111, 110, 34, 32, 125, 32, 42, 47, 10, 10, 115, 105, 103, 110, 101, 100, 32, 99, 104, 97, 114, 32, 97, 91, 93, 32, 61, 32, 123, 10, 35, 101, 109, 98, 101, 100, 32, 95, 95, 70, 73, 76, 69, 95, 95, 9, 47, 42, 32, 123, 32, 100, 103, 45, 119, 97, 114, 110, 105, 110, 103, 32, 34, 99, 111, 110, 118, 101, 114, 115, 105, 111, 110, 32, 102, 114, 111, 109, 32, 39, 105, 110, 116, 39, 32, 116, 111, 32, 39, 115, 105, 103, 110, 101, 100, 32, 99, 104, 97, 114, 39, 32, 99, 104, 97, 110, 103, 101, 115, 32, 118, 97, 108, 117, 101, 32, 102, 114, 111, 109, 32, 39, 92, 91, 49, 50, 93, 92, 91, 48, 45, 57, 93, 92, 91, 48, 45, 57, 93, 39, 32, 116, 111, 32, 39, 45, 92, 91, 48, 45, 57, 93, 92, 91, 48, 45, 57, 93, 42, 39, 34, 32, 125, 32, 42, 47, 10, 125, 59, 10];
fn main() -> i32 {
    return 0;
}
