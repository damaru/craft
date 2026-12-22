// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950729-1.c
// tags: portable c89
// c-note: the const char * globals become str consts (their elements
// c-note: are read and cast from u8 to c_char). The parameter type is
// c-note: renamed typec (type is reserved) and the switch matches on
// c-note: its i32 codes (char-literal patterns do not unify with
// c_char). buffer[i--] stores are sequenced inside unsafe. value is a var
// c-note: parameter because the loop assigns to it.
const lcset: str = "0123456789abcdef";
const ucset: str = "0123456789ABCDEF";
fn f(buffer: ptr c_char, var value: c_longlong, typec: c_char) -> ptr c_char {
    var base: i32 = 0;
    var i: i32 = 128 - 1;
    unsafe {
        buffer[i as usize] = 0 as c_char;
    }
    i -= 1;
    match (typec as i32) {
        117 | 111 | 120 | 88 => {
            if (typec == ('u' as c_char)) {
                base = 10;
            } else if (typec == ('o' as c_char)) {
                base = 8;
            } else {
                base = 16;
            }
            while (i >= 0) {
                var idx: usize = ((value as c_ulonglong) % (base as c_ulonglong)) as usize;
                var ch: c_char = 0;
                if (typec == ('X' as c_char)) {
                    ch = ucset[idx] as c_char;
                } else {
                    ch = lcset[idx] as c_char;
                }
                unsafe {
                    buffer[i as usize] = ch;
                }
                i -= 1;
                value = ((value as c_ulonglong) / (base as c_ulonglong)) as c_longlong;
                if (value == 0) {
                    break;
                }
            }
        }
        default => { }
    }
    i += 1;
    var rp: ptr c_char = null;
    unsafe {
        rp = (&buffer[i as usize]) as ptr c_char;
    }
    return rp;
}
