// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/19921210-1.c
// tags: portable needs-cpp
// c-note: the anonymous enum is named E at item level. The macros a1(y)=(y+2)
// and a2(y)=a1(y)+1 become plain fns, and the #define f a+f is hand-expanded:
// in the macro body the second f names the enum constant E.f = 3 (a macro does
// not re-expand inside its own expansion), so f is 4 + 3 = 7. Hence
// a2(f) = ((7 + 2) + 1) = 10, the == 10 test holds, and the C ternary
// (10 == 10 ? 1 : -1) yields the array length 1, so the declaration becomes a
// [1]c_char zero-filled array; the arithmetic is checked at run time in main
// since enum members have no compile-time value in SafeC consts.
enum E { a = 4, f = 3 }
fn a1(y: i32) -> i32 {
    return y + 2;
}
fn a2(y: i32) -> i32 {
    return a1(y) + 1;
}
const len: usize = 1;
var array: [len]c_char = [0, ..];
fn main() -> i32 {
    var f_mac: i32 = E.a as i32 + E.f as i32;
    var n: i32 = a2(f_mac);
    if (n != 10) { return 1; }
    if (sizeof([len]c_char) != len * sizeof(c_char)) { return 2; }
    return 0;
}