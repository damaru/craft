// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20120927-1.c
// tags: portable c89
// c-note: ff is an extern "C" declaration. The C octal constants
// c-note: 0400/0200/0100 become the decimal values 256/128/64
// c-note: (SafeC reads leading-zero literals as decimal). ~bits is
// c-note: spelled 0 - bits - 1 in c_uint. access is a var parameter;
// c-note: the function falls off the end in C, so return 0 is added.
extern "C" {
    fn ff(mode: i32) -> void;
}
fn isc_fsaccess_set(var access: c_uint) -> i32 {
    var mode: c_uint = 0;
    var bits: c_uint = 0;
    mode = 0;
    bits = 33 as c_uint;
    if ((access & bits) != (0 as c_uint)) {
        mode = mode | (256 as c_uint);
        access = access & ((0 as c_uint) - bits - (1 as c_uint));
    }
    access = access & ((0 as c_uint) - bits - (1 as c_uint));
    bits = bits << (10 as c_uint);
    if ((access & bits) != (0 as c_uint)) {
        access = access & ((0 as c_uint) - bits - (1 as c_uint));
    }
    bits = 18 as c_uint;
    if ((access & bits) != (0 as c_uint)) {
        mode = mode | (128 as c_uint);
        access = access & ((0 as c_uint) - bits - (1 as c_uint));
    }
    mode = mode | ((128 as c_uint) >> (3 as c_uint));
    access = access & ((0 as c_uint) - bits - (1 as c_uint));
    bits = bits << (10 as c_uint);
    if ((access & bits) != (0 as c_uint)) {
        mode = mode | (((128 as c_uint) >> (3 as c_uint)) >> (3 as c_uint));
    }
    bits = 68 as c_uint;
    if ((access & bits) != (0 as c_uint)) {
        mode = mode | (64 as c_uint);
        access = access & ((0 as c_uint) - bits - (1 as c_uint));
    }
    if ((access & bits) != (0 as c_uint)) {
        mode = mode | ((64 as c_uint) >> (3 as c_uint));
        access = access & ((0 as c_uint) - bits - (1 as c_uint));
    }
    bits = bits << (10 as c_uint);
    if ((access & bits) != (0 as c_uint)) {
        mode = mode | (((64 as c_uint) >> (3 as c_uint)) >> (3 as c_uint));
    }
    ff(mode as i32);
    return 0;
}
