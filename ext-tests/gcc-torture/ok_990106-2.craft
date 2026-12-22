// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990106-2.c
// tags: portable c89 needs-libc
// c-note: unsigned int is c_uint; c = -1 is spelled (0 - 1) as c_uint;
// c-note: sizeof(y) is spelled sizeof(c_uint); main keeps its
// c-note: argc/argv parameters.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn calc_mp(mod_: c_uint) -> c_uint {
    var a: c_uint = 0;
    var b: c_uint = 0;
    var c: c_uint = (0 - 1) as c_uint;
    a = c / mod_;
    b = (0 as c_uint) - a * mod_;
    if (b > mod_) {
        a += 1;
        b -= mod_;
    }
    return b;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var x: c_uint = 1234;
    var y: c_uint = calc_mp(x);
    if ((sizeof(c_uint) == (4 as usize) && y != 680)
        || (sizeof(c_uint) == (2 as usize) && y != 134)) {
        abort();
    }
    exit(0);
    return 0;
}
