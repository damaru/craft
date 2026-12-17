// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930630-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #if __INT_MAX__ < 2147483647 resolved to the else branch; the
// c-note: 17/7-bit signed fields become plain i32 fields (7 fits).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Bf { bf0: i32, bf1: i32 }
fn f(x: i32) -> void {
    if (x != 7) {
        abort();
    }
}
fn main() -> i32 {
    var bf: Bf = Bf { bf0: 0, bf1: 0 };
    bf.bf1 = 7;
    f(bf.bf1);
    exit(0);
    return 0;
}
