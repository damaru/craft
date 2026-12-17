// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr36238.c
// tags: portable c89
// c-note: the int8/16/32 typedefs become the c_* aliases. Large hex
// c-note: constants above i32 range are composed from 16-bit chunks
// c-note: (g_19 from 0x67F5/0xAEE0, g_258 from 0x63AF/0xEBCA, the l_283
// c-note: store from 0xC905/0x41F7) to avoid E313. const volatile g_258
// c-note: becomes a var global (volatile dropped). The two infinite for
// c-note: loops become while(true) with the g_19 += 6 step (inside unsafe)
// c-note: at the tail. func_5 falls off the end in C; a return 0 is added.
type int8_t = c_schar;
type int32_t = i32;
type uint16_t = c_ushort;
type uint32_t = c_uint;
var g_19: i32 = ((26613 as i32) * 65536) + 44768;
var g_169: uint16_t = 0x89E3;
var g_258: uint32_t = ((25519 as uint32_t) * ((256 as uint32_t) * (256 as uint32_t))) + 60362;
var func_11: int32_t = 0;
var func_29: int32_t = 0;
extern "C" {
    fn lshift_s_s(a: int32_t, b: int32_t) -> i32;
}
fn func_5(var p_6: int32_t, var p_8: int32_t, p_10: uint16_t) -> int32_t {
    var f11: int32_t = 0;
    var f29: int32_t = 0;
    unsafe {
        f11 = func_11;
        f29 = func_29;
    }
    if (lshift_s_s(f11, p_8) != 0) {
        var l_18: int8_t = 0x6F as int8_t;
        if (l_18 != (0 as int8_t)) {
            p_6 = -14;
            while (true) {
                var l_283: int32_t = -1;
                var mid: int32_t = 121718033;
                var cmp1: i32 = if ((69 / 1) > mid) { 1 } else { 0 };
                var cond: i32 = if (cmp1 > f29) { 1 } else { 0 };
                if (cond != 0) {
                    p_8 = 6;
                    while (true) {
                        l_283 = ((51461 as i32) * 65536) + 16887;
                        p_8 -= 5;
                    }
                }
                unsafe {
                    g_19 += 6;
                }
            }
        }
    } else {
        unsafe {
            var gv: uint32_t = g_258;
            g_169 = gv as uint16_t;
        }
    }
    return 0;
}
