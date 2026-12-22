// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20071105-1.c
// tags: portable c89
// c-note: array is a var parameter because the body steps it. The char
// c-note: acc = 128 is spelled (128 as c_char); *array++ = acc++ is
// c-note: sequenced as store, step, then increment acc (mod 256 via
// c-note: the c_char cast), all inside unsafe.
fn init_full(var array: ptr c_char, ny: i32) -> void {
    var acc: c_char = (128 as c_char);
    for (var j: i32 = 0; j < ny; j += 1) {
        unsafe {
            *array = acc;
            array = array + 1;
            acc = ((acc as i32) + 1) as c_char;
        }
    }
}
