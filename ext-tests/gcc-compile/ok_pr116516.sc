// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr116516.c
// tags: portable c89
// c-note: extern void *_data_offs has no extern-data form (TI-43); it is
// c-note: a defined var global. The field and function names var/test
// c-note: are SafeC keywords, renamed var_/test_fn. The (void*)1 +
// c-note: (unsigned int)&_data_offs computation is done in usize inside
// c-note: unsafe.
struct info_t_s { var_: i32 }
type info_t = info_t_s;
var _data_offs: ptr void = null;
extern "C" {
    fn my_func(x: i32) -> void;
}
fn test_fn() -> void {
    var info: ptr info_t_s = null;
    unsafe {
        var off: c_uint = (((&_data_offs) as ptr ptr void) as usize) as c_uint;
        var base: usize = (1 as usize) + (off as usize);
        info = base as ptr info_t_s;
        var vv: i32 = (*info).var_;
        my_func(((vv == 0) as i32));
    }
}
