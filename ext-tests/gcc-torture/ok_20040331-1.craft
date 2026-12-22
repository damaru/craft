// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040331-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: __INT_MAX__ >= 2147483647 branch taken here; the signed 31-bit
// c-note: count field becomes a plain i32 in a named struct (anonymous
// c-note: in C); while (s.count--) is sequenced (save old, decrement,
// c-note: test old) so the body never runs, as in C.
struct cnt_t { count: i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var sv: cnt_t = cnt_t { count: 0 };
    while (true) {
        var ov: i32 = sv.count;
        sv.count = ov - 1;
        if (ov == 0) {
            break;
        }
        abort();
    }
    exit(0);
    return 0;
}
