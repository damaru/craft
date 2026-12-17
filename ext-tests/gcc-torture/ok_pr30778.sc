// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr30778.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the 8-bit field last_set_mode becomes a plain i32 (its
// c-note: 4-byte allocation unit keeps the following fields at the
// c-note: same offsets). __builtin_offsetof(struct reg_stat,
// c-note: sign_bit_copies) is folded to the literal 37. The global
// c-note: pointer reg_stat is renamed reg_statp (struct tag and
// c-note: variable share one namespace). memset is declared in an
// c-note: extern "C" block; the pointer cast and global accesses
// c-note: are in unsafe blocks. The noinline attribute is dropped.
extern "C" {
    fn abort() -> void;
    fn memset(dst: ptr void, c: c_int, n: usize) -> ptr void;
}
struct reg_stat {
    last_death: ptr void,
    last_set: ptr void,
    last_set_value: ptr void,
    last_set_label: i32,
    last_set_sign_bit_copies: c_char,
    last_set_mode: i32,
    last_set_invalid: c_char,
    sign_bit_copies: c_char,
    nonzero_bits: c_long
}
var reg_statp: ptr reg_stat = null;
fn init_reg_last() -> void {
    unsafe {
        memset(reg_statp as ptr void, 0, 37 as usize);
    }
}
fn main() -> i32 {
    var r: reg_stat = reg_stat {
        last_death: null,
        last_set: null,
        last_set_value: null,
        last_set_label: 0,
        last_set_sign_bit_copies: 0,
        last_set_mode: 0,
        last_set_invalid: 0,
        sign_bit_copies: 0,
        nonzero_bits: 0
    };
    unsafe {
        reg_statp = (&r) as ptr reg_stat;
        r.nonzero_bits = (0 as c_long) - (1 as c_long);
    }
    init_reg_last();
    unsafe {
        if (r.nonzero_bits != ((0 as c_long) - (1 as c_long))) {
            abort();
        }
    }
    return 0;
}
