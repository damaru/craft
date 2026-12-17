// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58901-0.c
// tags: portable c89 gcc-ext
// c-note: the mode(SI) attribute makes int_t a 32-bit int, spelled
// c-note: i32. The flexible array c[] is widened to [1]i32. The
// c-note: parameter s is renamed sp (it would collide with the
// c-note: struct tag s). Field reads, indexing and the xor are
// c-note: inside unsafe.
type int_t = i32;
struct s {
    n: int_t,
    c: [1]int_t
}
fn ashlsi(var x: int_t, sp: ptr const s) -> int_t {
    var i: int_t = 0;
    unsafe {
        while (i < (*sp).n) {
            x = x ^ ((1 as i32) << ((*sp).c[i as usize]));
            i += 1;
        }
    }
    return x;
}
