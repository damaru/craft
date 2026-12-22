// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000314-2.c
// tags: portable c99 needs-libc
// c-note: typedef uint64 maps to c_ulonglong; 1ULL << 34 is folded to its
// c-note: value 17179869184 because the checker's const-item evaluator
// c-note: rejects a shift by 34 (E601 shift amount out of range). Global a
// c-note: is never modified and becomes const; sizeof(long long) becomes
// c-note: sizeof(c_longlong).
type uint64 = c_ulonglong;
const bigconst: c_ulonglong = 17179869184;
const a: i32 = 1;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn getmask() -> uint64 {
    if (a != 0) {
        return bigconst;
    }
    return 0;
}
fn main() -> i32 {
    var f: uint64 = getmask();
    if (sizeof(c_longlong) == 8 && f != bigconst) {
        abort();
    }
    exit(0);
    return 0;
}
