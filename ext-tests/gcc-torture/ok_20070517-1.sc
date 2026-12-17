// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20070517-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped; volatile on k in
// c-note: get_kind is dropped.
extern "C" {
    fn abort() -> void;
}
fn get_kind(v: i32) -> i32 {
    var k: i32 = v;
    return k;
}
fn some_call() -> i32 {
    return 0;
}
fn example(arg: i32) -> void {
    var tmp: i32 = 0;
    var kind: i32 = get_kind(arg);
    if (kind == 9 || kind == 10 || kind == 5) {
        if (some_call() == 0) {
            if (kind == 9 || kind == 10) {
                tmp = arg;
            } else {
                abort();
            }
        }
    }
}
fn main() -> i32 {
    example(10);
    return 0;
}
