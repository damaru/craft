// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58901-1.c
// tags: portable c89 gcc-ext
// c-note: the mode(SI) attribute makes int_t a 32-bit int, spelled
// c-note: i32. The 1-bit and 31-bit fields become plain i32
// c-note: fields (no sizeof or layout is observed); m is tested
// c-note: masked to its one bit, which for a 1-bit signed field
// c-note: is exactly the C truth test. The parameter s is renamed
// c-note: sp (it would collide with the struct tag s).
type int_t = i32;
struct s {
    n: int_t,
    m: int_t,
    l: int_t
}
fn movdi(var x: int_t, sp: ptr const s) -> int_t {
    for (var i: int_t = 0; i < x; i += 1) {
        var t: s = s { n: 0, m: 0, l: 0 };
        unsafe {
            t = sp[i as usize];
        }
        if ((t.m & 1) != 0) {
            x += 1;
        }
    }
    return x;
}
