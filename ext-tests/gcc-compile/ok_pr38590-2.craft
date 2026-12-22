// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38590-2.c
// tags: portable c89
// c-note: -(unsigned)p_76 is computed in c_uint, then cast to i32
// c-note: as the (int) cast in C; the ternary is sequenced as if.
fn func_75(p_76: i32) -> i32 {
    var uv: c_uint = p_76 as c_uint;
    var nv: c_uint = (0 as c_uint) - uv;
    var dv: i32 = 1 / (nv as i32);
    if (dv != 0) {
        return 1;
    }
    return p_76;
}
