// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr23827_c90.c
// tags: portable needs-cpp needs-libc c90
// c-note: dg-do run (-std=c90 -pedantic-errors); f=(, l=),
// c-note: str(x)=#x, xstr(x)=str(x) hand-resolved: in C90 the
// c-note: hex-float tokens 0x1p+f and 0x1p+l stringize to
// c-note: "0x1p+( 0x1p+)", written out directly. abort/strcmp are
// c-note: hand externs; the string literal is bound in a const for
// c-note: raw_ptr (E306).
extern "C" {
    fn abort() -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
const s: str = "0x1p+( 0x1p+)";
const want: str = "0x1p+( 0x1p+)";
fn main() -> i32 {
    var r: c_int = strcmp(raw_ptr(s) as ptr const c_char, raw_ptr(want) as ptr const c_char);
    if (r != 0) {
        abort();
    }
    return 0;
}
