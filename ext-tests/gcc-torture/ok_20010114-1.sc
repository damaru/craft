// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010114-1.c
// tags: portable c89 needs-libc
// c-note: flattened local array initialisers use the SafeC literal form.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn main() -> i32 {
    var array1: [1]i32 = [1];
    var array2: [2][1]i32 = [[1], [0]];
    if (array1[0] != 1) {
        abort();
    }
    exit(0);
    return 0;
}
