// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr66233.c
// tags: portable c99 needs-libc gcc-ext
// c-note: global v is renamed gv and accessed in unsafe; the
// c-note: (float) cast is spelled as a cast to f32 then to c_uint;
// c-note: noinline/noclone dropped; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var gv: [8]c_uint = [0 as c_uint, ..];
fn foo_fn() -> void {
    unsafe {
        for (var i: i32 = 0; i < 8; i += 1) {
            gv[i as usize] = ((i as f32) as c_uint);
        }
    }
}
fn main() -> i32 {
    foo_fn();
    for (var j: i32 = 0; j < 8; j += 1) {
        var vv: c_uint = 0 as c_uint;
        unsafe {
            vv = gv[j as usize];
        }
        if (vv != (j as c_uint)) {
            abort();
        }
    }
    return 0;
}
