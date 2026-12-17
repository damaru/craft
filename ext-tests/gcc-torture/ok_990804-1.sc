// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990804-1.c
// tags: portable c89 needs-libc
// c-note: the do-while becomes a while(true) loop with the post-
// c-note: increment in the k++ < i test sequenced as old-value test
// c-note: then increment at the end of the body.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn gfbyte() -> i32 {
    return 0;
}
fn main() -> i32 {
    var i: i32 = 0;
    var j: i32 = 0;
    var k: i32 = 0;
    i = gfbyte();
    i = i + 1;
    if (i == 0) {
        k = 0;
    } else {
        k = i + 0;
    }
    if (i != 1) {
        abort();
    }
    k = 1;
    if (k <= i) {
        while (true) {
            j = gfbyte();
            var oldk: i32 = k;
            k += 1;
            if (!(oldk < i)) {
                break;
            }
        }
    }
    exit(0);
    return 0;
}
