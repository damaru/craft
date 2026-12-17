// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/split-path-3.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: __inline__ helpers become plain fns and the
// c-note: __attribute__((__noreturn__)) on vec_assert_fail is
// c-note: dropped; the prototypes are one extern "C" block.
// c-note: __builtin_offsetof(VEC_int_heap, base.vec) is
// c-note: concretised to 8 (base at 0, vec after two c_uint
// c-note: fields); __FUNCTION__ becomes "compute_idf".
// c-note: work_stack, bb_index and phi_insertion_points are
// c-note: read uninitialised in C; they are zero/null
// c-note: initialised here. Fall-off-end returns are added
// c-note: (0 / null), as the C bodies have no return value.
struct VEC_int_base {
    num: c_uint,
    alloc: c_uint,
    vec: [1]i32
}
struct VEC_int_heap {
    base: VEC_int_base
}
struct bitmap_head_def {
}
struct bitmap_iterator {
}
type bitmap = ptr bitmap_head_def;
const cfganal_path: str = "/home/gcc/virgin-gcc/gcc/cfganal.c";
const compute_idf_name: str = "compute_idf";
extern "C" {
    fn vec_assert_fail(a: ptr const c_char, b: ptr const c_char, file_: ptr const c_char, line_: c_uint, function_: ptr const c_char) -> void;
    fn vec_heap_o_reserve(v: ptr VEC_int_heap, a: i32, s1: usize, s2: usize) -> ptr void;
    fn VEC_int_base_length(v: ptr VEC_int_base) -> i32;
    fn bmp_iter_and_compl_init(bi: ptr bitmap_iterator, hd: ptr bitmap_head_def, bm: bitmap, v: i32, idx: ptr i32) -> i32;
    fn bmp_iter_and_compl(bi: ptr bitmap_iterator, idx: ptr i32) -> i32;
    fn bmp_iter_next(bi: ptr bitmap_iterator, idx: ptr i32) -> void;
    fn VEC_int_heap_free(v: ptr ptr VEC_int_heap) -> void;
}
fn VEC_int_base_space(vec_: ptr VEC_int_base, alloc_: i32, file_: ptr const c_char, line_: c_uint, function_: ptr const c_char) -> i32 {
    if (vec_ != null) {
        var diff: c_uint = 0;
        unsafe {
            diff = (((*vec_).alloc - (*vec_).num));
        }
        if (diff >= (alloc_ as c_uint)) {
            return 1;
        }
        return 0;
    }
    if (alloc_ == 0) {
        return 1;
    }
    return 0;
}
fn VEC_int_base_quick_push(vec_: ptr VEC_int_base, obj_: i32, file_: ptr const c_char, line_: c_uint, function_: ptr const c_char) -> ptr i32 {
    var full: bool = false;
    unsafe {
        full = (!((((*vec_).num) < ((*vec_).alloc))));
    }
    if (full) {
        vec_assert_fail("push", "VEC(int,base)", file_, line_, function_);
    }
    return null;
}
fn VEC_int_heap_reserve(vec_: ptr ptr VEC_int_heap, alloc_: i32, file_: ptr const c_char, line_: c_uint, function_: ptr const c_char) -> i32 {
    var basep: ptr VEC_int_base = null;
    unsafe {
        var hv: ptr VEC_int_heap = (*vec_);
        if (hv != null) {
            basep = (&(*hv).base) as ptr VEC_int_base;
        }
    }
    var space: i32 = VEC_int_base_space(basep, alloc_, file_, line_, function_);
    var extend: i32 = 0;
    if (space == 0) {
        extend = 1;
    }
    if (extend != 0) {
        unsafe {
            var np: ptr VEC_int_heap = (vec_heap_o_reserve((*vec_), alloc_, (8 as usize), sizeof(i32)) as ptr VEC_int_heap);
            (*vec_) = np;
        }
    }
    return 0;
}
fn VEC_int_heap_safe_push(vec_: ptr ptr VEC_int_heap, obj_: i32, file_: ptr const c_char, line_: c_uint, function_: ptr const c_char) -> ptr i32 {
    var rsv: i32 = VEC_int_heap_reserve(vec_, 1, file_, line_, function_);
    var basep2: ptr VEC_int_base = null;
    unsafe {
        var hv2: ptr VEC_int_heap = (*vec_);
        if (hv2 != null) {
            basep2 = (&(*hv2).base) as ptr VEC_int_base;
        }
    }
    return VEC_int_base_quick_push(basep2, obj_, file_, line_, function_);
}
fn compute_idf(dfs: ptr bitmap_head_def) -> bitmap {
    var bi: bitmap_iterator = bitmap_iterator {};
    var bb_index: c_uint = 0;
    var i: i32 = 0;
    var work_stack: ptr VEC_int_heap = null;
    var phi_insertion_points: bitmap = null;
    while (true) {
        var basep3: ptr VEC_int_base = null;
        unsafe {
            if (work_stack != null) {
                basep3 = (&(*work_stack).base) as ptr VEC_int_base;
            }
        }
        var vlen: i32 = VEC_int_base_length(basep3);
        if (!(vlen > 0)) {
            break;
        }
        var dfs_el: ptr bitmap_head_def = null;
        unsafe {
            dfs_el = (&dfs[bb_index as usize]) as ptr bitmap_head_def;
        }
        var init_r: i32 = bmp_iter_and_compl_init((&bi) as ptr bitmap_iterator, dfs_el, phi_insertion_points, 0, (&i) as ptr i32);
        while (true) {
            var cont: i32 = bmp_iter_and_compl((&bi) as ptr bitmap_iterator, (&i) as ptr i32);
            if (cont == 0) {
                break;
            }
            var lit1: ptr const c_char = null;
            var lit2: ptr const c_char = null;
            unsafe {
                lit1 = raw_ptr(cfganal_path) as ptr const c_char;
                lit2 = raw_ptr(compute_idf_name) as ptr const c_char;
            }
            var push_r: ptr i32 = VEC_int_heap_safe_push((&work_stack) as ptr ptr VEC_int_heap, i, lit1, 1349, lit2);
            bmp_iter_next((&bi) as ptr bitmap_iterator, (&i) as ptr i32);
        }
    }
    VEC_int_heap_free((&work_stack) as ptr ptr VEC_int_heap);
    return null;
}