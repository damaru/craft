// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr25125.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the __noinline__ attribute is dropped. sizeof(short) and
// c-note: sizeof(int) keep their type forms (they pass check).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(a: c_short) -> c_ushort {
    var b: c_short = 0;
    if ((a as i32) > 0) {
        return 0;
    }
    b = (((a as i32) - 32768) as c_short);
    return b as c_ushort;
}
fn main() -> i32 {
    if (sizeof(c_short) < 2 as usize || sizeof(c_short) >= sizeof(i32)) {
        exit(0);
    }
    if (f(((0 - 32767) as c_short)) != (1 as c_ushort)) {
        abort();
    }
    exit(0);
    return 0;
}
