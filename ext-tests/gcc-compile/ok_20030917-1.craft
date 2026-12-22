// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030917-1.c
// tags: portable c89
// c-note: the dg gnu89 option is dropped; STR/ARRAY typedefs are
// c-note: dropped in favour of the struct types string_s/atbl_s;
// c-note: the K&R parameter declarations are normalised and
// c-note: register is dropped; while(size--) is sequenced through
// c-note: the old value; &= ~128 on a c_uchar is a mask of 127.
struct string_s {
    str_pok: c_uchar
}
struct atbl_s {
    ary_fill: i32
}
fn blah(var size: i32, strp: ptr ptr string_s) -> void {
    var ar: ptr atbl_s = null;
    unsafe {
        (*ar).ary_fill = size - 1;
    }
    while (true) {
        var old: i32 = size;
        size = size - 1;
        if (old == 0) {
            break;
        }
        var sp: ptr string_s = null;
        unsafe {
            sp = *strp;
            (*sp).str_pok = (*sp).str_pok & (127 as c_uchar);
        }
    }
}
