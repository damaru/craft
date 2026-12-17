// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/compndlit-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the __INT_MAX__ branch is taken. The bit-field widths are
// c-note: dropped and the fields are plain integers (every value used
// c-note: fits its width). The compound literal becomes a struct literal
// c-note: and the GNU statement expression is sequenced: x.a is read
// c-note: before x is assigned. Global x accesses are inside unsafe.
struct S { a: i32, b: c_uint, c: c_uint }
var x: S = S { a: 1, b: 1 as c_uint, c: 1 as c_uint };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    unsafe {
        var cv: c_uint = if (x.a == 1) { 10 as c_uint } else { 20 as c_uint };
        x = S { a: 0, b: 0 as c_uint, c: cv };
        if (x.c != 10 as c_uint) {
            abort();
        }
    }
    exit(0);
    return 0;
}
