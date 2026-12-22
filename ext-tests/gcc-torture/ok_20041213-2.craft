// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041213-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noreturn/noinline attributes are dropped; foo's parameter i
// c-note: is a var parameter as the loop decrements it; the inner for
// c-note: (which increments next_n) becomes a while loop over j.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(var i: i32) -> void {
    var next_n: i32 = 1;
    var j: i32 = 0;
    while (i != 0) {
        var n: i32 = next_n;
        while (j < n) {
            next_n += 1;
            j += 1;
        }
        if (j != n) {
            abort();
        }
        i -= 1;
    }
}
fn main() -> i32 {
    foo(2);
    exit(0);
    return 0;
}
