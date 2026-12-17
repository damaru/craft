// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/enum-2.c
// tags: portable c99 needs-libc
// c-note: i is an int holding enum values; the members are converted
// c-note: with as i32.
enum Foo { FOO, BAR }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    for (var i: i32 = (Foo.BAR as i32); i >= (Foo.FOO as i32); i -= 1) {
        if (i == -1) {
            abort();
        }
    }
    exit(0);
    return 0;
}
