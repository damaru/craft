// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/strify.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run (traditional mode); #define foo(a,b) c="a"; d="b";
// c-note: stringifies its args, so foo(p,q) assigns c="p", d="q" and
// c-note: main aborts unless c[0]=='p' && d[0]=='q', then exit(0).
// c-note: SafeC has no preprocessor/traditional mode, so the macro is
// c-note: hand-expanded in place: c/d are char* locals becoming
// c_char byte arrays bound to named consts, abort/exit keep their C
// c-note: shapes as extern "C" fns (-> void / diverges spelled
// c-note: -> void as in ok_19990407-1.sc), and c[0]/d[0] compare
// c_char values against 'p'/'q' as c_char.
extern "C" {
    fn abort() -> void;
    fn exit_(status: c_int) -> void;
}
const cs: str = "p";
const ds: str = "q";
fn main() -> i32 {
    var c: [2]c_char = [112, 0];
    var d: [2]c_char = [113, 0];
    if (c[0] != 'p' as c_char || d[0] != 'q' as c_char) {
        abort();
    }
    exit_(0);
    return 0;
}
