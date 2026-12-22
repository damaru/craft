// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr13889.c
// tags: portable c99
// c-note: The anonymous struct is named anon_s13889; (unsigned int)-1
// c-note: is built as (0 as c_uint) - 1 and cast to c_longlong for
// c-note: the p->a store inside unsafe.
struct anon_s13889 {
    a: c_longlong
}
var p: ptr anon_s13889 = null;
fn initNetFlowFunct() -> void {
    var b: c_uint = (0 as c_uint) - 1;
    unsafe {
        (*p).a = b as c_longlong;
    }
}
