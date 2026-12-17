// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/divconst-1.c
// tags: portable c89 needs-libc
// c-note: ps->field writes and reads are via (*ps).field inside unsafe.
struct T1 { a: c_uint, b: c_uint, c: c_uint, d: c_uint }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(ps: ptr T1) -> void {
    unsafe {
        (*ps).a = 10000 as c_uint;
        (*ps).b = (*ps).a / (3 as c_uint);
        (*ps).c = 10000 as c_uint;
        (*ps).d = (*ps).c / (3 as c_uint);
    }
}
fn main() -> i32 {
    var s: T1 = T1 { a: 0 as c_uint, b: 0 as c_uint, c: 0 as c_uint, d: 0 as c_uint };
    f((&s) as ptr T1);
    if (s.a != 10000 as c_uint || s.b != 3333 as c_uint || s.c != 10000 as c_uint || s.d != 3333 as c_uint) {
        abort();
    }
    exit(0);
    return 0;
}
