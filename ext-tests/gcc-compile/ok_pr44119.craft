// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44119.c
// tags: portable c89 gcc-ext
// c-note: the GNU omitted-middle-operand ?: in safe_mul... is
// c-note: sequenced (condition selects 1, else the product); unary
// c-note: plus is dropped. 0xCAF0 = 51936 is passed as -13600, its
// c-note: int16 reinterpretation. Item-level &g_72/&g_184
// c-note: initialisers are set inside unsafe in func_96. The shadowed
// c-note: inner loop counter is renamed i_in; p_98 = 1 in the outer
// c-note: for-increment is sequenced at the loop tail.
type int8_t = c_schar;
type int16_t = c_short;
type int32_t = i32;
type uint32_t = c_uint;
fn safe_mul_func_int16_t_s_s(si1: int16_t, si2: int8_t) -> int16_t {
    var c1: bool = (si1 != 0) && (si2 != 0) && (si1 > (si2 as int16_t));
    var c2: bool = (si1 != 0) && (si2 != 0) && ((si2 as int16_t) < si1);
    var c3: bool = (si1 != 0) && (si2 != 0) && (si1 < (si2 as int16_t));
    var c4: bool = (si1 != 0) && (si2 != 0) && (si1 != 0) && ((si2 as int16_t) < si1);
    var cond: bool = c1 || c2 || c3 || c4;
    if (cond) {
        return 1;
    }
    return ((si1 as i32) * (si2 as i32)) as int16_t;
}
struct S0 {
}
var g_72: [7][4][1]i32 = [[[0], ..], ..];
var g_184: ptr i32 = null;
var g_224: ptr ptr i32 = null;
var g_244: S0 = S0 { };
fn func_96(p_97: int8_t, var p_98: uint32_t, p_99: uint32_t) -> ptr int8_t {
    var l_243: ptr S0 = null;
    unsafe {
        g_184 = (&g_72[2 as usize][2 as usize][0 as usize]) as ptr i32;
        g_224 = (&g_184) as ptr ptr i32;
        l_243 = (&g_244) as ptr S0;
    }
    var i_out: i32 = 0;
    while (i_out < 1) {
        var l_202: [3]ptr i32 = [null, ..];
        var i_in: i32 = 0;
        while (i_in < 1) {
            unsafe {
                l_202[i_in as usize] = (&g_72[2 as usize][2 as usize][0 as usize]) as ptr i32;
            }
            i_in += 1;
        }
        var arg1: int16_t = -13600;
        var gv: int8_t = 0;
        unsafe {
            gv = (**g_224) as int8_t;
        }
        if (safe_mul_func_int16_t_s_s(arg1, gv) != 0) {
            var has_p98: bool = p_98 != 0;
            if (has_p98) {
            } else {
                unsafe {
                    *g_224 = l_202[0 as usize];
                }
            }
            while (true) {
            }
        }
        p_98 = 1;
        i_out += 1;
    }
    var r: ptr int8_t = null;
    return r;
}
