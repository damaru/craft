// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20091229-1.c
// tags: portable c99 needs-libc
// c-note: 0x080000000LL held in a u64 const and cast to c_longlong (large literals
// c-note: are rejected in narrower contexts); negation by subtraction.
const dv: u64 = 0x080000000;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(v: c_longlong) -> c_longlong {
    var neg: c_longlong = dv as c_longlong;
    neg = 0 as c_longlong - neg;
    return v / neg;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    if (foo(dv as c_longlong) != 0 - 1) {
        abort();
    }
    exit(0);
    return 0;
}
