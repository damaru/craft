// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990117-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_constant_p of the non-constant locals p and l is
// c-note: 0 in C, so the discarded ternary yields 2; that value is
// c-note: kept in v and the __extension__ cast is dropped.
fn __bb_init_prg() -> void {
    var p: ptr const c_char = null;
    var v: i32 = 0;
    {
        var l: c_ulong = 0;
        v = 2;
    }
}
