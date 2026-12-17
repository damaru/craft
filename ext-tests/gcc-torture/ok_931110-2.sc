// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931110-2.c
// tags: portable c89 needs-libc
// c-note: The static array becomes a local array; *b++ is sequenced
// c-note: as a read of *b then b = b + 1 (post-increment value is old).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: [2]i32 = [3, 4];
    var b: ptr i32 = (&a[0]) as ptr i32;
    var c: i32 = 0;
    unsafe {
        var old: i32 = *b;
        b = b + 1;
        c = old % 8;
    }
    if (c != 3) {
        abort();
    }
    exit(0);
    return 0;
}
