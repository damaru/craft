// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32780.c
// tags: portable c89 gcc-ext
// c-note: __SIZE_TYPE__ size_t becomes usize. The pointer-to-
// c-note: integer casts are inside unsafe; the & 1 / & a masks
// c-note: are then plain usize arithmetic.
type size_t = usize;
extern "C" {
    fn dont_optimize_away(a: size_t) -> void;
}
fn crashGcc(a: ptr c_char) -> void {
    var av: usize = 0;
    unsafe {
        av = a as usize;
    }
    var b: size_t = av - (av & (1 as usize));
    var c: size_t = av - (b & av);
    dont_optimize_away(b + c);
}
