// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr48571-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the S macro (sizeof(int), 4) is expanded by hand; the
// c-note: obfuscated byte-offset expression ((i + (-S)/S) * S)
// c-note: reduces to element i - 1, written directly with a note;
// c-note: c is a var global array written inside unsafe.
var c: [624]c_uint = [0, ..];
extern "C" {
    fn abort() -> void;
}
fn bar() -> void {
    for (var i: c_uint = 1; i < 624 as c_uint; i += 1) {
        unsafe {
            c[i] = (2 as c_uint) * c[(i - 1 as c_uint) as usize];
        }
    }
}
fn main() -> i32 {
    for (var i: c_uint = 0; i < 624 as c_uint; i += 1) {
        unsafe {
            c[i] = 1;
        }
    }
    bar();
    var j: c_uint = 1;
    for (var i2: c_uint = 0; i2 < 624 as c_uint; i2 += 1) {
        var cv: c_uint = 0;
        unsafe {
            cv = c[i2];
        }
        if (cv != j) {
            abort();
        }
        j = (2 as c_uint) * j;
    }
    return 0;
}
