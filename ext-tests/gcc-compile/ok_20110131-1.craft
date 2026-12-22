// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20110131-1.c
// tags: portable c89 gcc-ext
// c-note: the uint8_t/uint32_t/uint64_t typedefs are spelled with the
// c-note: c_uchar/c_uint/c_ulong types directly. The globals g_73 and
// c-note: g_332 start null: an item-level (&g_55) initializer has no
// c-note: unsafe context. func_38/func_8 are extern "C" declarations.
// c-note: The nested call/comparison expression is sequenced through
// c-note: locals, and l_400 &= ... is applied to that call result.
var g_55: c_uchar = 0;
var g_73: ptr c_uchar = null;
var g_332: ptr ptr c_uchar = null;
extern "C" {
    fn func_38(p: ptr c_uchar, v: i32) -> i32;
    fn func_8(v: i32) -> i32;
}
fn safe_add_func_uint32_t_u_u(ui1: c_uint, ui2: c_uint) -> c_uint {
    return ui1 + ui2;
}
fn safe_div_func_uint64_t_u_u(ui1: c_ulong, ui2: c_uint) -> c_ulong {
    var r: c_ulong = 0;
    if (ui2 != (0 as c_uint)) {
        r = ui2 as c_ulong;
    } else {
        r = ui1 / (ui2 as c_ulong);
    }
    return r;
}
fn int321() -> i32 {
    var l_26: [4]c_uchar = [0, ..];
    var l_238: ptr c_uchar = (&l_26[2]) as ptr c_uchar;
    var l_400: c_uchar = 0;
    var gv: c_uchar = 0;
    unsafe {
        gv = **g_332;
    }
    var divr: c_ulong = safe_div_func_uint64_t_u_u(1 as c_ulong, gv as c_uint);
    var l238v: c_uchar = 0;
    unsafe {
        l238v = *l_238;
    }
    var addr2: c_uint = safe_add_func_uint32_t_u_u(divr as c_uint, l238v as c_uint);
    var cmp1: bool = addr2 >= (l238v as c_uint);
    var f8: i32 = func_8(0);
    var cmp1v: i32 = if (cmp1) { 1 } else { 0 };
    var arg2: i32 = if (cmp1v < f8) { 1 } else { 0 };
    var res: i32 = func_38((&l_26[3]) as ptr c_uchar, arg2);
    l_400 = ((l_400 as i32) & res) as c_uchar;
    return 0;
}
