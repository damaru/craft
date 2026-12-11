// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/pr65238-3.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run -traditional-cpp; the C file is only
// c-note: #include "../../../c-c++-common/cpp/pr65238-1.c", so the
// c-note: translation is that file, hand-resolved:
// c-note: __has_attribute(unused) and __has_attribute(C) (C expands
// c-note: through B, A to the identifier unused) are both 1, as are
// c-note: their macro/function-like forms D, E, F(unused), F(C); the
// c-note: #if !__has_attribute(...) #error lines are all silent.
// c-note: a = 6, b..g = 1, h = 4 (four __has_attribute calls, 1 each).
// c-note: __builtin_abort() becomes abort().
extern "C" {
    fn abort() -> void;
}
var a: c_int = 6;
var b: c_int = 1;
var c: c_int = 1;
var d: c_int = 1;
var e: c_int = 1;
var f: c_int = 1;
var g: c_int = 1;
var h: c_int = 4;
fn main() -> i32 {
    if (a != 6 || b != 1 || c != 1 || d != 1 || e != 1 || f != 1 || g != 1 || h != 4) {
        abort();
    }
    return 0;
}
