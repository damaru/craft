// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20090917-1.c
// tags: portable c89 gcc-ext
// c-note: the VEC typedefs become the struct names themselves. foo is
// c-note: an extern "C" declaration. The loop condition calling
// c-note: VEC_loop_p_base_iterate is sequenced as a while loop, and
// c-note: __builtin_unreachable becomes return 0. The int-to-pointer
// c-note: comparison l == loop_num is cast inside unsafe.
// c-note: build_access_matrix falls off the end in C; return 0 added.
type loop_p = ptr i32;
struct VEC_loop_p_base {
    num: c_uint,
    vec: [1]loop_p
}
struct VEC_loop_p_heap {
    base: VEC_loop_p_base
}
extern "C" {
    fn foo() -> ptr VEC_loop_p_heap;
}
fn VEC_loop_p_base_iterate(vec_: ptr const VEC_loop_p_base, ix_: c_uint, ptr: ptr loop_p) -> i32 {
    if (vec_ != null) {
        var nm: c_uint = 0;
        unsafe {
            nm = (*vec_).num;
        }
        if (ix_ < nm) {
            var v: loop_p = null;
            unsafe {
                v = (*vec_).vec[ix_ as usize];
                *ptr = v;
            }
            return 1;
        }
    }
    return 0;
}
fn am_vector_index_for_loop(loop_nest: ptr VEC_loop_p_heap, loop_num: i32) -> i32 {
    var i: i32 = 0;
    var lv: loop_p = null;
    while (true) {
        var bp: ptr const VEC_loop_p_base = null;
        if (loop_nest != null) {
            unsafe {
                bp = (&(*loop_nest).base) as ptr const VEC_loop_p_base;
            }
        }
        var cont: i32 = VEC_loop_p_base_iterate(bp, i as c_uint, (&lv) as ptr loop_p);
        if (cont == 0) {
            break;
        }
        var lptr: loop_p = null;
        unsafe {
            lptr = loop_num as loop_p;
        }
        if (lv == lptr) {
            return i;
        }
        i += 1;
    }
    return 0;
}
fn build_access_matrix(max: c_uint) -> c_uchar {
    for (var i: c_uint = 0; i < max; i += 1) {
        var r: i32 = am_vector_index_for_loop(foo(), 0);
        if (r != 0) {
            return 0;
        }
    }
    return 0;
}
