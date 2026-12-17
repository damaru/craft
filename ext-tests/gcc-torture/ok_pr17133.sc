// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr17133.c
// tags: portable c89 needs-libc
// c-note: the bogus pointer arithmetic (foo + bar) is computed as an
// c-note: integer sum: foo as c_uint plus bar cast to usize then to
// c_uint, masked with ~1, cast back through usize to ptr void, all
// c-note: inside unsafe. File-scope var accesses are inside unsafe.
extern "C" {
    fn abort() -> void;
}
var foo: i32 = 0;
var bar: ptr void = null;
var baz: c_uint = 100;
fn pure_alloc() -> ptr void {
    var res: ptr void = null;
    while (true) {
        var v: c_uint = 0;
        unsafe {
            v = ((foo as c_uint) + ((bar as usize) as c_uint)) & ~(1 as c_uint);
            foo += 2;
            if ((foo as c_uint) < baz) {
                res = (v as usize) as ptr void;
                return res;
            }
            foo = 0;
        }
    }
}
fn main() -> i32 {
    pure_alloc();
    var fv: i32 = 0;
    unsafe { fv = foo; }
    if (fv == 0) { abort(); }
    return 0;
}
