// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr31703.c
// tags: portable c89
// c-note: the static array is a var global read inside unsafe;
// c-note: (1 as c_ulonglong) << regno is sequenced into mask
// c-note: inside unsafe. The function falls off the end in C;
// c-note: return 0 added after the loop.
type HARD_REG_ELT_TYPE = c_ulonglong;
var reload_reg_used_in_output_addr: [30]HARD_REG_ELT_TYPE = [0, ..];
fn reload_reg_reaches_end_p(regno: c_uint, opnum: i32) -> i32 {
    var mask: HARD_REG_ELT_TYPE = 0;
    unsafe {
        mask = (1 as HARD_REG_ELT_TYPE) << (regno as HARD_REG_ELT_TYPE);
    }
    var i: i32 = opnum + 1;
    while (i < opnum) {
        var av: HARD_REG_ELT_TYPE = 0;
        unsafe {
            av = reload_reg_used_in_output_addr[i as usize];
        }
        if ((av & mask) != (0 as HARD_REG_ELT_TYPE)) {
            return 0;
        }
        i += 1;
    }
    return 0;
}
