// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990525-1.c
// tags: portable c89 needs-libc
// c-note: the for loop post-statement buf[i++] = arg (assignment then
// c-note: increment after the empty body) becomes a while loop with
// c-note: the assignment sequenced in the body.
struct blah {
    m1: i32,
    m2: i32,
}
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn die(arg: blah) -> void {
    var i: i32 = 0;
    var buf: [1]blah = [blah { m1: 0, m2: 0 }];
    while (i < 1) {
        buf[i] = arg;
        i += 1;
    }
    if (buf[0].m1 != 1) {
        abort();
    }
}
fn main() -> i32 {
    var s: blah = blah { m1: 1, m2: 2 };
    die(s);
    exit(0);
    return 0;
}
