// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr35607.c
// tags: portable c89 needs-cpp
// c-note: the dg-require-effective-target line is dropped. The extern
// c-note: __fini_array_start/end arrays become defined var globals of one
// c-note: function pointer. The pointer subtraction of the array bases is
// c-note: spelled as a usize subtraction inside unsafe; the while (i--)
// c-note: countdown is spelled with an explicit zero test and decrement.
type fini_fn = () -> void;
var __fini_array_start: [1]fini_fn = [null];
var __fini_array_end: [1]fini_fn = [null];
fn __libc_csu_fini() -> void {
    var i: usize = 0;
    unsafe {
        var ep: ptr void = (&__fini_array_end[0]) as ptr void;
        var sp: ptr void = (&__fini_array_start[0]) as ptr void;
        i = (ep as usize) - (sp as usize);
    }
    while (true) {
        if (i == 0) { break; }
        i -= 1;
        unsafe {
            var fp: fini_fn = __fini_array_start[i];
            fp();
        }
    }
}
