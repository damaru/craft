// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000801-1.c
// tags: portable c89 needs-libc
// c-note: K&R params become typed params; bp is var because it is stepped.
// c-note: register is dropped. *bp++ is sequenced as store then bp = bp + 1.
// c-note: sizeof(one) is spelled sizeof(i32) (same type) and the call through
// c-note: a char pointer from &one is wrapped in unsafe with the pointer ops.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn foo(var bp: ptr c_char, n: c_uint) -> void {
    var c: c_char = 0;
    var ep: ptr c_char = null;
    var sp: ptr c_char = null;
    unsafe {
        ep = bp + (n as usize);
        while (bp < ep) {
            sp = bp + 3;
            c = *sp;
            *sp = *bp;
            *bp = c;
            bp = bp + 1;
            sp = bp + 1;
            c = *sp;
            *sp = *bp;
            *bp = c;
            bp = bp + 1;
            bp = bp + 2;
        }
    }
}
fn main() -> i32 {
    var one: i32 = 1;
    if (sizeof(i32) != 4 * sizeof(c_char)) {
        exit(0);
    }
    unsafe {
        foo((&one) as ptr c_char, sizeof(i32) as c_uint);
        foo((&one) as ptr c_char, sizeof(i32) as c_uint);
    }
    if (one != 1) {
        abort();
    }
    exit(0);
    return 0;
}
