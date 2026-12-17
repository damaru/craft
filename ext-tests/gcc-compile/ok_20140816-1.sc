// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20140816-1.c
// tags: portable c89
// c-note: f is an extern "C" declaration taking a c_char; the
// c-note: boolean argument is sequenced through an i32 local cast to
// c-note: c_char. init_emit_regs falls off the end in C; return 0 added.
extern "C" {
    fn f(c: c_char) -> i32;
}
fn init_emit_regs(mode: i32) -> i32 {
    var arg: i32 = if ((mode == 4) || (mode == 13)) { 1 } else { 0 };
    var fr: i32 = f(arg as c_char);
    return 0;
}
